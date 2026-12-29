# OS2Play game standardization rules

**Status: proposal (draft, 2026-12-28). Nothing here has been applied to the games beyond what
"Today" says.** These rules are meant for the SDL3 games for ArcaOS and OS/2 that OS2Play offers.

"Must" is a requirement, "should" is a strong preference.

## 1. Window and full screen

- A game **must** switch between window and full screen with **Alt+Enter**.
- A game **should** start in a window and remember the player's last choice.
- The picture **must** keep its aspect ratio (black bars, never stretched) and **should** use sharp
  (nearest) scaling for pixel art.
- Switching **must** keep the window and switch it (`SDL_SetWindowFullscreen`), not destroy and
  recreate it. Recreating it loses parts of the screen that are drawn only once (Dave Gnukem did).
- Alt+Tab away and back **must** leave the game usable.
- The window title **must** be the game's name.

Today: Alt+Enter works in the games; where they start and what they remember differ.

## 2. Keys

| Key | Action | Level |
|---|---|---|
| Alt+Enter | full screen / window | must |
| Ctrl+X | quit, saving as usual | must |
| Esc | back, or the game's menu (not an immediate quit) | should |
| P | pause | should |
| F1 | screen with the controls | should |

- Every action in a game **should** be reachable from the keyboard. Several games today have menus
  that work only with the mouse.
- Ctrl+X **must not** collide with game keys (Ctrl to fire plus X to change weapon, for example).
- Key names and positions **should** work on non-US keyboards: bind movement by scancode.

Today: Alt+Enter and Ctrl+X are in all games.

## 3. Joystick and gamepad

- Use the SDL3 **gamepad** API, with the raw joystick API only as a fallback.
- One default layout: left stick and D-pad move; South = main action; East = back or second action;
  Start = pause and menu; Back = controls screen.
- Plugging in or out while the game runs **must** work.
- A missing or silent pad **must not** move anything (OS/2 can report a pad that is not there):
  ignore an axis until it has been seen near the centre, and use a dead zone of about 25 %.
- Menus **should** be usable with the pad alone.

## 4. Sound

- Separate volumes for music and effects, and one mute, remembered between runs.
- A game **should** mute and pause when it loses focus.
- No sound device, or a failed sound start, **must not** stop the game.

## 5. File formats

### Graphics

- **PNG** for sprites, tiles, fonts-as-images and interface art, 8-bit indexed or 32-bit RGBA.
- **JPEG** only for large photographic backgrounds.
- **BMP** is accepted where the original game ships it; new material uses PNG.
- Text **should** use a **TTF or OTF** font shipped with the game, with its licence.
- Icons: the game **must** carry a square PNG icon of at least 128x128.

### Sound effects

- **WAV, uncompressed PCM**, 8 or 16 bit, mono or stereo, 22050 or 44100 Hz.
- Headers **must** be clean (correct chunk sizes, padding to even length, no broken extra chunks).
  SDL3 rejects some files that SDL 1.2 and 2 played: AirStrike and Circus Linux! needed theirs
  rewritten.

### Music

- **OGG Vorbis**, 44100 Hz stereo, for recorded music.
- **MOD, XM, S3M or IT** stay as they are where a game already uses them.
- MIDI **should** be avoided: what it sounds like depends on the machine.
- MP3 **should not** be added to new material.

### File names

- Use one spelling and one case, and match it in the code.
- No trailing dots, no `[ ] * ? % " { }`, and nothing that needs a code page to read. Some of these
  cannot be packaged, others break on other file systems.
- Keep paths well under 250 characters.

## 6. Saving: scores, settings, saved games

- They **should** be written to a folder of the user's own, not into the program folder, so that
  updating or removing the game never touches them.
- A new or updated game **should** use the Linux-style (XDG) folders:

  | What | Folder |
  |---|---|
  | Settings | `%HOME%\.config\<game>` |
  | High scores and saved games | `%HOME%\.local\share\<game>` |
  | Files that can be thrown away | `%HOME%\.cache\<game>` |

  If `XDG_CONFIG_HOME`, `XDG_DATA_HOME` or `XDG_CACHE_HOME` is set, it replaces the folder
  named above. Qt games get this from `QStandardPaths` and `QSettings`. SDL games must build the
  path themselves: `SDL_GetPrefPath` of the current OS/2 port puts its folder directly in `HOME`.
- A game **should** read an old file (from the program folder, a dot folder or a folder directly
  in `HOME`) once and move it over, so that nobody loses scores or settings.
- A missing or damaged settings file **must** give the defaults, not a crash.
- The game **must not** depend on an entry in the password file or on `HOME` being set
  (IceBreaker crashed on that).

Today: most games save into their own folder; the packages keep changed files on update
(`config(noreplace)`).

## 7. Code

- One shared **game kit** used by all games (window, keys, gamepad, audio, save paths, the SDL 1.2
  layer) instead of copies of the same headers in every repository, which drift apart.
- SDL3 calls return `true` on success: check old `< 0` and `!= 0` tests after a port.
- The unchanged upstream source is the first commit; the port follows, so the difference is visible.

## 8. Repository and release

- Name: `GAME-SDL-<CATEGORY>-<Name>`.
- `README.md` with: what the game is, where it came from, licence, controls, how to build.
- `Makefile.os2`, `compile.cmd`, and a `.def` with a BLDLEVEL version string.
- Release zip with one top folder `<name>-<version>/`, the program, data, licences and SDL3 DLLs.
- Every file that a player or the game changes **must** survive a package update.
- The licence of code **and** data **must** be written down; "freeware, no licence stated" is said
  as such.

## 9. Before publishing

Checked on ArcaOS: the game starts from its package; a level or match is actually played; sound is
heard; Alt+Enter both ways; Alt+Tab; Ctrl+X; a score or setting is still there after a restart.

A command line switch that starts a game, runs it briefly and exits with a result code would let
most of this be checked automatically.

## Open questions

- Should games start in a window or full screen by default?
- Is moving saved files to the user's folder worth changing every game?
- Where does the shared game kit live: its own repository, or inside LIB-SDL3?
