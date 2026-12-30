mm6r for macOS
==============

mm6r is a new engine that plays the original game from your own copy. It holds
nothing of the original: you need the installed game (its folder "data").
From GOG's Windows installer, with Homebrew:

  brew install innoextract
  innoextract setup_mm6_*.exe        the game is the folder "app"


Starting
--------

1. Move mm6r.app where you like, for example into Applications, and open it.
2. macOS stops it the first time, since it is not notarized: allow it in
   System Settings > Privacy & Security > Open Anyway.
3. Choose the folder of the game, the one with "data". mm6r remembers it.


The mouse
---------

The mouse does not turn the view at first: it moves a pointer, and you click
with it. That is so on every new installation.

  CAPS LOCK switches free look on and off. While its light is on the mouse
  turns the party and tilts the view, and a cross marks the middle.

  Left button     act on what is under the pointer or the cross: open, talk,
                  pick up, attack
  Right button    hold it: tells what a thing is
  Wheel           scrolls

In houses, chests, books and menus the pointer comes back by itself. The mouse
only looks round; walking is done with the keys.


The keys
--------

These are the keys of a new installation ("Modern").

  W S, Up Down    forward, back        Space        act on what is ahead;
  A D             step left, right                  in a chest: take all
  Q E, Left Right turn                 G            in a chest: take the gold
  Left Shift      jump                 F            attack
  Left Ctrl       walk or run          C            cast the quick spell
  1 to 4          choose a character   B            spellbook
  Tab             next character       Enter        turn-based mode on, off
  5 6             talk to a hireling   X            pass the turn
  I P K V         inventory, statistics, skills, awards
  J N M T         quests, notes, map, calendar
  R               rest                 Z            quick reference
  Y               yell                 + -          small map nearer, farther
  F5 F9           quick save, load     F11          full screen
  F6              note the place       F12          frame rate
  Escape          the menu; closes windows

On a MacBook:

  Look up         fn+Down   (Page Down)
  Look down       fn+Delete (forward Delete)
  Look ahead      fn+Right  (End)
  Fly up          fn+Up     (Page Up)
  Fly down        left Option
  Land            fn+Left   (Home)
  Cast at a click hold right Option (it stands for the right Ctrl)

- F keys: hold fn as well, unless System Settings > Keyboard has "Use F1, F2,
  etc. keys as standard function keys" on.
- F11 may show the desktop instead: macOS uses it for that. Use Full screen in
  the game's settings, or switch "Show Desktop" off in System Settings >
  Keyboard > Keyboard Shortcuts > Mission Control.
- Ctrl with an arrow key belongs to macOS (Mission Control, Spaces): do not
  hold Ctrl while you walk with the arrows.
- Caps Lock does nothing? If it switches the input source on your Mac, turn
  that off in System Settings > Keyboard > Input Sources, or give free look
  another key. With another key it is off at each start and each press
  switches it.


Changing them
-------------

Escape opens the menu; its settings have the page Controls: every key, the
speed of the mouse, and the sets "Modern" (above) and "Classic" (the
original's keys: the arrows walk and turn, A attacks, S casts, X jumps).
"Classic" has Insert for flying down, which a MacBook lacks: choose another.


Files
-----

  Settings        ~/Library/Application Support/mm6r/mm6r.ini
                  (edit it while the game is closed; delete it for the
                  settings of a new installation)
  Game folder     game-folder.txt beside it; delete it to choose again
  Log, crashes    mm6r.log and mm6r-crash-*.txt beside it: attach them to
                  an issue at https://github.com/vvv104/mm6r/issues
  Saves           the folder Saves of the game, in the original's format.
                  Back them up: this is a beta, and a new game writes over
                  AutoSave.MM6.

To remove mm6r delete mm6r.app and ~/Library/Application Support/mm6r.
