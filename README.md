# BMW CIC CarPlay

[中文](#中文) · [English](#english) · **[下载安装包 / Download installer](downloads/CIC-Carplay-installer.zip?raw=true)** · [SHA-256](downloads/SHA256SUMS) · [Build](docs/BUILD.md)

## 中文

本项目旨在为BMW老款车型激活原生Carplay功能，感谢上游诸位开发人员的努力。目前已在F10 CIC High上进行测试，IDrive按钮映射正常、分屏功能正常。车机版本为B1107-501-1123S Build 46。

这次整理了安装界面和画质选项。新包已通过编译和主机测试，欢迎有同款车机的车友体验交流。

**社区版 2027.1.1** 加入了两项[麦克风兼容性更新](#麦克风和通话)。如果 Siri 听不到你的指令，或通话时对方听不到你的声音，可以试试这版。已经安装过的车友直接选 **Update CarPlay** 即可。两项改动均已通过主机模拟测试，未实车验证。

### 安装前

- 适用机型为 **CIC HIGH（Navigation Professional）**。请先确认车机型号和软件版本。CIC MID、NBT 和 EVO 用的是其他方案。
- **安装包不含 MFi 证书或私钥。** 首次安装需要你自己有权使用的身份文件。缺少它们时，菜单可以出现，iPhone 无法连接。已安装有效身份的车机可以直接更新，保留原有文件。
- 准备一个空的 FAT32 U 盘，或已确认能被 CIC 读取的 SD 卡和 USB 读卡器。建议先用 iOS 16 或以上的 iPhone 和一条可靠的 USB 数据线测试。
- 车机加载插件需要 `REMOTE_HMI = aktiv`。语音和通话需要 `SVS = aktiv`，`MIC_OVER_MOST` 应与原车麦克风接线一致。安装菜单只读取编码。若不确定，先请熟悉该车型的技师核对。

### 安装和更新

1. 下载上方的 **CIC-Carplay-installer.zip**，把压缩包里的全部内容解压到 U 盘根目录。根目录直接能看到 `copie_scr.sh`、`INSTMENU/`、`CPL/`、`CPLSET/`、`ICONS/` 和 `VERSION`。请使用同一包里的脚本和菜单，混用旧文件可能导致菜单打不开。
2. 首次安装时，在 U 盘根目录新建 `MFI/`，将自己的 `certificate.p7b` 和 `identity.pk8` 放进去。请把这两份文件留在自己的设备上。
3. 停好车，保持供电稳定，等 CIC 完全启动。断开手机，把 U 盘插进**手套箱 USB 接口**。等右下角的日志复制提示结束。
4. 旋转 iDrive 旋钮，按下确认。首次安装选 **Install CarPlay**，升级选 **Update CarPlay**。如提示车机不受支持或需要更新，选 **Close**，先核对版本。安装期间保持供电和 U 盘连接，按屏幕提示等待结束及重启。
5. 取出 U 盘，用数据线将解锁的 iPhone 接到同一接口。进入 **CD/Multimedia → Apple CarPlay → Connect**，按手机提示确认连接。新装默认手动连接，右舵车可在安装菜单的 **Config → Drive side** 选择 RHD。

![安装菜单预览 / Installer preview](docs/installer.png)

*安装菜单模拟画面。已有插件时会显示 Update CarPlay。*

### 日常使用

在 **Apple CarPlay → Settings → Picture** 里选择画质。切换后点 **Disconnect**，再点 **Connect**。

| 选项 | 适合什么场景 | 画面 |
|---|---|---|
| **Performance Mode** | 经常看导航、滚动列表，偏好流畅度 | 原 Balanced，800 × 320 放大显示 |
| **HD Mode** | 更在意路名和小字的清晰度 | 原 Sharp，1280 × 480，默认选项 |

按 **OPTION → Split screen** 开关分屏。分屏打开时，将旋钮向右拨进入原厂右栏，向左拨回 CarPlay。方向盘滚轮默认滚动切歌，按下播放或暂停。右栏保留 CIC 原有内容，歌曲详情在 CarPlay 里查看。

要卸载时，重新插入安装盘，选 **Uninstall CarPlay** 并再次确认。卸载会清除插件设置和配对记录。若只想退回上一版，先保留原来的完整安装包和自己的身份文件。更多操作见[安装菜单说明](com/instmenu/README.md)。

### 麦克风和通话

有些亚洲版 CIC 在中文菜单下找不到对应的原车语音语言，麦克风也会跟着停用。新版会先检查车机版本和语言列表。只有原车语音语言为空、且车机提供美式英语时，才会在 CarPlay 连接期间临时申请 `en_US`。正常断开后，等音频空闲再请求恢复。CIC 菜单和 Siri 仍用你选的语言。

另一种情况是原车电话刚占用过语音通道，CIC 暂时拒绝 CarPlay 接入。连续三次被拒后，只要 iPhone 还在请求麦克风，插件就会每隔 5 秒再试一次。结束通话或退出 Siri 后重试停止。

#### 按车上的设备核对编码

这次的[语音适配表](cpl/src/plugin/svs_builds.h)包含 F10 实测车使用的 `1123S`，以及 E89 中国版 `1143A`、F 系中国版 `1215A` 等。实际启用还要通过车机地区和软件特征检查。

即使都是 F10，原厂选装和后期改装也会影响麦克风接在哪里。先查接线和电话模块，再看下表中对应的行。E 系常用 NCS Expert，F 系常用 E-Sys。安装包不会改写车辆编码。改动前先备份原值，改完重启 CIC。详见[上游编码表](https://github.com/wdijahah/bmw-cic-mmi/blob/2026.12.19/README.md#required-cic-coding)。

| 实车配置 | 核对位置 | 参考值 |
|---|---|---|
| 所有 CIC HIGH | CIC / HU_CIC | `REMOTE_HMI = aktiv` 加载插件，`SVS = aktiv` 启用语音 |
| 麦克风接电话模块，经 MOST 传到 CIC | CIC / HU_CIC | `MIC_OVER_MOST = aktiv` |
| 麦克风直接接 CIC | CIC / HU_CIC | `MIC_OVER_MOST = nicht_aktiv` |
| 装有 Combox | Combox | `BT_EIN_AUS = aktiv` |
| MULF2 High，无 TCU | MULF2 High | `MIC_SOURCE = mic_from_wire`，上游尚未实车验证 |
| MULF2 High，带 TCU | MULF2 High | `MIC_SOURCE = mic_from_most_or_no_mic`，上游尚未实车验证 |
| MULF2 Basic 或 TCU 本身 | 对应模块 | 上游未列出额外编码项 |

#### 如果对方听不见你

1. **先试原车免提。** 停车后断开 CarPlay。车上有原厂蓝牙电话的，先打一通电话，确认对方能听清。这里也无声的话，先查原车麦克风、接线和电话模块。
2. **分开试 Siri 和电话。** 结束原车通话，暂时断开 iPhone 与原车的蓝牙电话连接，用 USB 连接 CarPlay。问 Siri 一个问题，再打一通电话，确认通话音频选的是 CarPlay。能听到音乐只能说明播放正常。
3. **中文菜单下无声时做一次对照。** 如果 CIC 有 English (UK)，临时切换后重连测试，再换回中文重测。记下两次结果和 CIC 软件版本。车机版本或可用语言不匹配时，插件会保留原设置。
4. **需要日志时**，先打开 **Apple CarPlay → Settings → Logging**，重新连接并复现一次。点 **Disconnect**，拔下手机，插回安装盘，等日志复制结束后选 **Close**。查看 `CPLOGS/` 里本次导出的文件夹，编号代表导出批次。排查完可以关闭 Logging。

在 `cicplay.log` 里核对版本 `2027.1.1`。看 `MicMostEn` 判断当前输入路径，`1` 为 MOST，`0/2` 为内部输入。说话时观察 `FACBMIC` 的输入电平。在 `plugin.log` 里查 `svs:`、`0x31 refused` 和 `0x31 granted`。如果已经获准使用语音通道，讲话时电平却一直为零，优先核对上表中的麦克风路径。反馈时请附上电话模块、菜单语言、Siri 和通话各自的结果，只贴脱敏后的相关几行。

### 已知问题和反馈

| 现象 | 目前的观察和建议 |
|---|---|
| 分屏地图偶尔只剩按钮和定位点 | 多款地图都出现过。个别情况与深浅色切换同时发生，原因还在排查。请先用全屏或原车导航。 |
| 右边缘有黑带 | 原车弧形边界与 CarPlay 的矩形画面之间可能留出一条窄缝。 |
| 自动深色模式不跟大灯 | 部分 CIC 读不到近光灯状态，画面可能跟随手机。可在 Dark mode 里手动选择 Always，或选 Never 停用车机的夜间控制。 |
| 偶发掉线、切换后重新连接或画面停顿 | 先试另一条短数据线并记下触发动作。若画面反复停顿，可切换另一档画质后重连。 |
| 原车页面中文显示为方框 | 部分地区版本的 CIC 字体缺少中文字形，CarPlay 内的中文由手机绘制。 |

欢迎在 **Issues** 留下车型年份、CIC 软件版本、iOS 版本、画质、是否分屏和复现步骤。地图问题最好注明使用的应用和当时的配色。一次有明确步骤的反馈比整份日志更有用。

安装盘会保存安装记录，也可能导出车机上的旧日志。公开反馈时请隐去车架号、位置和设备信息。只分享脱敏片段，保管好自己的身份文件、原厂固件和整盘备份。

## English

This project brings native CarPlay to older BMWs. Thanks to the upstream developers who made it possible. I tested the iDrive button mappings and split screen on a BMW F10 with CIC High running B1107-501-1123S Build 46. Both worked as expected.

This update simplifies the installer and picture settings. The new package compiled successfully and passed the host tests. If you have the same head unit, give it a try and let us know how it works in your car.

**Community 2027.1.1** includes two [microphone compatibility changes](#microphone-and-calls). If Siri or callers can't hear you, choose **Update CarPlay** on an existing installation. Both changes passed simulated host tests and still need in-car testing.

### Before you start

- Check that you have **CIC HIGH (Navigation Professional)** and a supported software build. CIC MID, NBT and EVO require different software.
- **The download contains no MFi certificate or private key.** A first installation requires identity files you are authorized to use. The menu can appear without them, but CarPlay will not connect. When updating, you can keep a valid identity already installed on the head unit.
- Use an empty FAT32 USB drive or a compatible USB card reader with a FAT32 card. For the first test, use an iPhone running iOS 16 or later and a reliable USB data cable.
- CIC needs `REMOTE_HMI = aktiv` to load the plugin and `SVS = aktiv` for voice and calls. Keep `MIC_OVER_MOST` matched to the car's microphone wiring. The installer reads the coding. If you are unsure about these settings, have a BMW specialist check them first.

### Install or update

1. [Download CIC-Carplay-installer.zip](downloads/CIC-Carplay-installer.zip?raw=true) and extract its contents directly to the drive. You should see `copie_scr.sh`, `INSTMENU/`, `CPL/`, `CPLSET/`, `ICONS/` and `VERSION` at the root. Keep the launcher and menu from the same ZIP together. Mixing versions can prevent the menu from opening.
2. For a first install, create `MFI/` at the root and add your own `certificate.p7b` and `identity.pk8`. Keep both files private.
3. Park the car, keep power stable and let CIC finish starting up. Disconnect the phone and insert the drive into the **glovebox USB port**. Wait for the log copy indicator to finish.
4. Turn the controller to **Install CarPlay** or **Update CarPlay**, then press to confirm. If the menu reports an unsupported build or a required update, choose **Close** and check compatibility. Leave the drive connected and power on until installation and any requested restart finish.
5. Remove the drive, unlock the iPhone and plug it into the same port. Choose **CD/Multimedia → Apple CarPlay → Connect** and accept the prompts on the phone. A fresh install uses manual connection. For a right-hand-drive car, select RHD under **Config → Drive side** in the installer.

### Using CarPlay

Choose **Apple CarPlay → Settings → Picture**, then **Disconnect** and **Connect** to apply the change.

| Option | Best for | Picture |
|---|---|---|
| **Performance Mode** | Moving maps and scrolling through lists | Formerly Balanced, 800 × 320 scaled to fit |
| **HD Mode** | Street names and small text | Formerly Sharp, 1280 × 480, the default |

Press **OPTION → Split screen** to toggle the split view. Tilt the controller right to focus the BMW pane and left to return to CarPlay. By default the steering-wheel roller skips tracks immediately. Press it to play or pause. The right pane keeps BMW's own content. Track details stay in CarPlay.

To remove the plugin, insert the drive again and confirm **Uninstall CarPlay**. This clears plugin settings and pairings. Keep a copy of your last working installer and your own identity files if you plan to roll back. See the [menu guide](com/instmenu/README.md) for details.

### Microphone and calls

On some Asian CIC units, selecting a Chinese menu leaves BMW's speech system without a matching language. This can also disable the microphone. On supported builds, the plugin requests US English (`en_US`) for the CarPlay session only if BMW has no speech language set and lists US English as available. After a normal disconnect, it requests the original setting once audio is idle. Your CIC menu and Siri language stay as you set them.

CIC can also refuse the voice channel temporarily, for example just after a BMW hands-free call. After three refusals, the plugin retries every five seconds while the iPhone still requests microphone input. Retries stop when that request ends.

#### Check the equipment fitted to your car

The [speech profile table](cpl/src/plugin/svs_builds.h) includes the `1123S` build in the test F10, the Chinese E89 `1143A` and Chinese F-series `1215A`, among others. The plugin also checks the regional variant and firmware signature before requesting a language change.

Two F10s can have different microphone wiring, especially after a retrofit. Identify the phone module and follow the microphone cable before choosing the relevant rows. Common tools are NCS Expert for E-series cars and E-Sys for F-series cars. The installer leaves vehicle coding untouched. Save the original values before changing anything and restart CIC afterwards. See the [upstream coding guide](https://github.com/wdijahah/bmw-cic-mmi/blob/2026.12.19/README.md#required-cic-coding).

| Equipment or wiring | Module to check | Reference setting |
|---|---|---|
| All CIC HIGH units | CIC / HU_CIC | `REMOTE_HMI = aktiv` for the plugin, `SVS = aktiv` for speech |
| Microphone wired to a phone module that sends audio over MOST | CIC / HU_CIC | `MIC_OVER_MOST = aktiv` |
| Microphone wired directly to CIC | CIC / HU_CIC | `MIC_OVER_MOST = nicht_aktiv` |
| Combox fitted | Combox | `BT_EIN_AUS = aktiv` |
| MULF2 High without a TCU | MULF2 High | `MIC_SOURCE = mic_from_wire` (unconfirmed in-car upstream) |
| MULF2 High with a TCU | MULF2 High | `MIC_SOURCE = mic_from_most_or_no_mic` (unconfirmed in-car upstream) |
| MULF2 Basic or the TCU itself | Respective module | No additional setting listed upstream |

#### If Siri or callers can't hear you

1. **Check BMW hands-free first.** Park and disconnect CarPlay. If the car has factory Bluetooth calling, make a call and ask whether the other person can hear you. If this also fails, check the microphone, wiring and phone module first.
2. **Test Siri and calls separately.** End the BMW call, temporarily disconnect the iPhone from BMW Bluetooth calling and connect CarPlay over USB. Ask Siri a question, then make a call with CarPlay selected as the audio route. Music playback only tests the output.
3. **If the CIC menu is in Chinese**, try English (UK) if available, reconnect and repeat the test. Switch back to Chinese and try again. Note both results and the CIC build. The plugin leaves the speech setting alone if the build or language list doesn't match.
4. **To collect logs**, enable **Apple CarPlay → Settings → Logging**, reconnect and reproduce the problem once. Choose **Disconnect**, unplug the phone and insert the installer drive. Wait for the copy to finish, then choose **Close**. Open the folder from this export under `CPLOGS/`. The folder number counts exports. Turn Logging off when done.

Check `cicplay.log` for version `2027.1.1` and the `FACBMIC` input levels while speaking. The input path appears under `MicMostEn` (`1` for MOST, `0/2` for internal input). In `plugin.log`, look for `svs:`, `0x31 refused` and `0x31 granted`. If CIC granted the voice channel but the input stays at zero while you talk, start with the microphone routing in the table above. When reporting a problem, include the phone module, menu language, separate Siri and call results, and just the relevant lines with personal details removed.

### Known issues and feedback

| Symptom | What to try |
|---|---|
| Roads disappear in split screen while controls and the position marker remain | Seen in several map apps, sometimes during an appearance change. We are still investigating. Switch to full screen or BMW navigation. |
| A dark strip beside the curved divider | The rectangular CarPlay image can leave a small gap beside the BMW pane. |
| Dark mode follows the phone instead of the headlights | Some CIC builds do not report a usable low-beam state. Choose Always for dark mode or Never to disable night-mode control from CIC. |
| Occasional disconnects, reconnects after a layout change or pauses | Try a short data cable and note what happened just before the interruption. For recurring pauses, try the other picture mode and reconnect. |
| Chinese characters appear as squares in BMW menus | Some regional CIC fonts lack these characters. The phone draws text inside CarPlay. |

Please include the car model and year, CIC build, iOS version, picture mode, screen layout and steps to reproduce in an **Issue**. For map problems, include the app and whether the screen changed appearance.

The drive stores installation reports and can collect earlier logs. Share only relevant excerpts with VINs, locations and device identifiers removed. Keep credentials, firmware dumps and complete drive backups private.

## 致谢 / Credits

这个社区版由 johnny chan 整理，原厂分屏、视频解码和安装菜单来自以下项目和贡献者。

Community edition assembled by johnny chan. Thank you to the developers and owners who built and tested the original integration.

- [wdijahah and the BMW CIC MMI contributors](https://github.com/wdijahah/bmw-cic-mmi) — 原生 CarPlay 与安装工具 / native integration and installer.
- [TWJ1997 · PR 341](https://github.com/wdijahah/bmw-cic-mmi/pull/341) and [wdijahah](https://github.com/wdijahah/bmw-cic-mmi/tree/2026.12.19) — 中文菜单下的麦克风兼容性 / microphone support with Chinese CIC menus.
- [frvnzz · PR 345](https://github.com/wdijahah/bmw-cic-mmi/pull/345) and wdijahah — 语音通道重试 / voice channel retries.
- [as4 · PR 161](https://github.com/wdijahah/bmw-cic-mmi/pull/161) — 原厂分屏 / BMW split screen.
- [ygoz88 · PR 299](https://github.com/wdijahah/bmw-cic-mmi/pull/299) — 画质模式 / picture modes. GCC builds [319](https://github.com/wdijahah/bmw-cic-mmi/pull/319) and [320](https://github.com/wdijahah/bmw-cic-mmi/pull/320), with [ubis](https://github.com/ubis/qnx6-sh4-toolchain).
- [josemalm32](https://github.com/josemalm32), jmalm and scrypt_tokens — DSP 工具、菜单与显示 / DSP tools, menu and display work.
- [DotRhAM](https://github.com/DotRhAM/bmw-cic-cpl-sd-int) — SD 卡整合思路参考 / reference for the SD card workflow.

原安装菜单列出的贡献者 / Contributors credited in the original installer

`jmalm` · `0lfu` · `as4` · `cars-done` · `ChadS24` · `dertechnikfrea` · `DutchE91` · `frvnzz` · `FullBashes` · `Hashmi92` · `Jamesgames323` · `K2xan` · `m-zeb` · `patrus28` · `scrypt_tokens` · `SwissTemp` · `szymon020` · `ubis` · `z4e89-cic`

## 许可 / Licensing

**[MIT + NO CLAUDE (MITNC-1.0)](https://github.com/the-shop/mitnc/blob/ae1b101db4b537710ae8634c95a265a903932d22/versions/MITNC-1.0/LICENSE)** · © 2026 johnny chan

本许可适用于 johnny chan 在本 README 中原创的文字。代码和安装包中的各组件沿用下列许可。安装包包含非商用组件，供车友非商业使用和测试。

This license covers the original text by johnny chan in this README. The code and packaged components retain the licenses listed below. The installer includes noncommercial components. See [NOTICE](NOTICE) for third-party credits and licensing.

- [cpl](cpl/LICENSE) and [com/c64avc](com/c64avc/LICENSE) — GPL-3.0, subject to the exceptions below and in NOTICE.
- [cpl/src/dsp](cpl/src/dsp/LICENSE.md), [com/instmenu](com/instmenu/LICENSE.md) and [aa](aa/LICENSE.md) — PolyForm Noncommercial 1.0.0. [Menu notices](com/instmenu/NOTICE.md) · [DSP notices](cpl/src/dsp/NOTICE.md).
- [Realtek firmware terms](com/wireless/realtek/LICENCE.rtlwifi-firmware.txt).
