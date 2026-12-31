# Medion MDPNA 200S (MD95900) unlock

Turns the Medion MDPNA 200S sat-nav into a small Windows CE .NET 4.2 computer, permanently.
The change is in the ROM, so it survives a hard reset and a flat battery.

**What you get**

- The normal Windows CE desktop with a taskbar instead of the Medion menu
- A setup at the first start: screen alignment, date and time (from GPS if it has a signal), region, buttons
- **Control Panel > Buttons**: gives the side buttons and the wheel new jobs, such as volume, right-click, Start menu or a program
- A volume slider on the screen, and Alt, Ctrl and Shift that lock with one press
- Battery on the taskbar, with switches on the Battery page of Control Panel
- Command Prompt, Notepad, Solitaire, FreeCell and Minesweeper
- Regional settings for Serbian, Croatian and other Slavic languages, and their code pages
- About 3 MB free in the ROM: the Chinese font, Medion's MP3 player, Medion's menu and the second keyboard are taken out

![Buttons, volume slider and a wallpaper](docs/buttons.png)

More pictures: [setup](docs/setup.png), [Command Prompt](docs/cmd.png), [games](docs/games.png).

## Warning

Flashing can permanently break your device. You do this at your own risk.

- Only for the **MDPNA 200S (MD95900)**. The original image is also meant for the PNA 250T, but this has not been tested on one. **Do not use it on other models.**
- Keep your original `winceimg.bin`. It is your way back.
- **Never choose `7=Format FLASH for BINFS`** in the blue menu, or anything with `UBOOT`.
- Medion's automatic navigation install from the SD card no longer works afterwards.

**Tested:** an image with these programs runs on a real MDPNA 200S. The silent buttons (see below) and an image made by
`make_image.py` itself have been checked in an emulator only.

## 1. Make the image

The ROM is not in this repository, because it contains Windows CE and Medion software that is not ours to share. You need your own copy of the original PNA 200S / 250T `winceimg.bin` (16,291,672 bytes). Its SHA-256 is:

```
4dcd19dfb362501914e6370d708be13f563fa3ddea6399d4f710df140156d752
```

With [Python 3](https://www.python.org/downloads/) installed, run this in the project folder:

```
python make_image.py original_winceimg.bin
```

It checks that the file is the right one, then writes `winceimg_new.bin`. Your original is not changed.

Files of your own can go in too, see [extras](extras/README.md). `--no-serbian-cyrillic` takes the four letters that only Serbian Cyrillic uses out of the fonts.

## 2. Flash it

1. Copy everything that you need from `My Flash Disk` to your PC.
2. Use an old, plain SD card, ideally 1 GB or less and not SDHC. Format it as **FAT** (FAT16), not FAT32.
3. Copy `winceimg_new.bin` to the card and rename it to `winceimg.bin`.
4. Plug in the charger and leave it in.
5. Slide the switch on the back to OFF. Hold the D-pad down and slide the switch to ON. Keep holding until the blue menu appears. If it boots normally, try holding another direction.
6. Insert the card, select `2=WINCE by SD/MMC` and press the D-pad once.
7. Wait for `ROM Upgrade OK`. Do not touch anything before that.
8. Remove the card and slide the back switch OFF and ON.

If you see `mmc_init_setup:: mmcReset`, the menu cannot read the card. Reinsert it or use another card. Nothing has been flashed at that point.

**To go back:** flash your original `winceimg.bin` the same way.

## Buttons without the new image

Already unlocked, and only want the newest Buttons page? Nothing has to be flashed:

1. Copy the folder `sdcard/Buttons` to the SD card.
2. Open `ButtonsPage.exe` on the device, choose the actions and tap OK.

After a restart, open it again.

## Good to know

| Place | After a hard reset |
|---|---|
| ROM (Windows and these programs) | Kept |
| My Flash Disk (about 8 MB) | Kept |
| SD card | Kept |
| Everything else, including installed programs and the desktop | Wiped |

Do not delete `config.sys` (alignment), `buttons.dat` (buttons) or `battery.dat` from My Flash Disk.

## How it works

- The ROM starts `explorer.exe` and then `ST.exe`, Medion's launcher. `ST.exe` is replaced (`src/system`). The new one saves the screen alignment, shows the battery, starts the button program and runs the setup once.
- Medion's keyboard driver never reports the release of five of the side buttons. `Buttons.exe` reads the S3C2410 GPIO pins itself and sends proper press and release events.
- The driver also hands every button to Windows as a key, and Windows clicks at each key. While `Buttons.exe` runs it marks those keys as silent in the driver's copy in memory. The option "Play a sound when a button is pressed" adds a sound.
- `make_image.py` puts the new files where the Chinese font was. It changes the file table, `wince.nls`, two lines of the Battery page, and the entry of the second keyboard in the registry. It does not change any of Microsoft's code.
- Windows CE refuses to open a program that is marked hidden **and** system. Programs must have mark 1.

## Folders

| Folder | What |
|---|---|
| `bin/` | the built programs that `make_image.py` puts into the image |
| `sdcard/` | the Buttons page for the SD card |
| `src/system` | `ST.exe`: start-up, battery, first setup |
| `src/buttons` | the Buttons page and the program behind it |
| `src/cmd`, `src/notepad`, `src/games` | Command Prompt, Notepad, the three games |
| `src/common` | the build script and the Windows CE declarations |
| `tools/` | parts of `make_image.py` |
| `tests/` | checks in an emulator |

## Build

The built programs are already here. To build them again you need Python 3, `clang`, `lld` and the LLVM tools. No Microsoft SDK is needed.

```
python3 build.py            # everything except the games
python3 build.py --games    # the games too (needs Pillow)
```

Check an image before you flash it (needs `pip install unicorn pefile capstone`):

```
python3 tests/shellrun.py winceimg_new.bin     # runs the device's own code that opens programs
python3 tests/loadcheck.py winceimg_new.bin    # processor, version and imports of every program
python3 tests/buttons.py                       # plays with the buttons
```

## Credits and disclaimer

Icons, card pictures, sounds and fonts from others are listed in [NOTICES.md](NOTICES.md).
Not affiliated with Medion, MiTAC or Microsoft. All trademarks belong to their owners. No warranty of any kind.
