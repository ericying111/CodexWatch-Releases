# C152 烧录指南 · Flashing the C152

**仅限 M5Stack StopWatch C152，ESP32-S3，16 MB Flash。** 以下步骤适用于未开启安全启动或 Flash 加密的标准设备。先确认可以恢复原厂系统并自行保存需要的数据。若已在使用相同版本，请跳过烧录，直接[配对](README.md)。

**For M5Stack StopWatch C152 with ESP32-S3 and 16 MB flash only.** These steps assume a standard device without secure boot or flash encryption. Check how to restore the factory system and save any data you need before proceeding. Already on this version? Skip flashing and [pair the watch](README.md).

## 1　选择一个镜像 · Choose one image

从 [C152 2.1.3 发布页](https://github.com/ericying111/CodexWatch-Releases/releases/tag/firmware-v2.1.3) 下载所需的一个镜像和对应的 `SHA256SUMS.txt`。请勿依次写入两个文件。

Download one image and `SHA256SUMS.txt` from the [C152 2.1.3 release](https://github.com/ericying111/CodexWatch-Releases/releases/tag/firmware-v2.1.3). Use only the command for your chosen image.

| 文件 · File | 地址 · Offset | 用途 · Use |
| --- | --- | --- |
| `CodexWatch-C152.bin` | `0x0` | 首次安装或完整重装。**覆盖原厂程序和配置，清除网络、配对和声音设置。**<br>First install or full reinstall. **Replaces the factory app and erases networks, pairings and sound preferences.** |
| `CodexWatch-C152-app.bin` | `0x10000` | 仅适用于已装相同布局且确认从 app0 启动的 Codex Watch。保留 NVS。<br>For a matching Codex Watch installation confirmed to boot from app0. Preserves NVS. |

本版本采用 `default_16MB.csv`。分区表位于 `0x8000`，NVS 位于 `0x9000–0xdfff`，app0 位于 `0x10000`，大小为 `0x640000`。若无法确认布局或启动分区，先停止应用升级。不要整片擦除。

This build uses `default_16MB.csv`. The partition table starts at `0x8000`, NVS spans `0x9000–0xdfff`, and app0 starts at `0x10000` with size `0x640000`. Stop if you cannot verify the layout and active slot for an app-only upgrade. Do not erase the entire flash.

## 2　准备与校验 · Prepare and verify

只在电脑上使用客户端无需 Python。以下烧录方法使用 Python 3.12 与 esptool 4.8.1。在下载目录打开 PowerShell，将所选文件的 SHA-256 与同名校验记录逐字核对。若不一致，请停止操作。

The Windows app runs without Python. This flashing method uses Python 3.12 and esptool 4.8.1. Open PowerShell in the download folder and compare the chosen file’s SHA-256 with its entry. Stop if they differ.

```powershell
Get-FileHash -Algorithm SHA256 -Path .\CodexWatch-C152*.bin
Get-Content .\SHA256SUMS.txt
python -m venv .flash-env
.\.flash-env\Scripts\python.exe -m pip install esptool==4.8.1
```

从托盘退出 Codex Watch，关闭其他串口工具。使用 USB 数据线连接手表，在设备管理器中确认串口号。把下面的 `PORT` 替换成实际端口。写入期间不要断开电源。

Exit Codex Watch from the tray and close other serial tools. Connect the watch with a USB data cable and identify its port in Device Manager. Replace `PORT` below with that port. Keep the watch powered throughout the write.

## 3　只运行对应的一条命令 · Run one command only

**首次安装或完整重装，会清除设置 · Full install, erases settings**

```powershell
.\.flash-env\Scripts\python.exe -m esptool --chip esp32s3 --port PORT write_flash 0x0 CodexWatch-C152.bin
```

**同布局 app0 升级，保留设置 · Matching app0 upgrade, preserves settings**

```powershell
.\.flash-env\Scripts\python.exe -m esptool --chip esp32s3 --port PORT write_flash 0x10000 CodexWatch-C152-app.bin
```

等待工具完成校验和重启。初次启动显示 **Offline** 时，打开 [Windows 客户端](https://github.com/ericying111/CodexWatch-Releases/releases/tag/v1.1.0)，按[配对和联网步骤](README.md)操作。

Wait for the tool to verify the write and reset the device. If **Offline** appears on first boot, open the [Windows client](https://github.com/ericying111/CodexWatch-Releases/releases/tag/v1.1.0) and follow the [pairing and network instructions](README.md).

## 从源码构建 · Build from source

如需自行编译，在 [firmware](firmware/) 目录使用 Python 3.12 执行以下命令。首次构建需要联网下载依赖。脚本只构建并校验镜像，两个文件均输出到 `dist/`。

To build locally, run these commands from [firmware](firmware/) with Python 3.12. The first build downloads dependencies. The script builds and checks both images in `dist/` without writing to a device.

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\.venv\Scripts\python.exe build.py
```

如修改音谱 `sounds.json`，先运行 `build_sounds.py`。请保持 `src/presets.hpp` 为空预设，切勿分享包含真实配对密钥的镜像。编译路径可能影响 ELF 摘要，本地构建的 SHA-256 可能与发布文件不同。

Run `build_sounds.py` first if you change `sounds.json`. Keep the presets in `src/presets.hpp` empty. Never distribute an image containing real pairing keys. Build paths can affect the ELF digest, so local hashes may differ from release files.

[构建细节 · Build details](firmware/README.md)　·　[硬件 · Hardware](https://docs.m5stack.com/en/core/StopWatch)　·　[esptool](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/basic-commands.html)
