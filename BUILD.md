# Build and test v7.8

## Windows with WSL

The release was built with Python 3.13 on Windows and Clang 21 plus LLD in a WSL distribution named Ubuntu. Use a local drive mounted under /mnt in WSL and a checkout path without apostrophes. The host tests also use the Clang sanitizer runtime. A camera, firmware dump and card are unnecessary for building and testing.

In PowerShell, with Git and Python installed, run

```powershell
git clone --recurse-submodules https://github.com/WanderingLea/zf-splitprism.git
Set-Location zf-splitprism
git checkout v7.8
git submodule update --init --recursive
python tools/build.py
wsl -d Ubuntu -- bash tools/test.sh
Get-FileHash build/zf-splitprism.wlm -Algorithm SHA256
```

If the repository is already checked out, run the submodule update before building. GitHub source archives omit dependency contents. The pinned Fenestra commit is `21a88ca87c81d110f94344d7178009bca3796913`.

The build generates `src/zf_splitprism_stub.h` from the renderer, links the controller, and writes the module and a validation report under `build/`. The controller test needs the generated header, so build first. Seven host suites cover service calls, card preferences, page selection, simulated display transitions, focus tracking, loupe sampling and rendering. They do not test camera timing or establish firmware compatibility.

## Release verification

The tested v7.8 module is 39,172 bytes. SHA-256 follows.

```text
8363be4c978a887f79307f10ef5cecc603e9d850f5a894e5d84da00155c1024b  zf-splitprism.wlm
```

Compiler versions can change the output. Use the release checksum to verify downloads. A matching camera model alone does not establish that a different runtime build is compatible.
