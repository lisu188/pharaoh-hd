"""Check the WSL cross build, optionally executing gameplay and display tests in a private VM."""

import argparse
import difflib
import hashlib
import os
from pathlib import Path
import re
import shutil
import stat
import struct
import subprocess
import tempfile

from fixtures import IMAGE, INPUTS, sections, tables

BASE = Path(__file__).resolve().parent
DISPLAY_MODES = {"hd": (1920, 1080), "4k": (3840, 2160)}
SUITES = ("guards", "age", "win", "orders", "finance", "city", "advice")
OUTPUTS = {
    "mod-sections.bin",
    "logic.s",
    "models.h",
    "driver.o",
    "cases.o",
    "start.o",
    "cases.elf",
    "checked.bin",
    "panel.bin",
    "PharaohHD.exe",
    "Pharaoh4K.exe",
    "frame.raw",
}
CFLAGS = [
    "gcc",
    "-m32",
    "-Os",
    "-fno-delete-null-pointer-checks",
    "-nostdlib",
    "-ffreestanding",
    "-fno-pie",
    "-fno-stack-protector",
    "-fno-asynchronous-unwind-tables",
    "-Wall",
    "-Wextra",
    "-Werror",
    "-I",
    BASE / "game",
    "-I",
    ".",
    "-c",
]
QEMU = [
    "qemu-system-i386",
    "-machine",
    "pc,accel=tcg",
    "-m",
    "272M",
    "-smp",
    "1",
    "-no-reboot",
    "-nodefaults",
    "-display",
    "none",
    "-nic",
    "none",
    "-serial",
    "none",
    "-parallel",
    "none",
    "-monitor",
    "none",
    "-debugcon",
    "stdio",
    "-device",
    "isa-debug-exit,iobase=0xf4,iosize=0x04",
    "-kernel",
    "cases.elf",
]


def check_dll(dll):
    # The test VM intentionally recognizes just the layout linked by Win32Cross.cmake.
    # A different toolchain can produce a valid DLL with a layout this fixture cannot use.
    info = subprocess.check_output(
        ["objdump", "-p", "-h", dll], text=True, env=dict(os.environ, LC_ALL="C")
    )
    for pattern in (
        r"file format pei-i386$",
        r"^\s*DLL$",
        r"^Magic\s+010b\b",
        r"^AddressOfEntryPoint\s+00001000$",
        r"^ImageBase\s+10000000$",
        r"^\s*DYNAMIC_BASE$",
        r"^\s*NX_COMPAT$",
        r"^Entry c 00003054 00000018 Import Address Table",
    ):
        if not re.search(pattern, info, re.M):
            raise ValueError(f"Unexpected cross-build layout, missing {pattern}")
    layout = re.findall(r"^\s*\d+ (\.\S+)\s+[0-9a-f]+ +([0-9a-f]+) ", info, re.M)
    if layout != [
        (".text", "10001000"),
        (".rdata", "10002000"),
        (".idata", "10003000"),
        (".reloc", "10004000"),
    ]:
        raise ValueError(f"Different section layout {layout}")
    if re.findall(r"DLL Name: (\S+)", info) != ["KERNEL32.dll"]:
        raise ValueError("Unexpected dependencies")
    imports = info.split("DLL Name: KERNEL32.dll", 1)[1].split("\n\n", 1)[0]
    names = re.findall(r"^\s*[0-9a-f]+\s+\d+\s+([A-Za-z0-9_]+)\s*$", imports, re.M)
    if names != [
        "GetModuleHandleA",
        "GetCurrentProcess",
        "VirtualProtect",
        "FlushInstructionCache",
        "OutputDebugStringA",
    ]:
        raise ValueError(f"Unexpected import order {names}")
    print(
        f"PASS  PE32 x86 DLL, five Kernel32 imports, SHA-256 {hashlib.sha256(dll.read_bytes()).hexdigest()}",
        flush=True,
    )


def game_inputs(game):
    data = {}
    for name, (size, digest) in INPUTS.items():
        path = game / name
        if not path.is_file() or path.stat().st_size != size:
            raise SystemExit(f"Missing or different input {path}")
        data[name] = path.read_bytes()
        if hashlib.sha256(data[name]).hexdigest() != digest:
            raise SystemExit(f"Unsupported input {path}")
    print("PASS  All four game inputs match the recorded SHA-256 values.", flush=True)
    return data


