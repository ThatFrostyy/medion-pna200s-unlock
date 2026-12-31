"""The start-up picture. bootlogo.py PICTURE.png OUT.bin turns a 320x240 picture into what the kernel copies to the screen:
240x320 pixels of 16 bits (5-6-5), a quarter turn, because the panel stands upright inside the device."""
import struct, sys
from PIL import Image

SIZE = 240 * 320 * 2


def encode(im):
    im = im.convert("RGB")
    if im.size != (320, 240):
        raise ValueError("The picture must be 320x240.")
    return b"".join(struct.pack("<H", r >> 3 << 11 | g >> 2 << 5 | b >> 3) for r, g, b in im.rotate(-90, expand=True).getdata())


def decode(d):
    im = Image.new("RGB", (240, 320))
    im.putdata([((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31) for v in struct.unpack("<%dH" % (240 * 320), d)])
    return im.rotate(90, expand=True)


if __name__ == "__main__":
    open(sys.argv[2], "wb").write(encode(Image.open(sys.argv[1])))
