#!/usr/bin/env python3
"""Turns the ORIGINAL Medion PNA 200S / 250T winceimg.bin into the unlocked one.

usage: python patch_rom.py original_winceimg.bin [output]

Works with plain Python 3 on Windows, Linux and macOS.
"""
import hashlib, os, struct, sys

ORIGINAL = "4dcd19dfb362501914e6370d708be13f563fa3ddea6399d4f710df140156d752"
EXPECTED = "deaaf62684a34ccbeeca8576fdfc2b55ac3d55204b23663b2f88b741e98825ae"
VA, OFF, ROMHDR = 0x8C241000, 0x17C898, 0xF886A4   # second ROM region and its header
COMPRESSED = 0x800


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    out = sys.argv[2] if len(sys.argv) > 2 else "winceimg_unlocked.bin"
    if os.path.abspath(out) == os.path.abspath(sys.argv[1]):
        sys.exit("Choose a different output name. Keep your original, it is your way back.")
    rom = bytearray(open(sys.argv[1], "rb").read())
    if hashlib.sha256(rom).hexdigest() != ORIGINAL:
        sys.exit("This is not the original PNA 200S/250T image this patch was made for. Nothing was written.")
    here = os.path.dirname(os.path.abspath(__file__))
    exe = open(os.path.join(here, "bin", "launcher.exe"), "rb").read()
    bmp = open(os.path.join(here, "bin", "wallpaper.bmp"), "rb").read()

    u32 = lambda o: struct.unpack_from("<I", rom, o)[0]
    table = ROMHDR + 84 + 32 * u32(ROMHDR + 16)
    files = {}
    for i in range(u32(ROMHDR + 48)):
        e = table + 28 * i
        n = u32(e + 20) - VA + OFF
        files[bytes(rom[n:rom.index(0, n)]).decode()] = e

    def put(entry, va, data):          # store uncompressed and point the file entry at it
        rom[va - VA + OFF:va - VA + OFF + len(data)] = data
        struct.pack_into("<I", rom, entry, u32(entry) & ~COMPRESSED)
        struct.pack_into("<II", rom, entry + 12, len(data), len(data))
        struct.pack_into("<I", rom, entry + 24, va)

    st = files["ST.exe"]
    slot, size = u32(st + 24), u32(st + 16)
    pic = (slot + len(exe) + 0xFFF) & ~0xFFF
    if pic + len(bmp) > slot + size:
        sys.exit("The new files do not fit. Nothing was written.")
    put(st, slot, exe)
    put(files["windowsce.bmp"], pic, bmp)

    if hashlib.sha256(rom).hexdigest() != EXPECTED:
        print("Note: result differs from the released build (normal if you rebuilt launcher.exe or changed the wallpaper).")
    open(out, "wb").write(rom)
    print("OK, wrote", out, "- rename it to winceimg.bin on the SD card")


if __name__ == "__main__":
    main()
