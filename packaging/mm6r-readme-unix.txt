mm6r for Linux
==============

mm6r is a new engine that plays the original game from your own copy. It holds
nothing of the original: you need the installed game (its folder "data").
From GOG's installer: innoextract setup_mm6_*.exe, the game is the folder "app".

Start:      bin/mm6r                 asks for the game's folder the first time
            bin/mm6r /path/to/game   plays the game in that folder
Install:    copy bin/ and share/ into ~/.local (or another prefix). For the menu
            entry its bin/ must be in PATH: log out and in again the first time.

Saves are the original's, in the folder Saves of the game: back them up.
Settings are in ~/.local/share/mm6r/mm6r.ini. To choose another game folder
delete game-folder.txt there. The log and the crash reports (mm6r.log,
mm6r-crash-*.txt) are there too: attach them to an issue at
https://github.com/vvv104/mm6r/issues
Needs glibc 2.39 or newer (Ubuntu 24.04) and a Vulkan or OpenGL driver. Under
Wayland libdecor (Ubuntu: libdecor-0-0) gives the window its frame. The folder
dialog needs a desktop portal or zenity; without one give the folder as the
argument.
