# L06 · Build and verify / 自行构建与校验

Use the v8.0.0-beta.1 tag for L06. The default branch retains the v7.17 implementation. The two components are built separately. The stable tests and older trace tools in this tree describe previous versions.

L06 请使用 v8.0.0-beta.1 标签。默认分支仍是正式版代码。两个组件分别构建，旧测试与旧日志脚本仅供历史参考。下列命令只在电脑上构建文件，不安装机身底包。

## Fenestra controller / 控制端

Windows, Python 3.11+, Git, WSL Ubuntu with clang and ld.lld. Use a normal clone with the pinned Fenestra submodule. GitHub source archives omit submodule contents.

Windows 下安装 Python、Git 及带 clang 和 ld.lld 的 WSL Ubuntu。请用 Git 拉取固定版本的子模块，GitHub 自动生成的源码压缩包不含子模块内容。

~~~powershell
git clone --branch v8.0.0-beta.1 --recurse-submodules https://github.com/WanderingLea/zf-splitprism.git
cd zf-splitprism
python tools/build.py
Get-FileHash build/l06/zf-splitprism.wlm
~~~

Expected SHA-256 / 发布文件校验值
`c0c35f71dc86d708be0d2eefb236b059982b1eb3715e529619404888450288a7`

## Modified 3D LUT / 取景渲染端

Download [L06-LUT-source.zip](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.0.0-beta.1/L06-LUT-source.zip). Extract in a separate directory. Set ZF_AARCH64_GCC_BIN to the bin directory of xPack AArch64 bare-metal GCC 15.2.1-1.1. Run in the extracted directory.

下载上面的配套源码并独立解压。把环境变量 ZF_AARCH64_GCC_BIN 设为上述工具链的 bin 目录，在解压目录执行以下命令。

~~~powershell
python zf-photo-lut/card_loader/tools/build_plugin.py --abi-version 3 --plugin-version 874 --tag ZFLUT-V874-L06 --out build_out/ZFLUT.BIN
Get-FileHash build_out/ZFLUT.BIN
~~~

Expected SHA-256 / 发布文件校验值
`641d07074331d21f88ec4e4fd12d25af2ca429da90c26700c3aac3e1c37a8ea0`

The controller checks the plugin identity, sizes, signature and CRC. If output differs, stop and check the toolchain. Keep the checks intact. Use the tested pair for installation. The modified plugin is distributed separately under GPL-3.0-only.

控制端检查插件身份、尺寸、标记和 CRC。产物不同请先核对工具链，保留配对检查。安装请使用经过测试的一对文件。修改版插件单独按 GPL-3.0-only 分发。

## Optional checks / 可选检查

Run in the controller tree after building. Use Python with Unicorn 2 and provide the full path to the matched BIN. The test simulates the controller on the host. For log decoding work on a copy of the file.

在控制端源码目录使用装有 Unicorn 2 的 Python 测试，传入配套 BIN 的完整路径。仅模拟控制端。解码日志请使用副本。

~~~powershell
python tests/test_l06.py "C:\path\to\ZFLUT.BIN"
python tools/read_l06.py "C:\path\to\ZFL06.LOG"
~~~
