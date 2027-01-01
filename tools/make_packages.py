"""Catalogue and RPM specs for the SDL3 and Qt 6 games whose release zips are in Projects\\Games.

usage: python tools/make_packages.py        (from the project folder, on the development PC)

Writes catalogue/catalogue.json and packages/<id>.spec plus packages/build_games.sh.
catalogue/github-repos.json holds [name, description, licence] of the GAME-* repositories.
"""
import glob
import json
import os
import re
import struct
import sys
import time
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAMES = os.path.normpath(os.path.join(ROOT, "..", "..", "Games"))
VM_ROOT = "D:/Projects"  # the Projects folder as the ArcaOS build machine sees it
SDL_PACKAGES = {"sdl3.dll": "sdl3.dll", "sdl3img.dll": "sdl3img.dll", "sdl3mix.dll": "sdl3mix.dll",
                "sdl3ttf.dll": "sdl3ttf.dll", "sdl3net.dll": "sdl3net.dll"}
# ids and titles that do not follow from the repository name
NAMES = {"GamesHub": ("gameshub", "Games Hub"),
         "SudokuQt": ("sudokuqt", "Sudoku Qt"),
         "StackAndConquer": ("stackandconquer", "Stack And Conquer"),
         "CINES": ("cines", "CINES Chess"),
         "SimonTathamPuzzles": ("puzzles", "Simon Tatham's Puzzles"),
         "CuteChess": ("cutechess", "Cute Chess"),
         "TicTacToeFromHell": ("tttfh", "Tic Tac Toe From Hell"),
         
    "Same_Game": ("samegame", "Same Game"),
    "Fish_Fillets": ("fishfillets", "Fish Fillets NG"),
    "XBill": ("xbill", "xBill"),
    "C-Dogs": ("cdogs", "C-Dogs SDL"),
    "Tile-World-2": ("tileworld2", "Tile World 2"),
    "Blobwars_Metal_Blob_Solid": ("blobwars", "Blob Wars: Metal Blob Solid"),
    "Abe-s_Amazing_Adventure": ("abe", "Abe's Amazing Adventure"),
    "Gilbert_and_the_Doors": ("gilbert", "Gilbert and the Doors"),
    "Still_Yet_Another_Sokoban": ("syasokoban", "Still Yet Another Sokoban"),
    "Still_Yet_Another_Sokoban_2": ("syasokoban2", "Still Yet Another Sokoban 2"),
}

# categories that do not follow from the repository name
CATEGORIES = {"yape": "Emulators"}

# Licences GitHub does not recognise, taken from the files of each project.
LICENSES = {
    "airstrike": "GPL-2.0", "amphetamine": "GPL-2.0", "anagramarama": "GPL-2.0-or-later",
    "berusky": "GPL-2.0", "biniax2": "Zlib", "blobwars": "GPL-2.0", "cuyo": "GPL-2.0-or-later",
    "dd2": "GPL-2.0-or-later", "donceferino": "GPL-2.0", "snakeme": "GPL-2.0",
    "syasokoban2": "GPL-2.0 or BSD",
    "fishfillets": "GPL-2.0-or-later", "zeropoint": "GPL-2.0",
    "cdogs": "GPL-2.0 (data under Creative Commons licences)",
    "xbill": "Freeware, no licence stated",
    "tileworld2": "GPL-2.0-or-later",
    "edgar": "GPL-2.0-or-later code; music and sounds under their own licences",
    # freeware: free of charge, without a full open source licence
    "atomiks": "GPL program; Atomix artwork used with permission",
    "xrick": "Freeware; game data from Rick Dangerous",
    "54321": "Freeware, no licence stated",
    "lopan": "Freeware, no licence stated",
}

# libraries of Qt games and the packages that bring them
QT_PACKAGES = {"qt6core.dll": "qt6-qtbase", "qt6gui.dll": "qt6-qtbase-gui", "qt6widge.dll": "qt6-qtbase-gui",
               "libcx0.dll": "libcx",
               "qt6svg.dll": "qt6-qtsvg", "qt6print.dll": "qt6-qtbase-gui", "qt6netwo.dll": "qt6-qtbase",
               "qt6xml.dll": "qt6-qtbase", "qt6concu.dll": "qt6-qtbase",
               "qt6sql.dll": "qt6-qtbase", "qt6svgwi.dll": "qt6-qtsvg", "qt6qml.dll": "qt6-qtdeclarative",
               "qt6multm.dll": "qt6-qtmultimedia"}
