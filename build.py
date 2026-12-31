#!/usr/bin/env python3
"""Builds every program into bin/ and sdcard/.

usage: python3 build.py            needs clang, lld and llvm. No Microsoft SDK
       python3 build.py --games    also the three games (needs Pillow too)
"""
import datetime, os, shutil, subprocess, sys

ROOT = os.path.dirname(os.path.abspath(__file__))
os.chdir(ROOT)
ICON = "src/icons/%s.ico"


def tool(*a):
    subprocess.check_call([sys.executable, *a])


def main():
    now = datetime.datetime.now()   # the clock of the device starts here after a hard reset
    with open("src/system/built.h", "w") as f:
        f.write("#define BUILT {%d,%d,0,%d,%d,%d,0,0}   /* written by build.py, local time */\n" % (now.year, now.month, now.day, now.hour, now.minute))
    os.makedirs("bin", exist_ok=True)
    os.makedirs("sdcard/Buttons", exist_ok=True)
    b, buttons = "src/common/build.py", "100=" + ICON % "buttons"
    page = "200=src/buttons/page.dlg"
    tool(b, "src/system/st.c", "bin/ST.exe")
    tool(b, "src/buttons/buttons.c", "bin/Buttons.exe", buttons)
    tool(b, "--dll", "src/buttons/buttons_cpl.c", "bin/buttons.cpl", buttons, page)
    tool(b, "src/buttons/buttons_page.c", "sdcard/Buttons/ButtonsPage.exe", buttons, page)
    shutil.copyfile("bin/Buttons.exe", "sdcard/Buttons/ButtonsHelper.exe")
    tool(b, "src/notepad/notepad.c", "bin/notepad.exe", "100=" + ICON % "notepad", "101=" + ICON % "text", "102=" + ICON % "text")
    tool("src/cmd/build.py", "bin/cmd.exe", "1=" + ICON % "cmd", "2=" + ICON % "cmd", "3=" + ICON % "picture")
    if "--games" in sys.argv:
        tool("src/games/build.py", "bin")


main()
