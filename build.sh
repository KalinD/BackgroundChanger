# gcc main.c gnome.c -g -Wall -Wextra -o wallpaper $(pkg-config --cflags --libs gio-2.0)
x86_64-w64-mingw32-gcc-win32 main.c windows.c -g -Wall -Wextra -o wallpaper.exe