SYSTEM_DLLS = {"doscalls.dll", "tcpip32.dll"}     # always there on OS/2
# Oldest libraries the games should run with.  The catalogue package requires them, so the
# launcher's "New games?" button (which updates it) also delivers a fixed library.
MINIMUM = ["SDL3 >= 3.4.22-3", "os2play >= 0.4"]


def imports(data):
    """Names of the DLLs an LX program or library imports."""
    base = struct.unpack_from("<I", data, 0x3c)[0] if data[:2] == b"MZ" else 0
    if data[base:base + 2] != b"LX":
        return []
    table, count = struct.unpack_from("<II", data, base + 0x70)
    pos, names = base + table, []
    for _ in range(count):
        size = data[pos]
        names.append(data[pos + 1:pos + 1 + size].decode("latin-1").lower() + ".dll")
        pos += 1 + size
    return names


repos = {n: (d, lic) for n, d, lic in
         json.load(open(os.path.join(ROOT, "catalogue", "github-repos.json"), encoding="utf-8"))}


def zips_of(folder):
    z = sorted(glob.glob(os.path.join(folder, "dist", "*.zip")))
    return [x for x in z if x.endswith("-fix1.zip")] or z


games, build = [], []
folders = sorted(glob.glob(os.path.join(GAMES, "GAME*SDL*")) + glob.glob(os.path.join(GAMES, "_sdl3work", "GAME*SDL*")) +
                 glob.glob(os.path.join(GAMES, "GAME-QT-*")))
# SDL games whose folders are not named GAME-SDL-...: folder -> (repository, name to file it under)
EXTRA = {"GAME-STRATEGY-ZeroPoint": ("GAME-STRATEGY-ZeroPoint", "GAME-SDL-STRATEGY-ZeroPoint"),
         "GAME-ACTION-XBill": ("GAME-ACTION-XBill", "GAME-SDL-ACTION-XBill"),
         "cdogs-sdl": ("GAME-SDL-ACTION-C-Dogs", "GAME-SDL-ACTION-C-Dogs")}
