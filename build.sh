zig cc -target x86_64-windows-gnu -municode -Wl,--subsystem,windows -Os -s app.c -lcomdlg32 -lbcrypt -ladvapi32 -lgdi32 -luser32 -o Civ6FontFix.exe
