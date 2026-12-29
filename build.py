#!/usr/bin/env python3
"""Builds bin/launcher.exe and bin/Buttons.exe for Windows CE 4.2 (ARMv4).

Needs: clang, ld.lld, llvm-objcopy, llvm-nm. No Microsoft SDK is required:
the programs import coredll.dll by ordinal and the PE file is written here.
"""
import os, struct, subprocess, tempfile

ROOT = os.path.dirname(os.path.abspath(__file__))
# coredll.dll ordinals, read from the export table of the device's own ROM
ORD = {
    "Sleep": 496,
    "FindWindowW": 286,
    "ShowWindow": 266,
    "CreateProcessW": 493,
    "RegOpenKeyExW": 461,
    "RegQueryValueExW": 463,
    "RegCloseKey": 455,
    "CreateFileW": 168,
    "ReadFile": 170,
    "WriteFile": 171,
    "CloseHandle": 553,
    "RegisterClassW": 95,
    "CreateWindowExW": 246,
    "GetMessageW": 861,
    "DispatchMessageW": 859,
    "DefWindowProcW": 264,
    "BeginPaint": 260,
    "EndPaint": 261,
    "FillRect": 935,
    "DrawTextW": 945,
    "DrawEdge": 932,
    "InvalidateRect": 250,
    "PostQuitMessage": 866,
    "SetForegroundWindow": 702,
    "ExitThread": 6,
    "CreateSolidBrush": 931,
    "SetBkMode": 923,
    "SetTextColor": 924,
    "DestroyWindow": 265,
    "MessageBoxW": 858,
    "PostMessageW": 865,
    "VirtualAlloc": 524,
    "VirtualCopy": 560,
    "VirtualFree": 525,
    "CreateThread": 492,
    "SetThreadPriority": 514,
    "keybd_event": 833
}
TARGETS = {
    "launcher.exe": ("launcher/launcher.c", "launcher/link.ld", ["Sleep", "FindWindowW", "ShowWindow", "CreateProcessW", "RegOpenKeyExW", "RegQueryValueExW", "RegCloseKey", "CreateFileW", "ReadFile", "WriteFile", "CloseHandle"]),
    "Buttons.exe": ("buttons/buttons.c", "buttons/link.ld", ["RegisterClassW", "CreateWindowExW", "GetMessageW", "DispatchMessageW", "DefWindowProcW", "BeginPaint", "EndPaint", "FillRect", "DrawTextW", "DrawEdge", "InvalidateRect", "PostQuitMessage", "SetForegroundWindow", "ExitThread", "CreateSolidBrush", "SetBkMode", "SetTextColor", "DestroyWindow", "MessageBoxW", "ShowWindow", "FindWindowW", "PostMessageW", "VirtualAlloc", "VirtualCopy", "VirtualFree", "Sleep", "CreateThread", "SetThreadPriority", "CreateFileW", "ReadFile", "WriteFile", "CloseHandle", "keybd_event"]),
}
BASE = 0x10000


def run(*a):
    return subprocess.check_output(a, text=True)


def import_asm(names):
    s = '.syntax unified\n.arm\n.section .text.stubs,"ax"\n'
    for n in names:
        s += f".global {n}\n{n}:\n ldr ip,1f\n ldr pc,[ip]\n1: .word iat_{n}\n"
    s += '.section .imp,"aw"\n.global imports\nimports:\n .word ilt-0x10000,0,0,dll-0x10000,iat-0x10000\n .word 0,0,0,0,0\nilt:\n'
    s += "".join(f" .word 0x80000000+{ORD[n]}\n" for n in names)
    s += " .word 0\n.global iat\niat:\n"
    s += "".join(f"iat_{n}: .word 0x80000000+{ORD[n]}\n" for n in names)
    s += ' .word 0\n.global iatend\niatend:\ndll: .asciz "COREDLL.dll"\n.balign 4\n'
    return s


def pe_file(code, sym):
    """One read/write/execute section at 0x11000, no relocations, CE GUI subsystem."""
    raw = (len(code) + 0x1FF) & ~0x1FF
    h = bytearray(0x400)
    h[0:2] = b"MZ"
    pe = 0x80
    struct.pack_into("<I", h, 0x3C, pe)
    struct.pack_into("<4sHHIIIHH", h, pe, b"PE\0\0", 0x1C0, 1, 0, 0, 0, 224, 0x10F)
    o = pe + 24
    struct.pack_into("<HBBIIIIII", h, o, 0x10B, 6, 20, raw, 0, 0, sym["start"] - BASE, 0x1000, 0x1000)
    size = 0x1000 + ((len(code) + 0xFFF) & ~0xFFF)
    struct.pack_into("<IIIHHHHHHIIIIHH", h, o + 28, BASE, 0x1000, 0x200, 4, 0, 0, 0, 3, 0, 0, size, 0x400, 0, 9, 0)
    struct.pack_into("<IIIIII", h, o + 72, 0x10000, 0x1000, 0x100000, 0x1000, 0, 16)
    struct.pack_into("<II", h, o + 96 + 8 * 1, sym["imports"] - BASE, 40)
    struct.pack_into("<II", h, o + 96 + 8 * 12, sym["iat"] - BASE, sym["iatend"] - sym["iat"])
    struct.pack_into("<8sIIIIIIHHI", h, o + 224, b".text", len(code), 0x1000, raw, 0x400, 0, 0, 0, 0, 0xE0000020)
    return bytes(h) + code.ljust(raw, b"\0")


def build(out, src, ld, names):
    with tempfile.TemporaryDirectory() as t:
        p = lambda n: os.path.join(t, n)
        open(p("imp.s"), "w").write(import_asm(names))
        run("clang", "--target=armv4-none-eabi", "-marm", "-Os", "-ffreestanding", "-fno-builtin", "-fshort-wchar",
            "-fno-pic", "-fno-stack-protector", "-fno-unwind-tables", "-mno-unaligned-access", "-ffunction-sections",
            "-Wall", "-Werror", "-c", os.path.join(ROOT, "src", src), "-o", p("a.o"))
        run("clang", "--target=armv4-none-eabi", "-c", p("imp.s"), "-o", p("i.o"))
        run("ld.lld", "-T", os.path.join(ROOT, "src", ld), "-e", "start", p("a.o"), p("i.o"), "-o", p("a.elf"))
        run("llvm-objcopy", "-O", "binary", "--only-section=.text", p("a.elf"), p("a.bin"))
        sym = {l.split()[2]: int(l.split()[0], 16) for l in run("llvm-nm", p("a.elf")).splitlines() if len(l.split()) == 3}
        data = pe_file(open(p("a.bin"), "rb").read(), sym)
    os.makedirs(os.path.join(ROOT, "bin"), exist_ok=True)
    open(os.path.join(ROOT, "bin", out), "wb").write(data)
    print("built bin/%s (%d bytes)" % (out, len(data)))


if __name__ == "__main__":
    for out, (src, ld, names) in TARGETS.items():
        build(out, src, ld, names)
