# OS2Play

A game library for ArcaOS: browse, install, play and remove freeware and open source games. It is a Qt 6
program on top of `yum` and `rpm`. **Early prototype** ("OS2Play" is a working name).

## Install on ArcaOS

Tried on ArcaOS 5.1.1 in a virtual machine only.

    yum install https://github.com/OS2World/OS2Play/releases/download/packages/os2play-repo-1-1.oc00.noarch.rpm
    yum install os2play

From version 0.5 the package puts an **OS2Play** icon on the Desktop (and removes it on
uninstall). You can also start `os2play.exe` from a command prompt (it is in `\usr\bin`). Installing and removing games needs a normal
desktop session.

## Update

**From OS2Play 0.4 on:** open the **About** tab. It says when a newer version exists; press
**Update and restart**.

**From OS2Play 0.2 or 0.3:** press **New games?** on the Games tab, wait until it finishes, then
close OS2Play and start it again. From a command prompt the same is:

    yum --setopt=metadata_expire=0 update os2play os2play-catalogue

**The games** are updated separately: **Check for update** on a game, or all of them at once, with
OS2Play closed:

    yum update os2game-*

High scores, settings and saved games are kept (see below). If `yum` reports a conflict over SDL3,
the likely cause is an older `SDL3-devel`: the OS2Play repository only has the runtime library, so
update or remove `SDL3-devel` first.

## The window

Four tabs: **Games** (a square with an icon for each game, a tick when it is installed),
**News** (recent changes, delivered with the game catalogue) and **About**. Every game switches
between full screen and window with Alt+Enter. From version 0.6 the panel of the selected game also
lists its **controls** (the default keys), where they are known.

**Settings** chooses the language: English, German, Spanish, French, Italian, Dutch, Portuguese,
Russian, Greek, Japanese, Chinese (simplified) or Korean. The translations are in `src/lang`.
Game descriptions, controls and news are still in English.

## Games

2H4U, 2Pong, 54321, Abe's Amazing Adventure, AirStrike, Alizarin Tetris, Amoebax, Amphetamine, Anagramarama, Anarch, Atomiks, Barrage, Berusky, Biniax-2, Bloqus, Blubbels, Blob Wars: Metal Blob Solid, BomberClone, Caph, CircusLinux, ColorCode, Connectagram, CuteGomoku, C-Dogs SDL, Fish Fillets NG, ZeroPoint, xBill, Cuyo, CuteMaze, Dave Gnukem, DD2, DonCeferino, The Legend of Edgar, Einstein, Fair Sea Battle, Formido, Game of Life, GemDropX, Gilbert and the Doors, glPeces, Gottet, Gravitation, Hex-a-Hop, Hexalate, HexGlass, iQPuzzle, JAG, Windys, Minesweeper, WimSudoku, Wizznic, SuperTux, Powermanga, Defendguin, PokerTH, Mad Bomber, Vectoroids, IceBreaker, JumpnBump, KoboDeluxe, Kuklomenos, LBreakoutHD, LibreMines, Lopan, LTris, Luola, Meritous, Minefield, MirrorMagic, Multilotek, N-puzzle, Nem-Nem, OpenPref, Passage, QBall, Peg-E, Patience, Peg Solitaire, QCheckers, QeoDart, Qt Digits, Qt Pairs, QNetWalk, QSoloCards, qtmind, qTwister, Ri-li, RockDodger, RocksnDiamonds, Same Game, SDLInvaders, SDLRoids, sdlZombies, SerpTrain, Simsu, Snakeme, Sopwith, Still Yet Another Sokoban, Still Yet Another Sokoban 2, Suqoku, Tanglet, Tennix, Cute Chess, Simon Tatham's Puzzles, QBriscola, Pentobi, CINES Chess, Hearts, Stack And Conquer, Connect, Sudoku Qt, q5Go, Games Hub, Quackle, Tetzle, Tile World 2, Tic Tac Toe From Hell, TinyTrisPC, Toppler, Tubularix, xrick, YAPE, Zatacka X.

They are the SDL3 ports of [OS2World](https://github.com/OS2World?q=GAME-SDL) and, starting with Same Game, Qt 6
ports of its [Qt games](https://github.com/OS2World?q=GAME-QT). Each keeps its own
licence; its source is in the repository the launcher shows for it. Each has been started once
from its package on ArcaOS in a virtual machine, not played through.

## How it works

| Where | What |
|---|---|
| `main` branch | the program, package specs and the generator of the catalogue |
| `gh-pages` branch | the `yum` index, served at https://os2world.github.io/OS2Play/repo/ |
| release `packages` | the RPM files |

The catalogue is itself a package, `os2play-catalogue`, so `yum` delivers new games.
It also requires the oldest library versions the games should run with, so the same update
brings in a fixed SDL3.

## Updates keep your files

The game packages mark every file except programs and DLLs as `config(noreplace)`. A file that
was changed on your computer (high scores, settings, saved games) is kept by an update, and the
new version of it, when there is one, is written next to it as `.rpmnew`. Removing a game saves
changed files as `.rpmsave`.

## Build

- `python tools/make_packages.py` writes `catalogue/catalogue.json` and `packages/*.spec`.
- On ArcaOS: `build.cmd` (the launcher; needs `gcc-c++`, `make`, `qt6-qtbase-devel`) and
  `sh packages/build_games.sh` (the game packages).
- Index: `createrepo_c --general-compress-type=gz --baseurl <release download URL> <folder>`.
  Gzip matters: the `yum` of ArcaOS cannot read the default compression.
  Run it without `TZ` set: a wrong index timestamp makes `yum` reject the new index as older.

Paths in the scripts assume the folder is `D:\Projects\Qt\OS2Play`.

## Game standards

A proposal for what the games should have in common: [GAME-STANDARDS.md](GAME-STANDARDS.md).

## Licence

BSD 3-Clause for OS2Play itself, see [`LICENSE`](LICENSE).

Game icons live in `catalogue/icons` (made by `python tools/make_icons.py`), the news in
`catalogue/news.json`.