def display_inputs(game):
    """Prepare a compact sprite table from local, hash-checked SG3 and 555 slices."""
    groups = [
        # Archive, first record, count, first test ID, metadata hash, pixel hash.
        (
            "General",
            157,
            4,
            157,
            "c2e2acd89897e9d6157f63d996e4a629a14d3c7cfe6315786ee90222862b1cb7",
            "6f1a269e15cfac6feaa2314c02bb47098ec92d96a915352f766e4b9ede3990d2",
        ),
        (
            "General",
            1535,
            268,
            1535,
            "7efc062b204c6200971e8cdc6401ee48922d908260d02d9682314bf450f8ab59",
            "f89558a654a43b3f9a0b9336dca0773d0474a4dc0f85f9069d75efb955e9b992",
        ),
        (
            "General",
            2215,
            160,
            2215,
            "965506c27afd5bdf9c892e516a3b4d69acc5aecf80e143278ab2d93124d115dc",
            "81fb5d48e2d95cc770a5d2091be95f3de3499ee5cb7c142d288659e18ad8703e",
        ),
        (
            "Senate",
            67,
            1,
            67,
            "cf7b351935c64ade4050f310f39de1af97cf0fa2e4d1109a97a36b46a069d6a8",
            "a4b9b0e1f568c00374bedf05f35765ca0ee79ed07c7d10f72cc9e6ba2a3456bf",
        ),
        (
            "map_panels",
            68,
            3,
            68,
            "2ca4b23d9caaf3219ef0ae903de6dba3d2662ad5a33b2092621c3c3f128e79b9",
            "e4e27f39bc524b92947d4807ba5e5569b28cc1673e86b4db3052a78919e5c6db",
        ),
        (
            "Fonts",
            201,
            268,
            201,
            "7c80e73f55e754ad57bddc0b72bacc674630a2287bcdbfbf7b2a7977b391c2c1",
            "61d224e138cf3fc841e417cb1be8de8d8d2cf15095bef41c5501f50e6463f3c6",
        ),
        (
            "Empire",
            0,
            1,
            21,
            "b919271e4e743de5288f9f505c248103ec3c9ac7667167d86b5666c72f45c39d",
            "f7db796f6a8c1e6b8e279d0af3da5ee793ae373028cbe5bd877af4591869f306",
        ),
        (
            "Terrain",
            41,
            10,
            10,
            "bf25146de99c08706415787fc0cc14bbc95f538c4eac895939e90b778a84a8c8",
            "89e9bbd8bdeb5d4a590a654afa1ac97add8e40027add7521ec37b438f2af2987",
        ),
    ]
    blocks = bytearray()
    for archive, start, count, first, records_hash, pixels_hash in groups:
        external = archive in ("Senate", "map_panels")
        base = game / "Data" / ("Pharaoh_Unloaded" if external else "Pharaoh_" + archive)
        if archive == "Empire":
            base = game / "Data" / archive
        pixel_file = base.with_name(archive + ".555") if external else base.with_suffix(".555")
        with base.with_suffix(".sg3").open("rb") as stream:
            stream.seek(53544 if archive in ("Empire", "Fonts") else 55080 + 64 * start)
            records = stream.read(64 * count)
        if hashlib.sha256(records).hexdigest() != records_hash:
            raise SystemExit(f"Unexpected sprite records in {base}")
        pos = struct.unpack_from("<I", records)[0]
        last, size = struct.unpack_from("<II", records, len(records) - 64)
        with pixel_file.open("rb") as stream:
            stream.seek(0 if external else pos)
            pixels = stream.read(last + size - pos)
        if hashlib.sha256(pixels).hexdigest() != pixels_hash:
            raise SystemExit(f"Unexpected sprite pixels in {base}")
        blocks.extend(struct.pack("<4I", first, count, pos, len(pixels)))
        blocks.extend(records)
        blocks.extend(pixels)
        blocks.extend(bytes(-len(blocks) % 4))
    print("PASS  All display resource ranges match.", flush=True)
    return blocks + bytes(16)


def copy_name(profile):
    return "Pharaoh4K.exe" if profile == "4k" else "PharaohHD.exe"


