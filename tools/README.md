# Replacing Qt libraries · 替换 Qt 动态库

The Windows 1.1.0 client dynamically links Qt, PySide and Shiboken. The portable EXE extracts its libraries at launch. For a persistent, modifiable directory, use the following commands from the project root on Windows x64 with Python 3.12 and the original release EXE.

Windows 1.1.0 客户端动态链接 Qt、PySide 和 Shiboken，启动时会解压依赖。若要保留一份可替换动态库的独立目录，请在 Windows x64 安装 Python 3.12，将原始发行版 EXE 放在项目根目录，在该目录运行以下命令。

```powershell
py -3.12 -m venv .link-env
.\.link-env\Scripts\python.exe -m pip install PyInstaller==6.22.3
.\.link-env\Scripts\python.exe tools\relink_qt.py CodexWatch-1.1.0-win-x64.exe linked
```

The utility checks the input release hash and writes only to a new folder. Exit the original app from the tray. Replace the relevant DLLs, plugins or bindings under `linked\_internal\PySide6` or `linked\_internal\shiboken6` with ABI-compatible Windows x64 builds. Launch `linked\CodexWatch-linked.exe`. Use a separate test account for modified builds if you wish to keep your data separate. In-place release updates apply to the original portable app. A modified build does not carry the publisher's signature.

工具验证原始发行版的摘要，只写入新文件夹。先从托盘退出原客户端，再将上述目录下对应的动态库、插件或绑定换成 ABI 兼容的 Windows x64 构建，启动 `linked\CodexWatch-linked.exe`。如需隔离数据，请使用单独的测试账户。内置更新面向原版便携程序，修改版不带发布者签名。

You may modify and replace the LGPL components and reverse engineer the application to debug such modifications. See [third-party notices](../NOTICES/) and the dependency sources linked in the [Windows release](https://github.com/ericying111/CodexWatch-Releases/releases/tag/v1.1.0).

你可以修改和替换 LGPL 组件，并为调试这些修改对应用进行逆向工程。依赖许可和源码请见[第三方声明](../NOTICES/)和 [Windows 发布页](https://github.com/ericying111/CodexWatch-Releases/releases/tag/v1.1.0)。
