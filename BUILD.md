# L07 · Build and verify / 自行构建与校验

Use the v8.1.0 tag for L07. The standalone version is available at tag v7.17. The two components are built separately. The stable tests and older trace tools in this tree describe previous versions.

L07 请使用 v8.1.0 标签。旧版单文件方案请查看 v7.17 标签。两个组件分别构建，旧测试与旧日志脚本仅供历史参考。下列命令只在电脑上构建文件，不安装机身底包。

## Fenestra controller / 控制端

Windows, Python 3.11+, Git, WSL Ubuntu with clang and ld.lld. Use a normal clone with the pinned Fenestra submodule. GitHub source archives omit submodule contents.

Windows 下安装 Python、Git 及带 clang 和 ld.lld 的 WSL Ubuntu。请用 Git 拉取固定版本的子模块，GitHub 自动生成的源码压缩包不含子模块内容。

~~~powershell
git clone --branch v8.1.0 --recurse-submodules https://github.com/WanderingLea/zf-splitprism.git
cd zf-splitprism
python tools/build.py
Get-FileHash build/l07/zf-splitprism.wlm
~~~

Expected SHA-256 / 发布文件校验值
`f61640d5cec1fbc6484a205383819eda4dfbd4620499fcf00a4125a38d70873a`

## Modified 3D LUT / 取景渲染端

Download [L07-LUT-source.zip](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.1.0/L07-LUT-source.zip). Extract in a separate directory. Set ZF_AARCH64_GCC_BIN to the bin directory of xPack AArch64 bare-metal GCC 15.2.1-1.1. Run in the extracted directory.

下载上面的配套源码并独立解压。把环境变量 ZF_AARCH64_GCC_BIN 设为上述工具链的 bin 目录，在解压目录执行以下命令。

~~~powershell
python zf-photo-lut/card_loader/tools/build_plugin.py --abi-version 3 --plugin-version 874 --tag ZFLUT-V874-L07 --out build_out/ZFLUT.BIN
Get-FileHash build_out/ZFLUT.BIN
~~~

Expected SHA-256 / 发布文件校验值
`5f8f09ffd5ea97d310e60dde6265875f564006393ab957474b0d2d95ccd1ae6f`

The controller checks the plugin identity, sizes, signature and CRC. If output differs, stop and check the toolchain. Keep the checks intact. Use the tested pair for installation. The modified plugin is distributed separately under GPL-3.0-only.

控制端检查插件身份、尺寸、标记和 CRC。产物不同请先核对工具链，保留配对检查。安装请使用经过测试的一对文件。修改版插件单独按 GPL-3.0-only 分发。

## Optional checks / 可选检查

Run in the controller tree after building. Use Python with Unicorn 2 and provide the full path to the matched BIN. The test simulates the controller on the host. For log decoding work on a copy of the file.

在控制端源码目录使用装有 Unicorn 2 的 Python 测试，传入配套 BIN 的完整路径。仅模拟控制端。解码日志请使用副本。

~~~powershell
python tests/test_l07.py "C:\path\to\ZFLUT.BIN"
python tools/read_l07.py "C:\path\to\ZFL07.LOG"
~~~
