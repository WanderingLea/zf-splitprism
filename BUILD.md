# Build and test v7.17

## Windows with WSL

The release was built with Python 3.13 on Windows and Clang 21 plus LLD in a WSL distribution named Ubuntu. Use a local drive mounted under /mnt in WSL and a checkout path without apostrophes. The host tests also use the Clang sanitizer runtime. A camera, firmware dump and card are unnecessary for building and testing.

In PowerShell, with Git and Python installed, run

```powershell
git clone --recurse-submodules https://github.com/WanderingLea/zf-splitprism.git
Set-Location zf-splitprism
git checkout v7.17
git submodule update --init --recursive
python tools/build.py
wsl -d Ubuntu -- bash tools/test.sh
Get-FileHash build/zf-splitprism.wlm -Algorithm SHA256
```

If the repository is already checked out, run the submodule update before building. GitHub source archives omit dependency contents. The pinned Fenestra commit is `21a88ca87c81d110f94344d7178009bca3796913`.

The build generates `src/zf_splitprism_stub.h` from the renderer, links the controller, and writes the module and a validation report under `build/`. The controller test needs the generated header, so build first. Eight host suites cover service calls, SD logging, card preferences, page selection, simulated display transitions, focus tracking, loupe sampling and rendering. They do not test camera timing or establish firmware compatibility.

## Release verification

The tested v7.17 module is 50,314 bytes. SHA-256 follows.

```text
9fcdafb2f9e62f599ef8f05c776cb8a484fb436aca96d9e03f369a0d69e6a7d9  zf-splitprism.wlm
```

Compiler versions can change the output. Use the release checksum to verify downloads. A matching camera model alone does not establish that a different runtime build is compatible.

## Reading an SD log

From the repository root, replace the example filename with your saved log.

```powershell
python tools/read_trace.py G:\FENESTRA\SP123456.LOG -o build/traces/run01
```

Use a new output directory for each run. The tool writes a full CSV and an events CSV. Each session stops at 32 MiB. The reader checks record checksums and can recover valid records after damaged sections. Logging is optional and may affect refresh timing.
