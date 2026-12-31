# Solitaire, FreeCell and Minesweeper for Windows CE

Three small games for Windows CE .NET 4.2 on ARM with a 320x240 touch screen, made for the Medion MDPNA 200S. They look and play like the ones in Windows, but the programs are new and hold no Microsoft files.

![Screens](../../docs/games.png)

## Install

1. Copy `sol.exe`, `freecell.exe` and `winmine.exe` to the SD card. Nothing else is needed, and nothing has to be flashed.
2. Open one from the SD card.

Scores and choices are kept in `\My Flash Disk`, so they survive a hard reset.

## Controls

| | Stylus | D-pad |
|---|---|---|
| Solitaire | Drag cards. Tap twice: up to the aces | Move, OK: pick up and put down, Space or Tab: up to the aces |
| FreeCell | Tap a card, then its new place. Tap twice: free cell. Hold a covered card: see it | Move, OK: tap, Space or Tab: free cell |
| Minesweeper | Tap: open. Hold half a second: flag. Or switch on the flag button and tap. Tap a number: open around it | Move, OK: open, Space or Tab: flag, up past the top row: flag button |

Esc opens the menu.

Different from Windows: undo goes back many steps, small squares in Intermediate and Expert so the whole field fits (Game > Large squares gives the full size with scroll bars), and the FreeCell king and the card pictures are other drawings.

## Build

`python3 build.py OUT` needs clang, lld, llvm and Pillow, but no Microsoft SDK. `python3 test/test.py EXES SYMBOLS SHOTS` plays the games in an emulator (needs unicorn; make the symbols with `python3 build.py OUT "" SYMBOLS`).

`python3 build.py OUT FOLDER` takes the cards, icons and sounds from your own Windows XP `cards.dll`, `sol.exe`, `freecell.exe` and `winmine.exe`. Keep such a build for yourself. Do not publish it.

**Status:** tested in the emulator only, not yet on a real device.

## Credits

- Jack, queen and king pictures and four card backs: ReactOS `cards.dll`, see `assets/cards/COPYING.txt`
- Sounds: recordings from freesound.org, CC0, see `assets/sounds/Sounds_License.txt`
- Letters: Wine's Tahoma fonts, LGPL 2.1, see `assets/fonts/COPYING.LIB`
- Everything else was drawn and written for this project
