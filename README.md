# Codex Watch for M5Stack StopWatch C152

| Compatibility | Requirements |
| --- | --- |
| Watch | **[M5Stack StopWatch C152](https://docs.m5stack.com/en/core/StopWatch)** with ESP32-S3, 16 MB flash and a 466 × 466 display |
| PC | **Windows 10 or 11, x64**, with access to local Codex desktop sessions. The portable app runs without Python. |
| Setup | A USB-C data cable for flashing and pairing |
| Network | Password-protected **2.4 GHz Wi-Fi** for the watch. Connect the PC to the same local network over Ethernet or Wi-Fi. |

## What it does

Step away from your desk and see which Codex chat is still running, which needs your reply and which just finished. The Windows app sends status updates directly to your watch over your local network.

![Three watch faces showing Running, Reply on PC and Done](images/watch.svg)

| Feature | How it works |
| --- | --- |
| Multiple chats | Follow up to **16** main chats. Each has its own title and timer. Alerts still arrive when you’re looking at another chat. |
| Sound and vibration | Tasks start silently. With vibration on, you’ll feel two pulses when Codex needs a reply, one when a task finishes and three on an error. Answer questions and approve requests on the PC. |
| Usage limits | Tap to switch between weekly and five-hour usage limits when available. The inner ring shows how much remains and turns orange at 10% or below. |
| Multiple PCs | The watch remembers up to 10 PCs and 10 networks. It follows one selected PC at a time. |

## Downloads

> **A full flash replaces the factory software and erases Wi-Fi networks, pairings and sound settings.** Read the [flashing guide](FLASHING.md) before choosing an image. Updating the Windows app leaves the watch untouched.

| Package | When to use it |
| --- | --- |
| **[Windows x64 · 1.1.2](https://github.com/ericying111/CodexWatch-for-M5Stack-StopWatch-C152/releases/download/v1.1.2/CodexWatch-1.1.2-win-x64.exe)** | Download and run the portable EXE. If you’re on 1.1.0 or 1.1.1, see [Updating from a browser](#updating-from-a-browser). |
| **[C152 · 2.1.3 · Full image](https://github.com/ericying111/CodexWatch-for-M5Stack-StopWatch-C152/releases/download/firmware-v2.1.3/CodexWatch-C152.bin)** | First installation or full reinstall at `0x0`. |
| **[C152 · 2.1.3 · App only](https://github.com/ericying111/CodexWatch-for-M5Stack-StopWatch-C152/releases/download/firmware-v2.1.3/CodexWatch-C152-app.bin)** | Upgrade at `0x10000` only after confirming a matching partition layout with app0 active. |
| [Firmware source](firmware/) · [ZIP](https://github.com/ericying111/CodexWatch-for-M5Stack-StopWatch-C152/releases/download/firmware-v2.1.3/CodexWatch-C152-2.1.3-source.zip) | Includes the local setup page, sounds and build scripts. |

[Windows app](WINDOWS.md) · [Watch firmware](firmware/README.md) · [Flashing and verification](FLASHING.md) · [All versions](https://github.com/ericying111/CodexWatch-for-M5Stack-StopWatch-C152/releases)

## 1. Pair the watch

If this is your first installation, follow the [flashing guide](FLASHING.md) to install the C152 firmware. Once the watch runs Codex Watch, connect it to your PC with the USB data cable and open the Windows app.

On **Pair Device**, wait for **USB connected**, check the computer name and click **Pair Device**. The watch restarts and the app verifies the pairing. Repeat on each additional PC. Existing pairings and networks stay on the watch.

<img src="images/pair.png" width="760" alt="Pair Device showing a C152 connected over USB">

The first PC becomes the default. To use another paired PC, hold the yellow button for one second, swipe to that PC and tap its card when it’s online.

## 2. Connect to Wi-Fi

If the watch can already reach your PC over Wi-Fi, skip to [Check the connection](#3-check-the-connection). Otherwise, choose one of the following methods.

### From the PC

Leave USB connected. Open **Settings → Watch Wi-Fi**, click **Scan**, choose a network, enter its password and click **Save Wi-Fi**.

<img src="images/settings.png" width="760" alt="Settings showing Watch Wi-Fi, startup, tray and software update controls">

### From a phone

1. Hold the blue button for **one second**. Scan **Join Wi-Fi** on the watch and join `StopWatch_01`. This local hotspot has no internet access. Stay connected if your phone asks.
2. Scan **Open Setup** when the second QR code appears. In the browser, open **Wi-Fi Networks → Add network**, select your network, enter the password and tap **Save network**.
3. Adjust volume, silent mode and vibration independently under **Sound & Vibration**. Tap **Done** to close the hotspot. It also closes after five minutes of inactivity.

![Blue button for phone setup and yellow button for paired PCs](images/controls.svg)

*Scan the code on your own watch. The illustration contains a demo code.*

## 3. Check the connection

Open **Status**. **Listener → Running** means the service has started. Look for **Online** and **Listening to** followed by this PC’s name. Those indicators confirm that the watch is receiving updates over Wi-Fi. You can unplug USB.

<img src="images/status.png" width="760" alt="Status showing an online watch and three active chats">

If the watch stays offline, check that you selected the right PC and both devices share a trusted subnet. The network must allow communication between devices, IPv4 broadcasts and UDP port `18765`. Guest Wi-Fi may isolate connected devices.

## 4. Follow chats and switch PCs

| Watch control | What happens |
| --- | --- |
| Swipe left or right | Move between chats. Dots mark the current card. The blue ring tracks elapsed time with one clockwise sweep per minute. |
| Tap the watch face | Switch the usage limit and its reset countdown. |
| Hold yellow for one second | Open **Devices**. Swipe to an online PC and tap its card. The watch verifies the connection before switching. It keeps your choice if the connection drops. |
| Press either button briefly | Leave setup or device selection and return to the watch face. |

When a chat finishes, its **Done** card comes forward for about five seconds. You can swipe back to it for five minutes. A new turn in the same chat replaces that card immediately.

## 5. Manage startup and updates

Open **Settings** to choose how the Windows app runs.

- **Start with Windows** starts listening quietly in the system tray when you sign in.
- **Minimize to tray on close** keeps the listener running when you close the window. With the switch off, closing the window quits the app. **Quit** in the tray menu always stops the listener.
- **Software Update → Check for Updates** shows the available version, download size and changes. Select **Update Now** to download and verify the update, or **Later** to postpone it.

Version 1.1.2 uses the manual Windows proxy for HTTPS requests when configured and connects directly otherwise. It supports HTTP proxies that allow CONNECT without authentication. It sends no proxy credentials.

<details>
<summary>See a sample update</summary>

The version, size and changes in this example illustrate the update dialog.

<img src="images/update.png" width="760" alt="Software Update dialog with Update Now and Later">

</details>

### Updating from a browser

**Upgrading from 1.1.0 or 1.1.1?** Use the browser once to switch to 1.1.2. Version 1.1.0 uses the original GitHub address. The packaged 1.1.1 app lacks a file required for secure connections. These steps also work for older versions without an update button.

1. Open the [latest Windows version](https://github.com/ericying111/CodexWatch-for-M5Stack-StopWatch-C152/releases/latest) in your browser. If it’s newer than your installed version, download the EXE and the matching `SHA256SUMS.txt`.
2. In the download folder, run `Get-FileHash -Algorithm SHA256 .\CodexWatch-*-win-x64.exe` in PowerShell. Compare the result for the downloaded EXE with its entry in the checksum list. Stop if they differ.
3. Choose **Quit** from the tray menu. Replace the old EXE, keeping its location and filename. Launch it under the same Windows account to retain your pairing and preferences.

## Privacy and components

Codex Watch is an independent community project. Each PC pairs separately. The CW3 protocol uses authenticated encryption for chat status and rendered titles. Legacy CW2 authenticates a single status without encryption. Use a trusted local network.

The Windows updater verifies an Ed25519-signed manifest and checks the EXE against its SHA-256 digest. The EXE has no Windows Authenticode signature.

[Firmware dependencies](firmware/THIRD_PARTY.md) · [Desktop notices](NOTICES/) · [Qt sources](https://github.com/ericying111/CodexWatch-for-M5Stack-StopWatch-C152/releases/download/v1.1.0/CodexWatch-Qt-Sources-6.10.3.zip) · [Replace libraries](tools/)

## Windows app release notes

**[Windows 1.1.2](https://github.com/ericying111/CodexWatch-for-M5Stack-StopWatch-C152/releases/tag/v1.1.2)**

Fixes **Check for Updates** in the packaged Windows app. The portable app includes the TLS policy file required for secure connections. The updater distinguishes local TLS setup errors from network failures.

**[Windows 1.1.1](https://github.com/ericying111/CodexWatch-for-M5Stack-StopWatch-C152/releases/tag/v1.1.1)**

Added support for the Windows manual HTTP proxy and the new project address. Use 1.1.2 to check for updates from the packaged app.

**[Windows 1.1.0](https://github.com/ericying111/CodexWatch-for-M5Stack-StopWatch-C152/releases/tag/v1.1.0)**

Added a separate close-to-tray switch and manual, verified updates. Upgrades preserve pairing, PC name and preferences. Removed the test controls while keeping regular alerts.
