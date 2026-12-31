# 从源码构建 / Building from source

从包含本文件的版本开始，在一个干净的 Git 检出目录中操作。每次构建都重新编译五个 DSP 解码器，并使用同一版的安装菜单与启动脚本。构建不需要原车固件、MFi 文件或已使用过的安装盘。

Use a clean Git checkout of the revision containing this file. Build all five DSP decoder variants and the matching menu and launcher together. The build uses no original vehicle firmware or identity files. Keep used installation media outside the checkout.

## 环境 / Requirements

- Bash, Git, host C and C++ compilers (C++98), Python 3.10+ and Pillow 9.1+. Use a virtual environment outside the checkout.
- Docker with an arm64 Linux runtime for the pinned SH4 toolchain. Docker must have access to the checkout and the build directory.
- [ubis SH4 toolchain](https://github.com/ubis/qnx6-sh4-toolchain) and [C6000 build](../com/c64avc/gcc/README.md). The compiler images need network access the first time. The compilation steps run offline.

GitHub 的源码 ZIP 不带子模块。请用 Git 检出并初始化以下四个依赖。GitHub source archives omit submodules. Fetch the pinned mbed TLS, FAAD2, lwIP and Monocypher revisions with Git.

## 编译 / Commands

Run from the repository root. The commands use a fresh directory under the working tree. Do not place private data in this tree.

```bash
set -euo pipefail
git submodule update --init
python3 -m pip install 'Pillow>=9.1'
python3 cpl/tools/test_picture_modes.py
python3 -B cpl/tools/test_voice_retry.py
python3 -B tools/test_launcher.py

out=$(mktemp -d "$PWD/build-community.XXXXXXXX")
c++ -std=c++98 -O1 -Wall -Wextra -Werror cpl/tools/test_svs_language.cpp -o "$out/test_svs_language"
"$out/test_svs_language"
mkdir "$out/dsp" "$out/src"
git archive HEAD -- aa com cpl tools NOTICE | tar -xf - -C "$out/src"
for mod in aa/third_party/mbedtls cpl/third_party/faad2 cpl/third_party/lwip cpl/third_party/monocypher; do
    mkdir -p "$out/src/$mod"
    git -C "$mod" archive "$(git rev-parse HEAD:"$mod")" | tar -xf - -C "$out/src/$mod"
done

python3 "$out/src/tools/exit_icons.py" "$out/icons"
docker build -t cic-c6x:gcc15 "$out/src/com/c64avc/gcc"
for img in 2363004 2356132 2362340 2362232 2026684; do
    docker run --rm --network none -v "$out/src:/repo:ro" -v "$out/dsp:/out" \
        -e IMAGE="$img" cic-c6x:gcc15 bash /repo/com/c64avc/gcc/build.sh
done
sdk=ghcr.io/ubis/qnx6-sh4-toolchain@sha256:64bb476702f5a3c26b3e022cee624b661b7855eb9254ba1f54ed4dcaa78e76e3
docker run --rm --network none --platform linux/arm64 \
    -v "$out/src:/cic_build_src:ro" -v "$out:/out" -w /cic_build_src \
    -e QNX6_SH4=/opt/qnx6-sh4 -e DSP_PREBUILT=1 -e DSP_BUILD=/out/dsp \
    -e ICONS_DIR=/out/icons "$sdk" sh -ec '
        python3 -B com/instmenu/build_menu.py /out/menu
        python3 -B cpl/tools/build.py --out /out/runtime
    '
zip="$out/CIC-Carplay-installer.zip"
python3 -B "$out/src/tools/package_community.py" --usb "$out/runtime/usb" \
    --menu "$out/menu/instmenu" --out "$zip"
python3 -B "$out/src/tools/test_launcher.py" "$zip"
echo "$zip"
```

只将最后输出的 **CIC-Carplay-installer.zip** 用于制作安装盘。`runtime/` 内的独立安装脚本会跳过选择菜单。下载包的 SHA-256 见[校验文件](../downloads/SHA256SUMS)。

Use **CIC-Carplay-installer.zip** for the installation drive. The intermediate standalone installer under `runtime/` bypasses the menu. The [checksum](../downloads/SHA256SUMS) covers the distributed ZIP. Tool versions, including Pillow, may affect regenerated assets.

## 验证范围 / What the checks cover

语音测试用模拟车机检查原车语音语言切换、音频占用、断开恢复、语音通道拒绝与超时，以及重新申请麦克风时的旧音频处理。实车仍需确认车机版本、接线与实际输入电平，并分别试用 Siri 和通话。

The voice tests simulate the BMW speech backend and exercise language selection, busy audio, restoration on disconnect, channel refusals, timeouts and stale audio on a new microphone request. Verify the firmware, wiring and input levels in the car, then test Siri and calls separately.

The picture tests cover mode selection, scaling, pacing and recovery after a simulated graphics hang. The launcher test uses a host-compiled path parser and a temporary folder to check the handoff to the menu. The packaging tool checks file names, script pairing, menu labels, program types and DSP headers and reads the ZIP back. In-car checks still require the target CIC, a compatible iPhone and the owner's own credentials.

画质测试覆盖选择、缩放、刷新节奏和模拟挂起后的恢复。启动测试只在临时目录中检查路径传递。打包时核对目标文件、菜单、脚本和 DSP 数据，再回读成品。实际上车还要核对安装、重启、声音、分屏和回退。

## 来源与改动 / Sources and changes

2027-01-01 · johnny chan. Community 2027.1.1 backports [PR 341](https://github.com/wdijahah/bmw-cic-mmi/pull/341) and [PR 345](https://github.com/wdijahah/bmw-cic-mmi/pull/345) using the [upstream release implementation](https://github.com/wdijahah/bmw-cic-mmi/tree/bc395d9ae39124113efd65e2b0f1524db728eba4/cpl). The adapter checks the CIC build, runs speech-language operations on the HMI thread and keeps the final restore request pending across an orderly disconnect. The community picture modes and split-screen controls are unchanged.

2026-12-30 · johnny chan. Based on [BMW CIC MMI Pre Release 3](https://github.com/wdijahah/bmw-cic-mmi/tree/b998508), [picture modes](https://github.com/wdijahah/bmw-cic-mmi/pull/299), [split screen](https://github.com/wdijahah/bmw-cic-mmi/pull/161) and the [GCC integration](https://github.com/ubis/bmw-cic-mmi/tree/1bdf4b37cffee06f13f846262b1615d7654e9a51). This distribution includes the CarPlay components, the menu, and the shared tools and dependencies needed to build them.

The community changes enable the stock split-screen controls, keep two picture choices, leave entertainment details to BMW, and pair a branded menu with its matching launcher. Drive exports exclude automatic crash dumps and require an explicit selection for flash extraction. See [NOTICE](../NOTICE), [installer notices](../com/instmenu/NOTICE.md) and [DSP notices](../cpl/src/dsp/NOTICE.md).
