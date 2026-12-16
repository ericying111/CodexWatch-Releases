#pragma once

#ifndef CW_PANEL_POWER_TEST
#include <M5Unified.h>
#endif

namespace cw {

// Only the C152 display sleeps. Touch, keys, Wi-Fi and feedback keep running.
class PanelPower {
    enum class Phase { On, Dark, Asleep, WakeRequested, ResetLow, ResetHigh, Waking };
    Phase phase = Phase::On;
    uint32_t since = 0;
    bool ledOff = false, woke = false;
    lgfx::IBus *bus = nullptr;
    static constexpr int chipSelect = 39;

    // M5GFX 0.2.28 installs an AMOLED framebuffer on StopWatch. Its
    // inherited setSleep() is empty. Use the same bus as the panel, with
    // the CO5300 single-lane register prefix 02 00 <command> 00.
    void command(uint8_t code, int first = -1, int second = -1) {
        bus->beginTransaction();
        bus->wait();
        lgfx::gpio_lo(chipSelect);
        bus->writeCommand(0x02, 8);
        bus->writeCommand(0, 8);
        bus->writeCommand(code, 8);
        bus->writeCommand(0, 8);
        if (first >= 0) bus->writeCommand(first, 8);
        if (second >= 0) bus->writeCommand(second, 8);
        bus->wait();
        lgfx::gpio_hi(chipSelect);
        bus->endTransaction();
    }

    // Only IO5 (OLED RST) on the C152 M5IOE1. Never assert the adjacent
    // touch reset or reinitialize the display bus while audio is active.
    static bool resetLevel(bool high) {
        for (int i=0; i<3; ++i) {
            if (high ? M5.In_I2C.bitOn(0x4f,0x05,0x10,100000)
                     : M5.In_I2C.bitOff(0x4f,0x05,0x10,100000)) return true;
        }
        return false;
    }

    void restorePanel() {
        // C152 Panel_StopWatch startup registers after SLPOUT. Restore
        // brightness control, the tear signal and RGB565 before display on.
        command(0xc4,0x80);
        command(0x35,0x80);
        command(0x44,0x01,0xd2);
        command(0x53,0x20);
        command(0x20);
        command(0x36,0);
        command(0x3a,0x55);
        command(0x51,120);
        command(0x29);
    }

public:
    void begin() {
        if (M5.getBoard() != m5::board_t::board_M5StopWatch) return;
        // Mask just LED_EN in the PMIC configuration. Keep all power rails
        // and charging intact, including while USB is connected.
        for (int attempt = 0; attempt < 3; ++attempt) {
            uint8_t cfg = 0;
            if (M5.Power.M5pm1.setLedEnLevel(false) &&
                M5.Power.M5pm1.readRegister(0x06, &cfg, 1) && !(cfg & 0x10)) {
                ledOff = true;
                break;
            }
        }
        auto *panel = M5.Display.getPanel();
        if (panel && panel->config().pin_cs == chipSelect && panel->getBus() &&
            panel->getBus()->busType() == lgfx::bus_spi) bus = panel->getBus();
    }

    void sleep() {
        if (phase != Phase::On) return;
        M5.Display.setBrightness(0);
        if (!bus) return;  // Unknown display wiring: retain brightness blanking.
        command(0x28);     // DISPOFF
        since = millis();
        phase = Phase::Dark;
    }

    void wake() {
        if (phase == Phase::Dark) {
            command(0x29);
            phase = Phase::On;
        }
        if (phase == Phase::On) M5.Display.setBrightness(120);
        if (phase == Phase::Asleep) phase = Phase::WakeRequested;
    }

    // Called even while blanked. Keep Wi-Fi, buttons and alerts live across
    // all the panel delays. Repeated wake events never restart the sequence.
    bool ready(uint32_t now) {
        if (phase == Phase::Dark && now-since >= 20U) {
            command(0x10); // SLPIN
            since = millis();
            phase = Phase::Asleep;
            return false;
        }
        if (phase == Phase::WakeRequested && now - since >= 120U) {
            resetLevel(false);
            since = millis();
            phase = Phase::ResetLow;
            return false;
        }
        if (phase == Phase::ResetLow && now - since >= 10U) {
            if (!resetLevel(true)) return false;
            since = millis();
            phase = Phase::ResetHigh;
            return false;
        }
        if (phase == Phase::ResetHigh && now - since >= 12U) {
            command(0x11); // SLPOUT
            since = millis();
            phase = Phase::Waking;
            return false;
        }
        if (phase == Phase::Waking && now - since >= 150U) {
            restorePanel();
            M5.Display.setBrightness(120);
            phase = Phase::On;
            woke = true;
        }
        return phase == Phase::On;
    }

    // Shows command state, not a physical measurement of panel current.
    uint8_t flags() const {
        const bool asleep = phase == Phase::Asleep || phase == Phase::WakeRequested;
        return (ledOff ? 1 : 0) | (bus ? 2 : 0) | (asleep ? 4 : 0) | (woke ? 8 : 0);
    }
};

}  // namespace cw
