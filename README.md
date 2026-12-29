# Medion MDPNA 200S (MD95900) unlock

Turns the Medion MDPNA 200S sat-nav into a small Windows CE .NET 4.2 computer, permanently.
The change is in the ROM, so it survives a hard reset and a flat battery.

**What you get**

- Boots to the normal Windows CE desktop with a taskbar instead of the Medion menu
- Plain teal wallpaper instead of the Medion picture
- Touch calibration saved to flash, so you only calibrate once
- Explorer is restarted if it ever disappears
- `Buttons.exe`, an app that gives the side buttons new jobs (Enter, Esc, Start, Alt and so on)

![Buttons app](docs/buttons.png)

## Warning

Flashing can permanently break your device. You do this at your own risk.

- Only for the **MDPNA 200S (MD95900)**. The original image is also meant for the PNA 250T, but this patch has not been tested on one. **Do not use it on other models.**
- Keep your original `winceimg.bin`. It is your way back.
- **Never choose `7=Format FLASH for BINFS`** in the blue menu, or anything with `UBOOT`.
- Medion's automatic navigation install from the SD card no longer works afterwards.

**Status:** the ROM patch has been flashed and booted on one MDPNA 200S. `Buttons.exe` has been tested in a simulator, with only an earlier version tried on the device.

## 1. Make the unlocked image

The ROM itself is not in this repository, because it contains Windows CE and Medion software that is not ours to share. You need your own copy of the original PNA 200S / 250T `winceimg.bin` (16,291,672 bytes). Its SHA-256 is:

```
4dcd19dfb362501914e6370d708be13f563fa3ddea6399d4f710df140156d752
```

With [Python 3](https://www.python.org/downloads/) installed, run this in the project folder:

```
python patch_rom.py original_winceimg.bin
```

It checks that the file is the right one, then writes `winceimg_unlocked.bin`. Your original is not changed.

## 2. Flash it

1. Use an old, plain SD card, ideally 1 GB or less and not SDHC. Format it as **FAT** (FAT16), not FAT32.
2. Copy `winceimg_unlocked.bin` to the card and rename it to `winceimg.bin`.
3. Plug in the charger and leave it in.
4. Slide the switch on the back to OFF. Hold the D-pad down and slide the switch to ON. Keep holding until the blue menu appears. If it boots normally, try holding another direction.
5. Insert the card, select `2=WINCE by SD/MMC` and press the D-pad once.
6. Wait for `ROM Upgrade OK`. Do not touch anything before that.
7. Remove the card and slide the back switch OFF and ON.
8. Calibrate in Control Panel > Stylus, then wait 15 seconds so it is saved.

If you see `mmc_init_setup:: mmcReset`, the menu cannot read the card. Reinsert it or use another card. Nothing has been flashed at that point.

**To go back:** flash your original `winceimg.bin` the same way.

## 3. Buttons app

1. Copy `bin/Buttons.exe` to the SD card, or to `My Flash Disk`, and open it on the device.
2. Press a side button. It turns blue on the screen.
3. Tap the job you want for it.
4. Repeat for the others, then tap **SAVE + USE**. The app keeps working in the background.

Open it again to change something. **Turn off** gives the buttons their original jobs back. Any reset does too, so open the app again afterwards; the layout is remembered.

The D-pad is left alone. Its middle press already sends Enter. Holding a button set to **Alt** while tapping works as a right click.

`Buttons.exe /auto` starts it in the background without showing the window.

## Good to know

| Place | After a hard reset |
|---|---|
| ROM (Windows and this patch) | Kept |
| My Flash Disk (about 8 MB) | Kept |
| SD card | Kept |
| Everything else, including installed programs and the desktop | Wiped |

Do not delete `config.sys` (calibration) or `buttons.dat` (button layout) from My Flash Disk.

## How it works

- The ROM starts `explorer.exe` and then `ST.exe`, Medion's launcher. The patch replaces `ST.exe` with a small program (`src/launcher`) and swaps the picture in `windowsce.bmp`. Nothing else in the image is changed.
- The original `ST.exe` also saved the touch calibration to `\My Flash Disk\config.sys`, which `touch.dll` reads at boot. The new launcher does the same.
- Medion's keyboard driver never reports the release of five of the side buttons. `Buttons.exe` therefore reads the S3C2410 GPIO pins itself and sends proper press and release events.

## Building from source

The built programs are already in `bin/`. To rebuild them you need `clang`, `lld` and the LLVM tools. No Microsoft SDK is needed.

```
python3 build.py
```

If you rebuild `launcher.exe`, `patch_rom.py` will note that the result differs from the released build. That is expected.

## Disclaimer

Not affiliated with Medion, MiTAC or Microsoft. All trademarks belong to their owners. No warranty of any kind.