folders += [os.path.join(GAMES, f) for f in EXTRA]
os.makedirs(os.path.join(ROOT, "packages"), exist_ok=True)
for folder in folders:
    zips = zips_of(folder)
    repo, filed = EXTRA.get(os.path.basename(folder), (os.path.basename(folder),) * 2)
    if not zips:
        continue
    qt = "-QT-" in repo or repo.endswith("Tile-World-2")   # Qt 6 under its older name
    short = re.split("-(?:SDL|QT)-", filed, maxsplit=1)[1]
    category, _, name = short.partition("-")
    if not name:  # GAME-SDL-YAPE
        category, name = "OTHER", category
    gid, title = NAMES.get(name, (re.sub(r"[^a-z0-9]", "", name.lower()), name.replace("_", " ")))

    members = [n for z in zips for n in zipfile.ZipFile(z).namelist() if not n.endswith("/")]
    tops = {n.split("/", 1)[0] for n in members}
    assert len(tops) == 1, (repo, tops)
    top = tops.pop()
    at_top = [n.split("/", 1)[1] for n in members if n.count("/") == 1]
    exes = [n for n in at_top if n.lower().endswith(".exe")]
    wanted = [n for n in exes if n.lower().startswith(gid[:4])]
    run = sorted(wanted, key=len)[0] if wanted else (exes[0] if exes else
          next(n for n in at_top if n.lower().endswith(".cmd")))
    # some games keep their DLLs in a subfolder (54321)
    dlls = sorted({n.rsplit("/", 1)[-1].lower() for n in members} & SDL_PACKAGES.keys())

    # what the programs import and the zip does not bring along (SDL3 always from the RPMs)
    bundled, needed = set(), set()
    for z in zips:
        with zipfile.ZipFile(z) as zf:
            for n in zf.namelist():
                base = n.rsplit("/", 1)[-1].lower()
                if base.endswith((".exe", ".dll")) and base not in SDL_PACKAGES:
                    bundled.add(base)
                    needed.update(imports(zf.read(n)))
    extra = sorted(needed - bundled - SYSTEM_DLLS - set(dlls) - {"gcc1.dll", "libcn0.dll"})
    release = 3     # 3: data files are kept when an update finds them changed
    dlls = sorted({QT_PACKAGES.get(d, d) if qt else d for d in set(dlls) | set(extra)})
    # qTwister draws SVG pictures through the Qt image plugin, which no import shows
    if gid == "qtwister":
        dlls = sorted(set(dlls) | {"qt6-qtsvg"})
    if gid == "qeodart":
        release = 4     # 4: release 3 asked for qt6xml.dll, which nothing provides

    # "airstrike-1.0p6r2-os2-sdl3.zip", "2pong-1.0.1a-r2-sdl3-os2.zip"
    version = re.sub(r"-(os2|sdl3).*$", "", top)
    version = version[version.index("-") + 1:].replace("-", ".")
    description, licence = repos.get(repo, ("", None))
    licence = LICENSES.get(gid, licence)
    package = "os2game-" + gid
    games.append({"id": gid, "title": title, "category": CATEGORIES.get(gid, category.title()), "package": package,
                  "version": version, "description": description or "",
                  "license": licence if licence not in (None, "NOASSERTION") else "not declared",
                  "homepage": "https://github.com/OS2World/" + repo})

    folder_vm = VM_ROOT + "/Games/" + os.path.relpath(folder, GAMES).replace("\\", "/")
    unzip = "\n".join('unzip -q -o "%s/dist/%s" -d stage' % (folder_vm, os.path.basename(z)) for z in zips)
    manifest = json.dumps({"id": gid, "dir": "/@unixroot/usr/games/os2/" + gid, "run": run})
    requires = "".join("Requires:       %s\n" % d for d in dlls)
    # What the game or its player writes (scores, settings, saved games) must survive an
    # update.  Rather than guess the names, everything but programs and DLLs is marked
    # config(noreplace): an unchanged file is updated as usual, a changed one is kept and the
    # new one lands beside it as .rpmnew.
    root = "%{_prefix}/games/os2/" + gid
    files, folders_in = [], set()
    for member in sorted(set(members)):
        rel = member[len(top) + 1:]
        base = rel.rsplit("/", 1)[-1].lower()
        if re.match(r"sdl3.*\.dll$", base):
            continue
        assert not re.search(r'[\[\]*?%"{}\\]', rel), (gid, rel)
        parts = rel.split("/")[:-1]
        folders_in.update("/".join(parts[:i + 1]) for i in range(len(parts)))
        mark = "" if base.endswith((".exe", ".dll")) else "%config(noreplace) "
        files.append('%s"%s/%s"' % (mark, root, rel))
    files = "\n".join(['%%dir "%s"' % root] +
                      ['%%dir "%s/%s"' % (root, f) for f in sorted(folders_in)] + files)
    spec = """# GENERATED by tools/make_packages.py
%%global debug_package %%{nil}
%%global __os_install_post %%{nil}
%%global __check_files %%{nil}

Name:           %(package)s
Version:        %(version)s
Release:        %(release)s%%{?dist}
Summary:        %(title)s (%(kind)s game for OS/2)
License:        %(license)s
Group:          Amusements/Games
URL:            https://github.com/OS2World/%(repo)s
AutoReqProv:    no
Requires:       gcc1.dll
Requires:       libcn0.dll
%(requires)s
%%description
%(title)s for OS/2 and ArcaOS, from the OS2World release.

%%prep
%%build

%%install
rm -rf %%{buildroot} stage
mkdir -p stage %%{buildroot}%%{_prefix}/games/os2/%(gid)s %%{buildroot}%%{_datadir}/os2play/games
%(unzip)s
find stage -iname 'sdl3*.dll' -exec rm -f {} +
cp -R stage/%(top)s/. %%{buildroot}%%{_prefix}/games/os2/%(gid)s/
cat > %%{buildroot}%%{_datadir}/os2play/games/%(gid)s.json <<'EOF'
%(manifest)s
EOF

%%files
%(files)s
%%{_datadir}/os2play/games/%(gid)s.json
""" % dict(package=package, version=version, title=title, repo=repo, gid=gid, top=top, unzip=unzip,
           manifest=manifest, requires=requires, files=files, kind="Qt 6" if qt else "SDL3", release=release, license=games[-1]["license"])
    with open(os.path.join(ROOT, "packages", gid + ".spec"), "w", newline="\n") as f:
        f.write(spec)
    build.append(gid)