def check_copy(work, program, original, profile):
    """Ensure the optional offline tool can create only a fresh, matching copy."""
    game, output = work / "Pharaoh.exe", work / copy_name(profile)
    other = work / copy_name("hd" if profile == "4k" else "4k")
    other.write_bytes(b"existing installation")

    def invoke(accepted):
        result = subprocess.run([program], cwd=work, capture_output=True, timeout=15)
        if other.read_bytes() != b"existing installation":
            raise RuntimeError("The copy tool modified the other resolution's executable")
        if result.returncode != (0 if accepted else 1):
            raise RuntimeError(
                f"Unexpected result {result.returncode} from {program}: {result.stderr}"
            )

    altered = bytearray(original)
    altered[0x1000] ^= 1
    for invalid in (b"", original[:-1], original + b"x", altered):
        game.write_bytes(invalid)
        invoke(False)
        if output.exists() or game.read_bytes() != invalid:
            raise RuntimeError("The copy tool modified files for an unsupported release")
    game.write_bytes(original)
    invoke(True)
    changed = output.read_bytes()
    if (
        len(changed) != len(original)
        or changed[0x16E24D:] != original[0x16E24D:]
        or changed[:0x1000] != original[:0x1000]
    ):
        raise RuntimeError("The offline copy changed data outside the code section")
    invoke(False)
    if game.read_bytes() != original or output.read_bytes() != changed:
        raise RuntimeError("The copy tool overwrote an existing file")
    print(
        f"PASS  Verified separate {output.name} copy, SHA-256 {hashlib.sha256(changed).hexdigest()}",
        flush=True,
    )


def prepare_suite(work, suite, profile, capture):
    ranges, parts = sections(suite)
    for a, b in ranges:
        if not (IMAGE + 0x1000 <= a < b <= IMAGE + INPUTS["Pharaoh.exe"][0]) or a in parts:
            raise ValueError("Invalid source interval")
        parts[a] = f'.incbin "Pharaoh.exe",{a-IMAGE},{b-a}'
    with (work / "logic.s").open("w") as stream:
        print('.section .logic,"ax"', file=stream)
        for va, assembly in sorted(parts.items()):
            # A missing game path must stop the VM instead of running through empty space.
            fill = ",0xcc" if va < 0x56F000 else ""
            print(f".org {va-IMAGE}{fill}\n{assembly}", file=stream)
        print('.section .resources,"a"\n.incbin "Pharaoh_Text.eng"', file=stream)
        if suite == "guards" and (work / copy_name(profile)).is_file():
            print(f'.section .offline,"a"\n.incbin "{copy_name(profile)}",0,0x16f000', file=stream)
        if suite == "display":
            print('.section .art,"a"\n.incbin "panel.bin"', file=stream)
    extra = ["-DCAPTURE"] if capture else []
    if profile == "4k":
        extra.append("-DPHARAOH_4K")
    subprocess.run(
        [*CFLAGS, *extra, BASE / "game" / (suite + ".c"), "-o", "cases.o"], cwd=work, check=True
    )
    subprocess.run(["as", "--32", BASE / "start.s", "-o", "start.o"], cwd=work, check=True)
    return ranges


def verify_game_code(work, ranges, original):
    subprocess.run(
        ["objcopy", "-O", "binary", "-j", ".logic", "cases.elf", "checked.bin"],
        cwd=work,
        check=True,
    )
    observed = (work / "checked.bin").read_bytes()
    for a, b in ranges:
        if observed[a - IMAGE : b - IMAGE] != original[a - IMAGE : b - IMAGE]:
            raise RuntimeError(f"Game bytes differ at {a:#x} through {b-1:#x}")


