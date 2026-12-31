"""Build script for zf-splitprism.wlm L07 (Nikon Zf C 3.01, Fenestra ABI 1).

1. Compiles src/stub_render.c into a flat, zero-relocation position-independent AArch64 binary
   via WSL clang + ld.lld, verifies entry at offset 0 and size <= 24 KiB, and generates src/zf_splitprism_stub.h.
2. Compiles src/module.c + Fenestra/src/memory.c into an AArch64 freestanding PIE ELF.
3. Packs the ELF into build/zf-splitprism.wlm with the exact zf-c301 Fenestra identity hash
   observed in the flashed zf-mods v0.5.5 EG, and runs Fenestra's validate_package preflight.
"""
import hashlib
import shutil
import json
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FENESTRA = ROOT / "deps" / "Fenestra"
BUILD = ROOT / "build" / "l07"
SRC = ROOT / "src"

# Exact FX_TARGET_MODULE_IDENTITY extracted from flashed zf-mods v0.5.5 EG (offset 0x84570)
ZF_C301_IDENTITY_HEX = "6891edd22d9a40042e4718480d29082682bbd12aea172c51f4f164b97f74fe08"
REQUIRED_CAPS = 0x3F0000  # QUERY|MEMORY|FILES|NATIVE|MENU|BINDING


def win_to_wsl(p: Path) -> str:
    s = str(p.resolve())
    drive = s[0].lower()
    rest = s[2:].replace("\\", "/")
    return f"/mnt/{drive}{rest}"


def run_wsl(cmd: str) -> None:
    res = subprocess.run(
        ["wsl", "-d", "Ubuntu", "--", "bash", "-lc", cmd],
        capture_output=True,
    )
    out = res.stdout.decode("utf-8", "replace")
    err = res.stderr.decode("utf-8", "replace")
    if res.returncode != 0:
        if out.strip():
            print(out.strip())
        if err.strip():
            print(err.strip(), file=sys.stderr)
        raise RuntimeError(f"WSL command failed ({res.returncode}): {cmd}")
    if out.strip():
        print(out.strip())


def extract_elf_symbols(elf: bytes) -> dict[str, int]:
    shoff = struct.unpack_from("<Q", elf, 40)[0]
    shentsize, shnum, _ = struct.unpack_from("<HHH", elf, 58)
    secs = [struct.unpack_from("<IIQQQQIIQQ", elf, shoff + i * shentsize) for i in range(shnum)]
    syms: dict[str, int] = {}
    for s in secs:
        sh_type, sh_off, sh_size, sh_link, sh_entsize = s[1], s[4], s[5], s[6], s[9]
        if sh_type == 2 and sh_entsize == 24:  # SHT_SYMTAB
            str_off = secs[sh_link][4]
            for o in range(0, sh_size, 24):
                st_name, _, _, _, st_value, _ = struct.unpack_from("<IBBHQQ", elf, sh_off + o)
                if st_name:
                    end = elf.find(b"\x00", str_off + st_name)
                    name = elf[str_off + st_name : end].decode("ascii", "replace")
                    syms[name] = st_value
    return syms


def build_stub() -> bytes:
    BUILD.mkdir(parents=True, exist_ok=True)
    stub_ld = BUILD / "stub.ld"
    stub_ld.write_text(
        "ENTRY(zf_splitprism_stub_entry)\n"
        "SECTIONS {\n"
        "  . = 0x0;\n"
        "  .text : {\n"
        "    KEEP(*(.text.entry))\n"
        "    . = ALIGN(16);\n"
        "    KEEP(*(.text.rect_hook))\n"
        "    *(.text*)\n"
        "    *(.rodata*)\n"
        "  }\n"
        "  /DISCARD/ : { *(.comment*) *(.note*) *(.eh_frame*) *(.ARM*) }\n"
        "}\n",
        encoding="utf-8",
    )

    src_w = win_to_wsl(SRC / "stub_render.c")
    inc_w = win_to_wsl(SRC)
    obj_w = win_to_wsl(BUILD / "stub.o")
    elf_w = win_to_wsl(BUILD / "stub.elf")
    ld_w = win_to_wsl(stub_ld)

    run_wsl(
        f"clang --target=aarch64-none-elf -std=c11 -Oz -mcmodel=tiny -fomit-frame-pointer -Wall -Wextra -Werror "
        f"-ffreestanding -fno-builtin -mgeneral-regs-only -mstrict-align "
        f"-fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables "
        f"-fpie -ffunction-sections -fdata-sections -I '{inc_w}' -c '{src_w}' -o '{obj_w}' && "
        f"ld.lld -m aarch64elf -T '{ld_w}' --gc-sections -nostdlib '{obj_w}' -o '{elf_w}'"
    )

    elf = (BUILD / "stub.elf").read_bytes()
    entry = struct.unpack_from("<Q", elf, 24)[0]
    if entry != 0:
        raise RuntimeError(f"Stub entry expected at 0x0, got 0x{entry:x}")
    syms = extract_elf_symbols(elf)
    hook_off = shm_slot_off = 0  # L07 does not install a drawing hook.
    shoff = struct.unpack_from("<Q", elf, 40)[0]
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", elf, 58)
    str_off = struct.unpack_from("<Q", elf, shoff + shstrndx * shentsize + 24)[0]
    stub_bin = None
    for i in range(shnum):
        off = shoff + i * shentsize
        sh_name, sh_type, sh_flags, sh_addr, sh_off, sh_size = struct.unpack_from("<IIQQQQ", elf, off)
        end = elf.find(b"\x00", str_off + sh_name)
        name = elf[str_off + sh_name : end].decode("ascii", "replace")
        if sh_type == 4 and (sh_flags & 2):
            raise RuntimeError(f"Stub contains allocated RELA section {name}!")
        if name in (".data", ".bss", ".got", ".got.plt") and sh_size > 0:
            raise RuntimeError(f"Stub contains forbidden section {name} ({sh_size} bytes)!")
        if name == ".text":
            if sh_addr != 0:
                raise RuntimeError(f"Stub .text expected at addr 0, got 0x{sh_addr:x}")
            stub_bin = elf[sh_off : sh_off + sh_size]
    if not stub_bin:
        raise RuntimeError("Missing .text in stub.elf")
    if len(stub_bin) % 4 != 0:
        stub_bin += b"\x00" * (4 - (len(stub_bin) % 4))
    (BUILD / "stub.bin").write_bytes(stub_bin)
    if len(stub_bin) == 0 or len(stub_bin) > 0x6000:
        raise RuntimeError(f"Stub size exceeds 24 KiB cave: {len(stub_bin)} bytes")

    lines = [
        "/* Auto-generated from src/stub_render.c -- DO NOT EDIT */",
        "#ifndef ZF_SPLITPRISM_STUB_H",
        "#define ZF_SPLITPRISM_STUB_H",
        "#include <stdint.h>",
        f"#define ZF_SPLITPRISM_STUB_BYTES {len(stub_bin)}u",
        f"#define ZF_SP_HOOK_OFF           {hook_off}u",
        f"#define ZF_SP_SHM_SLOT_OFF       {shm_slot_off}u",
        f"static const uint8_t zf_splitprism_stub[{len(stub_bin)}] = {{",
    ]
    for i in range(0, len(stub_bin), 16):
        chunk = stub_bin[i : i + 16]
        lines.append("    " + ", ".join(f"0x{b:02x}u" for b in chunk) + ",")
    lines += ["};", "#endif /* ZF_SPLITPRISM_STUB_H */", ""]
    (SRC / "zf_splitprism_stub.h").write_text("\n".join(lines), encoding="utf-8")
    print(f"[stub] Built {len(stub_bin)} bytes (hook=0x{hook_off:x}, shm_slot=0x{shm_slot_off:x}, SHA-256: {hashlib.sha256(stub_bin).hexdigest()[:16]}...)")
    return stub_bin


