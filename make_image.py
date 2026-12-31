#!/usr/bin/env python3
"""Turns the ORIGINAL Medion PNA 200S / 250T winceimg.bin into the new one.

usage: python make_image.py original_winceimg.bin [output] [--no-serbian-cyrillic]

Works with plain Python 3 on Windows, Linux and macOS. The original is not changed.
--no-serbian-cyrillic takes the four letters that only Serbian uses out of the fonts (needs: pip install fonttools).

Put files of your own into the folder "extras" and they go into \\Windows too. A file named bootlogo.png (320x240)
becomes the start-up picture instead (needs: pip install pillow).
"""
import hashlib, io, os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "tools"))
import battery_page, nls

ORIGINAL = "4dcd19dfb362501914e6370d708be13f563fa3ddea6399d4f710df140156d752"
VA, OFF, ROMHDR, END = 0x8C241000, 0x17C898, 0xF886A4, 0x17C898 + 0xE0CEC0   # second ROM region and its header
COMPRESSED = 0x800

# files of the original that are taken out
FILES = ["mingliu.ttc", "MP3Player.exe", "MP3Player.exe.0407.mui", "MP3Player.exe.0410.mui",
         "MP3Player.exe.0c0A.mui", "MP3Player.exe.040C.mui", "MAIN.exe"]
MODULES = ["largekb.dll"]
SPARE = "ceconfig.h"          # not used by anything: its place in the file table goes to a new file
# HKCR\\CLSID\\{A523DFC7-...}\\IsSIPInputMethod: "1" becomes "-" (inside the compressed default.fdf, both copies)
REGISTRY = [(0x1772F8, 0xD4, 0x94), (0x956F90, 0xD4, 0x94)]
# the place of the Chinese font: everything new goes here
HOLE, HOLE_END = 0x8CA8050C, 0x8CA8050C + 4786488
# file marks. 7 = read-only, hidden, system. Windows CE refuses to open a program that is hidden AND system
MARK_FILE, MARK_OPEN, MARK_PICTURE = 7, 1, 5
SYSTEM_FILES = ("ST.exe", "buttons.cpl")
# the Battery page (dialog 161 of cplmain.cpl), and the list of controls that it shows and hides by itself
CPL_BASE, CPL_LIST = 0x3691000, 0x36924A0
# the start-up picture in nk.exe, and the text "PNA250TWWER16" right behind it
KVA, KOFF, LOGO, TEXT = 0x8C000000, 0x248, 0x8C003478, 0x8C028C78
SERBIAN = (0x402, 0x452, 0x40B, 0x45B)


def stop(text):
    sys.exit(text + " Nothing was written.")