def run_suite(work, suite, original, profile, capture=None):
    ranges = prepare_suite(work, suite, profile, bool(capture))
    for mode in ([2] if suite == "guards" else [0, 1]):
        subprocess.run(
            [
                "ld",
                "-melf_i386",
                f"--defsym=fixed_mode={mode}",
                "-T",
                BASE / "cases.ld",
                "-o",
                "cases.elf",
                "start.o",
                "driver.o",
                "cases.o",
            ],
            cwd=work,
            check=True,
        )
        if ranges:
            verify_game_code(work, ranges, original)
        command = QEMU.copy()
        if capture and mode == 1:
            command.extend(
                [
                    "-chardev",
                    "file,id=frame,path=frame.raw",
                    "-device",
                    "isa-debugcon,iobase=0xe8,chardev=frame",
                ]
            )
        result = subprocess.run(
            command, cwd=work, stdout=subprocess.PIPE, timeout=120 if mode == 2 or capture else 45
        )
        case = suite + (".fixed" if mode == 1 else "")
        if mode == 2 and profile:
            case = f"guards.{profile}"
        if suite == "display" and mode == 1 and profile == "4k":
            case = "display.4k"
        if result.returncode != 33:  # start.s writes 16 to the exit port after success.
            raise RuntimeError(
                f"{case} exited with {result.returncode}\n{result.stdout.decode(errors='replace')}"
            )
        reference = BASE / "expected" / (case + ".txt")
        if result.stdout != reference.read_bytes():
            diff = difflib.unified_diff(
                reference.read_text().splitlines(True),
                result.stdout.decode(errors="replace").splitlines(True),
                fromfile=str(reference),
                tofile=case + " observed",
            )
            raise RuntimeError("".join(diff))
        if capture and mode == 1:
            frame = (work / "frame.raw").read_bytes()
            width, height = DISPLAY_MODES[profile]
            if len(frame) != width * height * 2:
                raise RuntimeError(f"Incomplete {width} x {height} frame")
            # Write an unscaled, top-down 16-bit BMP directly from the VM framebuffer.
            with capture.open("xb") as file:
                file.write(struct.pack("<2sIII", b"BM", 54 + len(frame), 0, 54))
                file.write(
                    struct.pack(
                        "<IiiHHIIiiII", 40, width, -height, 1, 16, 0, len(frame), 0, 0, 0, 0
                    )
                )
                file.write(frame)
        print(f"PASS  {case}", flush=True)


def dispose(work):
    # All subprocesses are finished. Only unlink the known, single-use files we created.
    allowed = set(INPUTS) | OUTPUTS
    files = list(work.iterdir())
    size = 0
    for p in files:
        info = p.lstat()
        if (
            p.name not in allowed
            or not stat.S_ISREG(info.st_mode)
            or info.st_uid != os.getuid()
            or info.st_nlink != 1
            or info.st_dev != work.stat().st_dev
            or p.is_mount()
            or p.resolve().parent != work
        ):
            raise RuntimeError(f"Unexpected output {p}, kept for inspection")
        size += info.st_size
    for p in files:
        p.unlink()
    work.rmdir()
    print(f"Removed {size} temporary bytes from {work}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    display = parser.add_mutually_exclusive_group()
    display.add_argument(
        "--hd", dest="profile", action="store_const", const="hd", help="Test Full HD"
    )
    display.add_argument(
        "--4k", dest="profile", action="store_const", const="4k", help="Test 4K UHD"
    )
    parser.add_argument("--dll", type=Path, required=True)
    parser.add_argument("--game", type=Path, help="Local English GOG game directory for QEMU tests")
    parser.add_argument("--copy-tool", type=Path, help="Compare the offline HD copy with the DLL")
    parser.add_argument("--capture", type=Path, help="Write an HD test frame to a new BMP file")
    args = parser.parse_args()
    if (args.copy_tool or args.capture) and not (args.profile and args.game):
        parser.error("--copy-tool and --capture need --game and either --hd or --4k")
    dll = args.dll.resolve(strict=True)
    check_dll(dll)
    if not args.game:
        return
    for tool in ("qemu-system-i386", "gcc", "as", "ld", "objcopy"):
        if not shutil.which(tool):
            raise SystemExit(f"Missing tool {tool}")
    data = game_inputs(args.game)
    work = Path(tempfile.mkdtemp(prefix="pharaoh-mod-test-")).resolve()
    try:
        for name, contents in data.items():
            (work / name).write_bytes(contents)
        tables(work)
        subprocess.run(
            ["objcopy", "-j", ".text", "-j", ".rdata", "-O", "binary", dll, "mod-sections.bin"],
            cwd=work,
            check=True,
        )
        defines = ["-DPHARAOH_HD"] if args.profile else []
        if args.profile == "4k":
            defines.append("-DPHARAOH_4K")
        if args.copy_tool:
            check_copy(work, args.copy_tool.resolve(strict=True), data["Pharaoh.exe"], args.profile)
            defines.append("-DPHARAOH_COMPARE_COPY")
        subprocess.run(
            [*CFLAGS, *defines, BASE / "driver.c", "-o", "driver.o"], cwd=work, check=True
        )
        for suite in SUITES:
            run_suite(work, suite, data["Pharaoh.exe"], args.profile)
        if args.profile:
            (work / "panel.bin").write_bytes(display_inputs(args.game))
            run_suite(work, "display", data["Pharaoh.exe"], args.profile, args.capture)
    finally:
        dispose(work)


if __name__ == "__main__":
    main()
