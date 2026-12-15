# Codex Watch

| 兼容性 · Compatibility | 使用要求 · Requirements |
| --- | --- |
| 手表 · Watch | **[M5Stack StopWatch C152](https://docs.m5stack.com/en/core/StopWatch)** · ESP32-S3 · 16 MB Flash · 466 × 466 |
| 电脑 · PC | **Windows 10 / 11 x64**，能读取本机 Codex 桌面会话。运行客户端无需 Python。<br>**Windows 10 / 11 x64** with readable local Codex desktop sessions. The app runs without Python. |
| 连接 · Connection | USB-C 数据线用于烧录和配对。手表接入有密码的 **2.4 GHz Wi-Fi**，电脑通过网线或 Wi-Fi 接入同一局域网。<br>Use a USB-C data cable for flashing and pairing. Connect the watch to password-protected **2.4 GHz Wi-Fi** and the PC to the same LAN over Ethernet or Wi-Fi. |

## 功能概览 · What it does

让手表在你离开桌面后继续跟进 Codex。看一眼就知道哪个聊天还在运行、哪个需要回复、哪个刚刚完成。电脑和手表直接通过局域网通信，无需额外的云服务。

Keep track of Codex while you step away from your desk. See which chat is running, which needs a reply and which just finished. The PC and watch communicate directly over your local network.

![Running, Reply on PC and Done watch faces](images/watch.svg)

| 功能 · Feature | 使用体验 · How it works |
| --- | --- |
| 多聊天 · Multiple chats | 同时跟进最多 **16** 个主聊天，各自显示标题、状态和计时。后台聊天也能提醒。<br>Follow up to **16** main chats with separate titles, timers and alerts, even when another card is in view. |
| 声音与振动 · Alerts | 开始运行时保持安静。开启振动后，等待回复振两次，完成振一次，出错振三次。回复和授权请回到电脑操作。<br>Running starts silently. With vibration enabled, feel two pulses for a reply, one for completion and three for an error. Reply or approve on the PC. |
| 额度 · Usage limits | 有额度数据时，轻触表盘切换每周与 5 小时额度。内圈表示剩余量，低至 10% 时变橙色。<br>Tap to switch between weekly and five-hour limits when available. The inner ring shows what remains and turns orange at 10% or below. |
| 多台电脑 · Paired PCs | 最多记住 10 台电脑和 10 个网络，每次只监听选中的一台电脑。<br>Remember up to 10 PCs and 10 networks. The watch follows one selected PC at a time. |

## 下载 · Downloads

**首次烧录会替换原厂程序并清除手表配置。** 已安装 Codex Watch 的用户请先核对分区，再选择升级镜像。单独更新 Windows 客户端无需刷表。

**A full flash replaces the factory software and clears watch settings.** For an existing installation, check the partition layout before choosing an image. Windows app updates leave the watch untouched.

| 下载内容 · Package | 适用场景 · When to use it |
| --- | --- |
| **[Windows x64 · 1.1.0 ↗](https://github.com/ericying111/CodexWatch-Releases/releases/download/v1.1.0/CodexWatch-1.1.0-win-x64.exe)** | 下载后双击运行 · Download and run the portable EXE |
| **[C152 · 2.1.3 · 完整镜像 / Full image](https://github.com/ericying111/CodexWatch-Releases/releases/download/firmware-v2.1.3/CodexWatch-C152.bin)** | 首次安装，写入 `0x0` · First installation at `0x0` |
| **[C152 · 2.1.3 · 应用镜像 / App only](https://github.com/ericying111/CodexWatch-Releases/releases/download/firmware-v2.1.3/CodexWatch-C152-app.bin)** | 仅限已确认相同布局、从 app0 启动的手表，写入 `0x10000` · Matching layout with app0 active only, at `0x10000` |
| [固件源码 · Firmware source](firmware/) · [ZIP](https://github.com/ericying111/CodexWatch-Releases/releases/download/firmware-v2.1.3/CodexWatch-C152-2.1.3-source.zip) | 含本地管理网页、音效和构建脚本 · Includes the local web interface, sounds and build scripts |

[烧录与校验 · Flashing and verification](FLASHING.md)　·　[全部版本 · All releases](https://github.com/ericying111/CodexWatch-Releases/releases)

## 01　首次安装与配对 · Pair Device

按[烧录指南](FLASHING.md)为 C152 安装固件。已装好固件可直接连接 USB 并启动客户端。看到 **USB connected** 后，确认电脑名，点 **Pair Device**，等手表重启并通过验证。添加另一台电脑时重复这一步，原有配对和网络会保留。

Follow the [flashing guide](FLASHING.md) once. If the firmware is already installed, connect USB and launch the app. When **USB connected** appears, check the computer name and select **Pair Device**. Wait for the watch to restart and verify the pairing. Repeat on each additional PC. Existing pairings and networks are kept.

<img src="images/pair.png" width="760" alt="Pair Device with a C152 over USB">

> 新增电脑后，长按黄键 1 秒并选中它，才会在该电脑的 **Status** 页看到 **Online**。  
> For an additional PC, hold yellow for one second and select it before checking **Status** for **Online**.

## 02　连接网络 · Watch Wi-Fi

**电脑配网**　保持 USB 连接。在 **Settings → Watch Wi-Fi** 点 **Scan**，选网络、输入密码，再点 **Save Wi-Fi**。如果手表已连上可用网络，可跳过这一步。

**From the PC**　Leave USB connected. In **Settings → Watch Wi-Fi**, select **Scan**, choose a network, enter its password and click **Save Wi-Fi**. Skip this step if the watch is already connected.

<img src="images/settings.png" width="760" alt="Watch Wi-Fi scan, startup, tray and software update settings">

**手机配网**　长按蓝键 **1 秒**，扫描手表上的 **Join Wi-Fi**，加入 `StopWatch_01`。手机提示无互联网时选择保持连接。再扫 **Open Setup**，用浏览器搜索并保存网络，点 **Done**。在 **Sound & Vibration** 中可以分别控制音量、静音和振动。热点在退出或闲置 5 分钟后关闭。

**From a phone**　Hold the blue button for **one second**. Scan **Join Wi-Fi** on the watch and stay connected to `StopWatch_01` even if the phone reports no internet. Scan **Open Setup**, find and save a network in the browser, then tap **Done**. **Sound & Vibration** lets you set volume, silent mode and vibration independently. The hotspot closes on exit or after five minutes of inactivity.

![Blue button for phone setup and yellow button for paired PCs](images/controls.svg)

*图中二维码仅作示意，请扫描自己的手表。 · Scan your watch. The QR code above is a demo.*

## 03　确认在线 · Status

打开 **Status**。**Listener → Running** 表示服务已启动。看到 **Online** 和 **Listening to** 后，手表已通过 Wi-Fi 监听这台电脑，可以拔掉 USB。若一直离线，请检查两端是否在同一可信子网，网络是否允许设备互访、IPv4 广播和 UDP `18765`。

Open **Status**. **Listener → Running** means the service has started. Once **Online** and **Listening to** appear, the watch is reaching this PC over Wi-Fi and you can unplug USB. If it stays offline, check that both devices share a trusted subnet that allows local peers, IPv4 broadcasts and UDP `18765`.

<img src="images/status.png" width="760" alt="Status showing an online watch and three active chats">

## 04　查看聊天与切换电脑 · Watch controls

| 操作 · Gesture | 表盘反馈 · Result |
| --- | --- |
| 左右滑动 · Swipe | 切换聊天，圆点标出当前位置。蓝色外圈每分钟顺时针走一圈，表示时间。<br>Switch chats. Dots mark the current card. The blue ring measures elapsed time, sweeping clockwise once per minute. |
| 轻触表盘 · Tap | 切换额度和重置倒计时。<br>Switch the usage window and its reset countdown. |
| 收到完成提醒 · Completion | 完成卡片优先展示约 5 秒，按聊天保留 5 分钟。同一聊天开始新一轮时立即替换旧卡片。<br>A completed chat comes forward for about five seconds and stays available for five minutes. A new turn in that chat immediately replaces the old card. |
| 长按黄键 1 秒 · Hold yellow for 1 s | 在 **Devices** 左右滑动，轻触在线电脑，验证后切换。断线时不会擅自改选。<br>Swipe through **Devices**, then tap an online PC. The watch switches after verification and keeps your choice if the connection drops. |
| 短按任意键 · Press either button | 退出管理或选择页面，回到表盘。<br>Leave setup or device selection and return to the watch face. |

## 05　后台运行与更新 · Settings

- **Start with Windows**　登录时静默启动监听。 · Start listening quietly in the tray when you sign in.
- **Minimize to tray on close**　开启后关闭窗口仍继续监听。关闭此开关后，点 × 即退出。 · Keep listening when the window closes. With the switch off, × quits the app.
- **Software Update → Check for Updates**　先查看版本、大小和更新说明。点 **Update Now** 才下载并验证，点 **Later** 则暂缓。 · Review the version, size and notes. **Update Now** downloads and verifies the update. **Later** postpones it.

<details>
<summary>查看更新对话框示例 · See a sample update</summary>

图中的版本、文件大小和日志均为演示数据。 · The version, size and notes below are illustrative.

<img src="images/update.png" width="760" alt="Sample Software Update with Update Now and Later">

</details>

### 浏览器更新 · Updating from a browser

1.1.0 的更新器直连 GitHub。若网络要求使用系统代理，检查更新可能超时。遇到这种情况，或旧版没有更新按钮时，可按以下步骤升级。

The 1.1.0 updater connects directly to GitHub. Checks may time out on networks that require a system proxy. Use the steps below on those networks or if an older version has no update button.

1. 在浏览器打开 [Windows 最新版](https://github.com/ericying111/CodexWatch-Releases/releases/latest)，确认版本高于本机，再下载 EXE 和同一版本的 `SHA256SUMS.txt`。  
   Open the [latest Windows release](https://github.com/ericying111/CodexWatch-Releases/releases/latest). If it is newer than your installed version, download the EXE and its matching `SHA256SUMS.txt`.
2. 在下载目录打开 PowerShell，运行 `Get-FileHash -Algorithm SHA256 .\CodexWatch-*-win-x64.exe`，将对应文件的校验值与清单比对。不一致请停止。  
   In the download folder, run `Get-FileHash -Algorithm SHA256 .\CodexWatch-*-win-x64.exe` in PowerShell. Compare the result for that file with the checksum list. Stop if they differ.
3. 从托盘退出旧客户端，用新 EXE 替换原文件，保留原路径和文件名。使用同一个 Windows 账户重新启动，以沿用本机配对。  
   Exit from the tray, replace the EXE at the same path and filename, then relaunch under the same Windows account to reuse this PC’s pairing.

## 隐私与组件 · Privacy and components

本项目由社区独立开发。每台电脑单独配对。当前 CW3 协议对聊天状态和标题图像进行认证加密。兼容的旧 CW2 协议仅对单条状态做身份验证。请在可信网络使用。Windows 更新验证 Ed25519 签名清单和文件 SHA-256，EXE 未附 Windows Authenticode 签名。

This is an independent community project. Each PC pairs separately. CW3 uses authenticated encryption for status data and rendered chat titles. Legacy CW2 authenticates a single status without encryption. Use a trusted network. Windows updates verify an Ed25519-signed manifest and the file’s SHA-256. The EXE has no Windows Authenticode signature.

[固件依赖 · Firmware dependencies](firmware/THIRD_PARTY.md)　·　[客户端第三方声明 · Desktop notices](NOTICES/)　·　[Qt 源码 · Qt sources](https://github.com/ericying111/CodexWatch-Releases/releases/download/v1.1.0/CodexWatch-Qt-Sources-6.10.3.zip)　·　[替换动态库 · Replace libraries](tools/)

## 更新公告 · Release notes

**[Windows 1.1.0](https://github.com/ericying111/CodexWatch-Releases/releases/tag/v1.1.0)**  
新增独立的关闭到托盘开关、手动检查更新和签名校验。升级保留配对、电脑名与偏好设置。移除测试提醒按钮，日常提醒保持可用。

Adds a separate close-to-tray switch and manual, verified updates. Upgrades preserve pairing, PC name and preferences. Test controls have been removed. Normal alerts remain available.

**[C152 2.1.3](https://github.com/ericying111/CodexWatch-Releases/releases/tag/firmware-v2.1.3)**  
蓝键和黄键的长按环与运行环共用同一套像素边界，避免蓝色残影。提前松手时，外圈回到真实计时位置。

Both button holds now use the same ring geometry as the running timer, eliminating blue edge artifacts. Releasing early restores the current elapsed-time position.