ids = [g["id"] for g in games]
assert len(ids) == len(set(ids)), "duplicate ids"
# Only what is in the yum repository goes into the catalogue: each of these has a licence
# declared in its repository and has been started from its package.
published = open(os.path.join(ROOT, "catalogue", "published.txt")).read().split()
offered = [g for g in games if g["id"] in published]
# catalogue/controls.json: {id: [[keys, what they do], ...]}, read from each game's own source or help.
controls = json.load(open(os.path.join(ROOT, "catalogue", "controls.json"), encoding="utf-8"))
for g in offered:
    if g["id"] in controls:
        g["controls"] = controls[g["id"]]
assert len(offered) == len(published) and all(g["license"] != "not declared" for g in offered)
# A damaged published.txt must not silently shrink the catalogue.
with open(os.path.join(ROOT, "catalogue", "catalogue.json"), encoding="utf-8") as f:
    lost = {g["id"] for g in json.load(f)["games"]} - {g["id"] for g in offered}
assert not lost or "--drop" in sys.argv, "games would leave the catalogue: %s" % sorted(lost)
with open(os.path.join(ROOT, "catalogue", "catalogue.json"), "w", newline="\n", encoding="utf-8") as f:
    json.dump({"format": 1, "games": sorted(offered, key=lambda g: g["title"].lower())}, f, indent=1)

with open(os.path.join(ROOT, "packages", "build_games.sh"), "w", newline="\n") as f:
    f.write("""# GENERATED. On ArcaOS: sh build_games.sh [id ...]   (no ids: all games)
export UNIXROOT=${UNIXROOT:-C:} TZ=UTC0
P=%s/Qt/OS2Play
[ $# -gt 0 ] || set -- %s
fail=0
for g in "$@"; do
  if rpmbuild -bb --target=pentium4 --define "_rpmdir $P/repo" --define "_builddir C:/rpmbuild/BUILD" \\
       --define "_buildrootdir C:/rpmbuild/BUILDROOT" $P/packages/$g.spec > $P/packages/$g.log 2>&1
  then echo "ok   $g"; rm -f $P/packages/$g.log
  else echo "FAIL $g (packages/$g.log)"; fail=1
  fi
done
exit $fail
""" % (VM_ROOT, " ".join(ids + ["os2play-catalogue"])))
# The catalogue travels as a package of its own, so yum delivers new games: no HTTPS
# code in the program.  Version = date and time of generation.
spec = """# GENERATED by tools/make_packages.py
Name:           os2play-catalogue
Version:        %s
Release:        1%%{?dist}
Summary:        Game catalogue of OS2Play
License:        BSD
BuildArch:      noarch
AutoReqProv:    no
%s
%%description
The list of games OS2Play offers.

%%install
rm -rf %%{buildroot}
mkdir -p %%{buildroot}%%{_datadir}/os2play
P=%s/Qt/OS2Play/catalogue
cp $P/catalogue.json $P/news.json %%{buildroot}%%{_datadir}/os2play/
cp -R $P/icons %%{buildroot}%%{_datadir}/os2play/

%%files
%%{_datadir}/os2play/catalogue.json
%%{_datadir}/os2play/news.json
%%{_datadir}/os2play/icons
""" % (time.strftime("%Y%m%d.%H%M"), "".join("Requires:       %s\n" % m for m in MINIMUM), VM_ROOT)
with open(os.path.join(ROOT, "packages", "os2play-catalogue.spec"), "w", newline="\n") as f:
    f.write(spec)
print(len(games), "games;", sum(g["license"] == "not declared" for g in games), "without a declared licence")
