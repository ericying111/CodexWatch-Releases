# Codex Watch 2.1.3 · M5Stack StopWatch C152

适用硬件为 M5Stack StopWatch C152，使用 ESP32-S3、16 MB Flash 和 OPI PSRAM。`platformio.ini` 使用通用开发板定义，驱动由 M5Unified 识别。请先核对硬件型号。编译和合并镜像均不需要连接设备。

## 从源码构建

在此目录打开终端，使用 Python 3.12 建立虚拟环境。Windows PowerShell 可运行以下命令。

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\.venv\Scripts\python.exe build.py
```

在已激活的环境中可直接用 `python build.py`。首次构建需要联网取得工具链和库。脚本运行 PlatformIO，核对分区表、ESP32-S3 镜像摘要和合并偏移，输出两份 `dist/*.bin` 及对应的 `.sha256` 文件。只编译应用可用 `python -m platformio run -e stopwatch`，应用在 `.pio/build/stopwatch/firmware.bin`。

本目录包含全部固件业务源码、离线管理网页、PCM 音效及其生成脚本。仅在修改 `sounds.json` 后需要先运行 `python build_sounds.py`。固件使用 10 个提示音，Running 静音，Permission 音效仅留在原始音谱中。手表不会替用户批准权限。

构建环境使用 PlatformIO 6.1.18、Espressif32 6.12.0、Arduino-ESP32 2.0.17、ESP-IDF 4.4.7、Xtensa ESP32-S3 GCC 8.4.0 2021r2-patch5。PlatformIO 的镜像生成工具是 esptool 4.9.0，合并脚本使用 4.8.1。库版本见 [platformio.ini](platformio.ini)，来源与许可证见 [第三方说明](THIRD_PARTY.md)。

保留默认的相对 `.pio/libdeps` 目录。改成绝对路径可能将本机路径写入库的断言信息。构建位置会影响 ELF 的调试信息及其摘要，独立编译的二进制散列可能不同。发布前应确认 `src/presets.hpp` 仅含空结束项，检查镜像内无本机路径或私有预设。禁止公开个人配置、Flash 读回文件、`.pio`、`.elf` 和 `.map`。

## 选择镜像

**首次安装会覆盖原厂程序和配置。** 先自行确认原厂恢复办法并妥善保留需要的数据。只接受来源可信、已核对 SHA-256 的镜像。确认串口对应这只 C152，退出占用串口的软件，接好 USB 数据线，保持供电稳定。开启安全启动或 Flash 加密的设备不适用以下普通镜像写入流程。

| 场景 | 文件 | 写入偏移 | 影响 |
| --- | --- | --- | --- |
| 首次安装或完整重装 | `CodexWatch-C152.bin` | `0x0` | 含引导程序、分区表、OTA 初始数据及应用。会覆盖 NVS，原有网络、配对、声音设置会丢失 |
| 已装同布局 Codex Watch 且从 app0 启动 | `CodexWatch-C152-app.bin` | `0x10000` | 仅替换 app0，保留 NVS。请勿擦除整片 Flash |

两个文件只选一个。应用版不能写入 `0x0`。合并版仅覆盖引导至应用末尾的区域，并非 16 MB 全盘备份。默认布局采用 `default_16MB.csv`，分区表在 `0x8000`，NVS 在 `0x9000–0xdfff`，OTA 初始数据在 `0xe000`，app0 起始地址为 `0x10000`，容量 `0x640000`。无法确认现有布局或启动分区时请暂停应用升级。

使用已激活的虚拟环境和 esptool 4.8.1。将 `PORT` 换成自行确认的设备串口。以下是两个独立场景，**不要同时执行**。

首次安装或完整重装会清除上述设置。

```text
python -m esptool --chip esp32s3 --port PORT write_flash 0x0 dist/CodexWatch-C152.bin
```

已确认 app0 布局相同的应用升级使用下列命令。

```text
python -m esptool --chip esp32s3 --port PORT write_flash 0x10000 dist/CodexWatch-C152-app.bin
```

## 首次联网和配对

1. 在 Windows 电脑上启动配套 Codex Watch 客户端，用 USB 数据线连接已装固件的手表。一次只连接一台可识别的 ESP32 USB 设备。若手表正显示管理二维码，先短按实体键退出。
2. 确认电脑名称，点击 **Pair Device**，等待设备重启及签名核验。名称限 1–20 个可打印 ASCII 字符，首尾不能有空格。每台电脑使用独立密钥。首次添加的电脑会成为默认目标，配对完成后仍需可用的网络。
3. 任选一种方式为手表保存可与电脑互通的 **2.4 GHz** 网络。已保存网络可直接尝试重连。保存成功仅表示数据已写入，待实际连上路由器并获得电脑的验证回复后才会在线。
   - **通过电脑**　保持 USB 连接，在客户端设置中保存 Wi-Fi。需要先通过配对核验，并且电脑已有可用的私网 IPv4 地址。电脑可用网线。名称不匹配时先重新确认配对。
   - **通过手机**　长按蓝键一秒，扫描 **Join Wi-Fi** 连接 `StopWatch_01`。热点仅供本地管理，手机提示无互联网时请选择保持连接。手表分配地址后再扫描 **Open Setup**，在浏览器中打开本次的本地 HTTP 页面。搜索或添加网络并保存，点 **Done** 返回。热点每次生成新密码，仅接受一台手机，五分钟无操作后退出。手机可以先配置网络，但添加电脑另需其独立密钥，推荐使用客户端 USB 配对。
4. 保持桌面客户端运行，允许同一可信局域网内的 IPv4 广播与 UDP `18765`。访客网络、无线客户端隔离、不同子网或防火墙限制都可能导致已连 Wi-Fi 却找不到电脑。Codex 需要有可读的本机会话数据。关闭监听服务后手表会离线。

最多保存 10 个网络和 10 台电脑。SSID 限 1–32 个 UTF-8 字节，密码限 8–63 字节。只支持有密码的个人网络，同名网络共用一条记录。每台新电脑需分别配对，新增电脑不会抢走已有选择。长按黄键一秒，左右滑动，轻触在线电脑并通过验证后才切换。目标离线或被删除时不会自动改选其他电脑。

同一时刻仅监听一台电脑，配合 CW3 客户端可显示最多 16 个主聊天。左右滑动切换任务，轻触切换周额度和 5 小时额度。CW3 使用认证加密传输多任务状态与标题图块。兼容的旧 CW2 只提供经签名的单条状态，内容未加密。请仅在可信网络使用，并保护好设备及其 USB 接口。需要回答或授权时请回到电脑操作。