def build_module() -> Path:
    sys.path.insert(0, str(FENESTRA / "host"))
    from pack_module import pack
    from module_header import validate_package

    mod_c = win_to_wsl(SRC / "module.c")
    mem_c = win_to_wsl(FENESTRA / "src" / "memory.c")
    inc_fen = win_to_wsl(FENESTRA / "include")
    inc_src = win_to_wsl(SRC)
    mod_o = win_to_wsl(BUILD / "module.o")
    mem_o = win_to_wsl(BUILD / "memory.o")
    mod_elf = win_to_wsl(BUILD / "zf-splitprism.elf")

    flags = (
        "--target=aarch64-none-elf -std=c11 -O2 -Wall -Wextra -Werror "
        "-Wconversion -Wshadow -ffreestanding -fno-builtin -mgeneral-regs-only "
        "-mstrict-align -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables "
        "-fpie -ffunction-sections -fdata-sections -DFX_FREESTANDING=1 "
        f"-I '{inc_fen}' -I '{inc_src}'"
    )
    run_wsl(
        f"clang {flags} -c '{mod_c}' -o '{mod_o}' && "
        f"clang {flags} -c '{mem_c}' -o '{mem_o}' && "
        f"ld.lld -m aarch64elf -pie --no-dynamic-linker -Bsymbolic --gc-sections "
        f"-z max-page-size=4096 -e fenestra_module_entry '{mod_o}' '{mem_o}' -o '{mod_elf}'"
    )

    identity = bytes.fromhex(ZF_C301_IDENTITY_HEX)
    elf_bytes = (BUILD / "zf-splitprism.elf").read_bytes()
    wlm_bytes = pack(elf_bytes, identity, REQUIRED_CAPS, entry_abi=1)
    preflight = validate_package(wlm_bytes, identity)

    wlm_path = BUILD / "zf-splitprism.wlm"
    wlm_path.write_bytes(wlm_bytes)
    report = {
        "file": str(wlm_path),
        "id": "zf-splitprism",
        "target": "zf-c301",
        "identity": ZF_C301_IDENTITY_HEX,
        "bytes": len(wlm_bytes),
        "sha256": hashlib.sha256(wlm_bytes).hexdigest(),
        "preflight": preflight,
    }
    (BUILD / "module.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("[wlm] PASS:", json.dumps(report, indent=2))
    return wlm_path


if __name__ == "__main__":
    variants = {"--main":"SP_MAIN 1", "--route-probe":"SP_ROUTE_PROBE 1", "--baseline":"SP_LAB 1",
                "--fast":"SP_LAB 2", "--detail":"SP_LAB 3", "--bubble":"SP_LAB 4"}
    if len(sys.argv)==2 and sys.argv[1] in variants:
        BUILD = BUILD / sys.argv[1][2:]
        stage = BUILD / "src"
        stage.mkdir(parents=True, exist_ok=True)
        for path in SRC.iterdir():
            if path.suffix in (".c", ".h") and path.name != "zf_splitprism_stub.h":
                shutil.copyfile(path, stage / path.name)
        SRC = stage
        for name in ("stub_render.c", "module.c"):
            path = SRC / name
            path.write_bytes(f"#define {variants[sys.argv[1]]}\n".encode() + path.read_bytes())
    elif sys.argv[1:]:
        raise SystemExit("usage: build.py [--main|--route-probe|--baseline|--fast|--detail|--bubble]")
    build_stub()
    build_module()
