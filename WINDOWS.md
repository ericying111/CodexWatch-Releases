# Codex Watch for Windows

**Windows 10 or 11 x64 · Codex Desktop · M5Stack StopWatch C152**

The Windows app reads local Codex session activity and sends it to the paired C152 over your network. Check which chats are running, see when a reply is needed and keep an eye on usage limits while you’re away from your PC.

[Download Windows 1.1.2](https://github.com/ericying111/CodexWatch-for-M5Stack-StopWatch-C152/releases/download/v1.1.2/CodexWatch-1.1.2-win-x64.exe) · [Verify the download](https://github.com/ericying111/CodexWatch-for-M5Stack-StopWatch-C152/releases/download/v1.1.2/SHA256SUMS.txt) · [Watch setup](FLASHING.md)

## Pair Device

Run the portable EXE. Connect the C152 with a USB data cable, check the computer name and choose **Pair Device**. Each PC gets its own key. For an additional PC, hold the yellow button for one second and select that PC on the watch.

<img src="images/pair.png" width="740" alt="Pairing a C152 over USB">

## Status

Use **Listener** to check that the service is running and **Codex sessions** to confirm that local sessions were detected. **Online** and **Listening to** confirm the watch is reaching this PC over Wi-Fi. You can now unplug USB.

<img src="images/status.png" width="740" alt="An online watch following three active chats">

## Settings

Use **Watch Wi-Fi** to scan and save a 2.4 GHz network over USB. Keep the PC and watch on the same trusted LAN. Set **Start with Windows** for silent startup and **Minimize to tray on close** to keep listening after you close the window.

<img src="images/settings.png" width="740" alt="Network, startup and software update settings">

Under **Software Update**, click **Check for Updates** to see the current status. If a newer version is available, review its size and notes, then choose **Update Now** or **Later**. If you’re using 1.1.0 or 1.1.1, [update once from your browser](README.md#updating-from-a-browser) to switch to the current project address.

## Windows app release notes

### [1.1.2](https://github.com/ericying111/CodexWatch-for-M5Stack-StopWatch-C152/releases/tag/v1.1.2)

Fixes **Check for Updates** in the packaged Windows app. The portable app includes the TLS policy file required for secure connections. The updater distinguishes local TLS setup errors from network failures.

### [1.1.1](https://github.com/ericying111/CodexWatch-for-M5Stack-StopWatch-C152/releases/tag/v1.1.1)

Added support for the Windows manual HTTP proxy and the new project address. Use 1.1.2 to check for updates from the packaged app.

### [1.1.0](https://github.com/ericying111/CodexWatch-for-M5Stack-StopWatch-C152/releases/tag/v1.1.0)

- Added manual checks for signed updates and a separate close-to-tray option.
- Kept the PC name, pairing and startup preferences across updates.
- Removed test buttons from Settings while keeping normal watch alerts.
