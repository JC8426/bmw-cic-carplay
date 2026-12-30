# CIC Carplay installer

[中文](#使用安装菜单) · [English](#using-the-menu) · [Build](#build)

## 使用安装菜单

社区版安装包只含 CarPlay。准备 U 盘前，请先读[项目说明](../../README.md)。将同一份安装包中的 `copie_scr.sh` 和 `INSTMENU/` 一起放到 FAT32 U 盘根目录，并保留包内其余文件。旧的启动脚本可能没有把 U 盘路径传给新菜单，屏幕就不会显示安装选项。

停车并等 CIC 启动完毕后，把 U 盘插入手套箱 USB 接口。旋转 iDrive 旋钮选择，按下确认。首次安装选 **Install CarPlay**，已有 CarPlay 选 **Update CarPlay**。等安装结束、CIC 重启后再拔出 U 盘。只想查看版本或导出日志时，等右下角的复制提示结束，再选 **Close**。

### 菜单里的提示

| 屏幕提示 | 含义 |
| --- | --- |
| CIC Supported | 找到了匹配的车机版本，且读取到 `REMOTE_HMI` 已开启。 |
| Coding: REMOTE_HMI not aktiv / not read | 该选项关闭或读取失败。菜单只读取编码，请先确认车机设置。 |
| CIC Unsupported / CIC Update Required | 当前版本没有匹配的配置，或车机缺少插件框架。此时只有 **Extract FS0** 和 **Close**。 |
| Nothing installed | 菜单无法正常运行时，会显示原因和错误码，然后退出。找不到 iDrive 控制器时也会这样处理。 |

**Config** 可设置自动连接、驾驶位方向和熄火后的断开延时。延时范围为 0–30 秒，步长 5 秒，默认 5 秒。部分亚洲版车机还会显示 **ASN nav prompts**。**Clear paired phones** 会清除全部 CarPlay 配对记录并重启，之后需要重新配对。**Uninstall CarPlay** 会在再次确认后移除插件、设置和配对记录。

### 日志与隐私

菜单启动时会先把已有的插件日志移到 U 盘。CarPlay 的日志在 `CPLOGS/` 中，文件夹编号是导出批次。当前安装记录见 `INSTALL.TXT`、`INSTMENU.TXT` 和 `CPLINSTALL.TXT`。若出现 `instmenu.stick.none`，请检查启动脚本和菜单是否来自同一份安装包。

只有手动选择 **Extract FS0** 才会把固件和可用的 HmiMain 崩溃文件复制到 `CICVER/`。请把这些文件留在本地。反馈问题时，请只分享经过脱敏的相关日志片段。

## Using the menu

The community package contains CarPlay only. Follow the [project guide](../../README.md) to prepare a FAT32 USB drive. Keep `copie_scr.sh` and `INSTMENU/` from the same package together at the root of the drive, alongside the rest of the package. Older launchers can omit the drive path the menu needs.

With the car parked and CIC fully started, plug the drive into the glovebox USB port. Turn the iDrive knob to highlight a choice and press to confirm. Choose **Install CarPlay** for a first install or **Update CarPlay** if the plugin is already present. Leave the drive connected until installation finishes and CIC restarts. To check the version or collect logs only, wait for the copy indicator in the lower right to finish, then choose **Close**.

### Status messages

| Message | Meaning |
| --- | --- |
| CIC Supported | The menu matched the CIC software to a known profile and found `REMOTE_HMI` enabled. |
| Coding: REMOTE_HMI not aktiv / not read | The setting is off or the check failed. Verify the coding before installation. The menu reads this setting without changing it. |
| CIC Unsupported / CIC Update Required | The software has no matching profile or lacks the plugin framework. Only **Extract FS0** and **Close** are available. |
| Nothing installed | The menu shows the cause and error code, then exits. This also applies when it cannot find the iDrive controller. |

**Config** lets you set Auto-open, drive side and disconnect delay. The delay runs from 0 to 30 seconds in 5-second steps and defaults to 5 seconds. Some Asian CIC units also offer **ASN nav prompts**. **Clear paired phones** removes all CarPlay pairings and restarts CIC. Pair each phone again afterwards. **Uninstall CarPlay** asks for confirmation before removing the plugin, settings and pairings.

### Logs and privacy

The launcher moves existing plugin logs to the drive before installing an update. Each numbered folder under `CPLOGS/` holds one export. For installation details, check `INSTALL.TXT`, `INSTMENU.TXT` and `CPLINSTALL.TXT`. If the report says `instmenu.stick.none`, check that the launcher and menu came from the same package.

Only a manual **Extract FS0** request copies firmware and available HmiMain crash dumps to `CICVER/`. Keep those files private. When reporting a problem, share only relevant, redacted log excerpts.

## Build

在仓库根目录运行下列命令，单独编译菜单。完整安装包还需配套启动脚本和 CarPlay 文件。

To compile just the menu, run this command from the repository root. A complete installer also needs the matching launcher and CarPlay payload.

```sh
QNX6_SH4=/opt/qnx6-sh4 python3 com/instmenu/build_menu.py /out/menu
```

The output is `/out/menu/instmenu`. The launcher exports the USB mount path as `INST_STICK`. The menu reads its version from `CPL_VERSION` in [cpl_paths.h](../../cpl/src/cic/cpl_paths.h) at build time.

[PolyForm Noncommercial 1.0.0](LICENSE.md) · [Credits and required notices](NOTICE.md)
