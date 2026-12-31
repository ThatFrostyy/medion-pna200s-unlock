# Your own extras

Files in this folder go into `\Windows` when you run `make_image.py`. Git ignores them, so they stay on your PC.

Two files are used if they are here:

- `regedit.exe`: a registry editor for Windows CE on ARM. Command Prompt adds it to the Start menu. It is not included because it is not ours.
- `bootlogo.png` (320x240): the picture that is shown while the device starts.

There is room for two more files in the file table of the image. Do not publish an image, or files that you took from the device.