def csum(b):
    b = b + bytes(-len(b) % 4)
    return sum(struct.unpack(">%dI" % (len(b) // 4), b)) & 0xFFFFFFFF


def strip_font(old):
    """New cmap at the end of the font. All other tables stay byte for byte."""
    from fontTools.ttLib import TTFont
    t = TTFont(io.BytesIO(old), lazy=True)
    for s in t["cmap"].tables:
        if s.platformID == 3:
            for c in SERBIAN:
                del s.cmap[c]
    cmap = t["cmap"].compile(t)
    d = bytearray(old + bytes(-len(old) % 4))
    for i in range(struct.unpack_from(">H", d, 4)[0]):
        o = 12 + 16 * i
        tag, _, off, ln = struct.unpack_from(">4sIII", d, o)
        if tag == b"cmap":
            struct.pack_into(">III", d, o + 4, csum(cmap), len(d), len(cmap))
            d[off:off + ln] = bytes(ln)
        if tag == b"head":
            head = off
    d += cmap + bytes(-len(cmap) % 4)
    struct.pack_into(">I", d, head + 8, 0)
    struct.pack_into(">I", d, head + 8, (0xB1B0AFBA - csum(bytes(d))) & 0xFFFFFFFF)
    return bytes(d)


class Rom:
    def __init__(self, data):
        self.d, self.pos = bytearray(data), HOLE
        self.read()

    def off(self, va):
        return va - VA + OFF

    def u32(self, o):
        return struct.unpack_from("<I", self.d, o)[0]

    def name(self, va):
        o = self.off(va)
        return bytes(self.d[o:self.d.index(0, o)]).decode()

    def read(self):
        self.nmod, self.nfile = self.u32(ROMHDR + 16), self.u32(ROMHDR + 48)
        self.mods = ROMHDR + 84
        self.files = self.mods + 32 * self.nmod
        self.entry = {self.name(self.u32(self.files + 28 * i + 20)): self.files + 28 * i for i in range(self.nfile)}

    def blank(self, va, size):
        self.d[self.off(va):self.off(va) + size] = bytes(size)

    def remove(self):
        d, u32, keep_m, keep_f, blank, seen = self.d, self.u32, [], [], [], []
        end = self.files + 28 * self.nfile
        for i in range(self.nmod):
            o = self.mods + 32 * i
            if self.name(u32(o + 16)) not in MODULES:
                keep_m.append(bytes(d[o:o + 32]))
                continue
            seen.append(self.name(u32(o + 16)))
            for s in range(u32(self.off(u32(o + 20))) & 0xFFFF):
                vsize, _, psize, ptr = struct.unpack_from("<4I", d, self.off(u32(o + 24)) + 24 * s)
                blank.append((ptr, min(vsize, psize)))
        for n, o in self.entry.items():
            if n in FILES:
                seen.append(n)
                blank.append((u32(o + 24), u32(o + 16)))
            else:
                keep_f.append(bytes(d[o:o + 28]))
        if sorted(seen) != sorted(FILES + MODULES):
            stop("Not all files were found.")
        for off, old, new in REGISTRY:
            if d[off] != old:
                stop("The registry is not as expected.")
            d[off] = new
        for b in blank:
            self.blank(*b)
        table = b"".join(keep_m) + b"".join(keep_f)
        d[self.mods:end] = table + bytes(end - self.mods - len(table))
        struct.pack_into("<I", d, ROMHDR + 16, len(keep_m))
        struct.pack_into("<I", d, ROMHDR + 48, len(keep_f))
        self.read()

    def body(self, name):
        o = self.entry[name]
        if self.u32(o) & COMPRESSED:
            stop(name + " is compressed.")
        return bytes(self.d[self.off(self.u32(o + 24)):][:self.u32(o + 12)])

    def place(self, data):
        """puts data into the free space and returns its address"""
        self.pos = (self.pos + 4095) & ~4095 if len(data) > 64 else (self.pos + 3) & ~3
        va = self.pos
        self.pos += len(data)
        if self.pos > HOLE_END or any(self.d[self.off(va):self.off(self.pos)]):
            stop("No room.")
        self.d[self.off(va):self.off(self.pos)] = data
        return va

    def put(self, name, data, mark):
        """a file of that name is replaced, otherwise it is added"""
        d, o = self.d, self.entry.get(name)
        if o is not None:
            self.blank(self.u32(o + 24), self.u32(o + 16))
            struct.pack_into("<I", d, o, self.u32(o) & ~COMPRESSED & ~7 | mark)
            struct.pack_into("<II", d, o + 12, len(data), len(data))
            struct.pack_into("<I", d, o + 24, self.place(data))
            return
        o = self.files + 28 * self.nfile
        if o + 28 <= END and not any(d[o:o + 28]):
            self.nfile += 1
            struct.pack_into("<I", d, ROMHDR + 48, self.nfile)
        elif SPARE in self.entry:
            o = self.entry.pop(SPARE)
            self.blank(self.u32(o + 24), self.u32(o + 16))
        else:
            stop("The file table is full: there is no place for " + name + ".")
        stamp = bytes(d[self.entry["wince.nls"] + 4:][:8])
        name_va = self.place(name.encode() + b"\0")
        d[o:o + 28] = struct.pack("<I8sIIII", mark, stamp, len(data), len(data), name_va, self.place(data))
        self.entry[name] = o

    def battery(self):
        """two lines of the Battery page become the check boxes that ST.exe reads. Same number of bytes, in place"""
        d, u32 = self.d, self.u32
        o32 = next(u32(self.mods + 32 * i + 24) for i in range(self.nmod) if self.name(u32(self.mods + 32 * i + 16)) == "cplmain.cpl")
        sec = [struct.unpack_from("<6I", d, self.off(o32) + 24 * i) for i in range(4)]
        at = lambda rva: next(self.off(s[3]) + rva - s[1] for s in sec if s[1] <= rva < s[1] + s[0])
        o = at(CPL_LIST - CPL_BASE + 0x1000)
        if struct.unpack_from("<4I", d, o) != (503, 504, 516, 517):
            stop("The Battery page is not where it should be.")
        struct.pack_into("<4I", d, o, 2047, 2047, 2047, 2047)   # no such controls: the page leaves the check boxes alone
        base = at(0x1F000)

        def find(p, *path):
            n1, n2 = struct.unpack_from("<HH", d, base + p + 12)
            for i in range(n1 + n2):
                k, v = struct.unpack_from("<II", d, base + p + 16 + 8 * i)
                if path[0] in (k, None):
                    return find(v & 0x7FFFFFFF, *path[1:]) if v >> 31 else struct.unpack_from("<II", d, base + v)
        rva, size = find(0, 5, 161, None)
        d[at(rva):at(rva) + size] = battery_page.patch(bytes(d[at(rva):at(rva) + size]))

    def picture(self, png):
        import bootlogo
        from PIL import Image
        k = lambda va: va - KVA + KOFF
        if self.u32(k(0x8C061988)) != LOGO or self.d[k(TEXT):k(TEXT) + 14] != b"PNA250TWWER16\0":
            stop("The start-up picture is not where it should be.")
        self.d[k(LOGO):k(LOGO) + bootlogo.SIZE] = bootlogo.encode(Image.open(png))
        self.d[k(TEXT)] = 0   # the kernel shows no text when it is empty


def folder(name):
    p = os.path.join(HERE, name)
    return {n: os.path.join(p, n) for n in sorted(os.listdir(p)) if not n.startswith(".") and n != "README.md"} if os.path.isdir(p) else {}


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if not args:
        sys.exit(__doc__)
    out = args[1] if len(args) > 1 else "winceimg_new.bin"
    if os.path.abspath(out) == os.path.abspath(args[0]):
        sys.exit("Choose a different output name. Keep your original, it is your way back.")
    data = open(args[0], "rb").read()
    if hashlib.sha256(data).hexdigest() != ORIGINAL:
        stop("This is not the original PNA 200S/250T image that this was made for.")
    rom = Rom(data)
    rom.remove()
    if "--no-serbian-cyrillic" in sys.argv:
        for f in ("tahoma.ttf", "cour.ttf"):
            rom.put(f, strip_font(rom.body(f)), rom.u32(rom.entry[f]) & 7)
    rom.put("wince.nls", nls.make(rom.body("wince.nls")), rom.u32(rom.entry["wince.nls"]) & 7)
    new, logo = folder("bin"), None
    rom.put("windowsce.bmp", open(new.pop("wallpaper.bmp"), "rb").read(), rom.u32(rom.entry["windowsce.bmp"]) & 7)
    for n, p in folder("extras").items():
        if n.lower() == "bootlogo.png":
            logo = p
        else:
            new[n] = p
    for n, p in new.items():
        mark = MARK_FILE if n in SYSTEM_FILES else MARK_PICTURE if n.lower().endswith(".bmp") else MARK_OPEN
        rom.put(n, open(p, "rb").read(), mark)
    rom.battery()
    if logo:
        rom.picture(logo)
    if len(rom.d) != len(data):
        stop("Something went wrong: the size changed.")
    open(out, "wb").write(rom.d)
    print("OK,", rom.nfile, "files,", HOLE_END - rom.pos, "bytes free")
    print("SHA-256", hashlib.sha256(rom.d).hexdigest())
    print("Wrote", out, "- rename it to winceimg.bin on the SD card")


if __name__ == "__main__":
    main()
