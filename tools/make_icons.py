"""catalogue/icons/<id>.png from each game's own icon, or from a crop of its title screen.

usage: python tools/make_icons.py [screenshot folder]

The icons are committed; run this only to add a game.  Games without an icon of their own
need a screenshot <folder>/<id>.png (the whole game picture, any size).
"""
import os
import re
import struct
import sys

from PIL import Image, ImageColor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAMES = os.path.normpath(os.path.join(ROOT, "..", "..", "Games"))
SIZE = 128

OWN = {
    "pokerth": "GAME-QT-CARDS-PokerTH/data/gfx/gui/misc/windowicon_transparent.png",
    "defendguin": "GAME-SDL-ACTION-Defendguin/defendguin-icon.png",
    "madbomber": "GAME-SDL-ACTION-MadBomber/data/images/icon.png",
    "vectoroids": "GAME-SDL-ACTION-Vectoroids/data/images/icon.png",
    "powermanga": "GAME-SDL-ACTION-Powermanga/powermanga.xpm",
    "supertux": "GAME-SDL-ACTION-SuperTux/supertux-milestone1.png",
    "minesweeper": "GAME-QT-BOARD-Minesweeper/resources/images/mine.png",
    "wimsudoku": "GAME-QT-PUZZLE-WimSudoku/src/resources/images/icon.png",
    "wizznic": "GAME-SDL-PUZZLE-Wizznic/data/wmicon.png",
    "windys": "GAME-QT-ACTION-Windys/data/Graphics/Icon.png",
    "jag": "GAME-QT-PUZZLE-JAG/src/images/icon256.png",
    "hexglass": "GAME-QT-PUZZLE-HexGlass/resources/logo512x512.xpm",
    "cutechess": "GAME-QT-BOARD-CuteChess/projects/gui/res/icons/cutechess_256x256.png",
    "puzzles": "GAME-QT-PUZZLE-SimonTathamPuzzles/os2/puzzles.png",
    "qbriscola": "GAME-QT-CARDS-QBriscola/resources/icons/logo.ico",
    "pentobi": "_ports/icons/pentobi.png",
    "hearts": "_ports/icons/hearts.png",
    "cines": "GAME-QT-BOARD-CINES/packaging/cines.png",
    "stackandconquer": "GAME-QT-BOARD-StackAndConquer/icons/hicolor/256x256/apps/page.codeberg.elth0r0.stackandconquer.png",
    "connect": "GAME-QT-PUZZLE-Connect/icon/icon.ico",
    "sudokuqt": "GAME-QT-PUZZLE-SudokuQt/sudoku/icons/sudoku.png",
    "q5go": "GAME-QT-BOARD-q5Go/src/images/Bowl.ico",
    "gameshub": "_ports/icons/gameshub.png",
    "quackle": "GAME-QT-BOARD-Quackle/Icon.png",
    "tttfh": "GAME-QT-BOARD-TicTacToeFromHell/tttfh.png",
    "patience": "GAME-QT-CARDS-Patience/icon.ico",
    "libremines": "GAME-QT-BOARD-LibreMines/share/icons/libremines.ico",
    "tetzle": "GAME-QT-PUZZLE-Tetzle/icons/hicolor/128x128/apps/tetzle.png",
    "fairseabattle": "GAME-QT-BOARD-Fairseabattle/images/auto.png",
    "blubbels": "GAME-QT-PUZZLE-Blubbels/icons/logo100x100.png",
    "npuzzle": "GAME-QT-PUZZLE-nPuzzle/sourceCode/client/icon.ico",
    "suqoku": "GAME-QT-PUZZLE-Suqoku/icon.ico",
    "qsolocards": "GAME-QT-CARDS-QSoloCards/images/sol128x128.png",
    "qtwister": "GAME-QT-BOARD-qTwister/icons/qtwister_logo_256.png",
    "qtmind": "GAME-QT-PUZZLE-QtMind/android/res/drawable-hdpi/icon.png",
    "bloqus": "GAME-QT-PUZZLE-Bloqus/images/bloqus_icon_64.png",
    "cutegomoku": "GAME-QT-BOARD-CuteGomoku/gomokub.png",
    "minefield": "GAME-QT-PUZZLE-Minefield/icon.ico",
    "qball": "GAME-QT-ACTION-QBall/QBall.png",
    "multilotek": "GAME-QT-CARDS-Multilotek/images/multilotek128.png",
    "gameoflife": "GAME-QT-BOARD-GameOfLife/icon.ico",
    "pegsolitaire": "GAME-QT-BOARD-Peg-Solitaire/images/peg-solitaire.png",
    "glpeces": "GAME-QT-PUZZLE-Glpeces/glpeces.xpm",
    "iqpuzzle": "GAME-QT-PUZZLE-iQPuzzle/icons/hicolor/128x128/apps/page.codeberg.elth0r0.iqpuzzle.png",
    "gottet": "GAME-QT-PUZZLE-Gottet/icons/hicolor/128x128/apps/gottet.png",
    "hexalate": "GAME-QT-PUZZLE-Hexalate/icons/hicolor/128x128/apps/hexalate.png",
    "pege": "GAME-QT-BOARD-Peg-E/icons/hicolor/128x128/apps/peg-e.png",
    "simsu": "GAME-QT-PUZZLE-Simsu/icons/hicolor/128x128/apps/simsu.png",
    "connectagram": "GAME-QT-PUZZLE-Connectagram/icons/hicolor/128x128/apps/connectagram.png",
    "cutemaze": "GAME-QT-PUZZLE-CuteMaze/icons/hicolor/128x128/apps/cutemaze.png",
    "tanglet": "GAME-QT-PUZZLE-Tanglet/icons/hicolor/128x128/apps/tanglet.png",
    "samegame": "GAME-QT-BOARD-Same_Game/Source/samegame.png",
    "luola": "GAME-SDL-ACTION-Luola/luola.png",
    "zatacka": "GAME-SDL-ACTION-Zatacka/data/icons/zatackax.png",
    "rili": "GAME-SDL-PUZZLE-Ri-li/data/Li-ri-icon-128x128.png",
    "hexahop": "GAME-SDL-PUZZLE-Hex-a-Hop/data/hex-a-hop.png",
    "einstein": "GAME-SDL-PUZZLE-Einstein/res/large-a1.bmp",
    "airstrike": "GAME-SDL-ACTION-AirStrike/airstrike_icon.png",
    "amphetamine": "GAME-SDL-ACTION-Amphetamine/amph.xpm",
    "anagramarama": "GAME-SDL-PUZZLE-Anagramarama/src/ag.ico",
    "berusky": "GAME-SDL-PUZZLE-Berusky/data/Windows/berusky.ico",
    "biniax2": "GAME-SDL-PUZZLE-Biniax-2/Biniax2.ico",
    "blobwars": "GAME-SDL-ACTION-Blobwars_Metal_Blob_Solid/blobwars.ico",
    "donceferino": "GAME-SDL-ACTION-DonCeferino/data/ima/icono.png",
    "snakeme": "GAME-SDL-PUZZLE-Snakeme/icons/snakeme.ico",
    "syasokoban2": "GAME-SDL-PUZZLE-Still_Yet_Another_Sokoban_2/data/sokoban/icon/application_icon.ico",
    "atomiks": "GAME-SDL-PUZZLE-Atomiks/atomiks.ico",
    "xrick": "GAME-SDL-ACTION-xrick/src/xrickPC.ico",
    "54321": "GAME-SDL-PUZZLE-54321/archs/Darwin/Resources/54321.icns",
    "anarch": "GAME-SDL-ACTION-Anarch/assets/ICON.BMP",
    "sopwith": "GAME-SDL-ACTION-Sopwith/icon.png",
    "lbreakouthd": "GAME-SDL-ACTION-LBreakoutHD/lbreakouthd256.png",
    "ltris": "GAME-SDL-PUZZLE-LTris/ltris2.png",
    "barrage": "GAME-SDL-ACTION-Barrage/barrage.png",
    "icebreaker": "GAME-SDL-ACTION-IceBreaker/icebreaker_128.png",
    "gemdropx": "GAME-SDL-PUZZLE-GemDropX/data/images/gemdropx-icon.xpm",
    "circuslinux": "GAME-SDL-ACTION-CircusLinux/data/images/circuslinux-icon.xpm",
    "davegnukem": "GAME-SDL-ACTION-Dave_Gnukem/data/icon/application_icon.ico",
    "meritous": "GAME-SDL-ADVENTURE-Meritous/dat/i/icon.png",
    "tennix": "GAME-SDL-ACTION-Tennix/data/tennix.png",
    "2h4u": "GAME-SDL-PUZZLE-2H4U/data/images/icone.png",
    "2pong": "GAME-SDL-STRATEGY-2Pong/src/icon.bmp",
    "abe": "GAME-SDL-ADVENTURE-Abe-s_Amazing_Adventure/xcode/icon.icns",
    "alizarintetris": "GAME-SDL-PUZZLE-Alizarin_Tetris/icon.xpm",
    "amoebax": "GAME-SDL-PUZZLE-Amoebax/data/amoebax.ico",
    "qtdigits": "GAME-QT-PUZZLE-Qt_Digits/images/cow.png",
    "qtpairs": "GAME-QT-PUZZLE-Qt_Pairs/images/6.png",
    "tileworld2": "GAME-SDL-PUZZLE-Tile-World-2/tworld2.png",
    "fishfillets": "GAME-SDL-PUZZLE-Fish_Fillets/images/icon.png",
    "zeropoint": "GAME-STRATEGY-ZeroPoint/src/ZeroPoint.png",
    "xbill": "GAME-ACTION-XBill/src/xbill.ico",
    "cdogs": "cdogs-sdl/build/linux/cdogs-icon.128.png",
    "edgar": "GAME-SDL-ACTION-Edgar/icons/128x128.png",
    "bomberclone": "GAME-SDL-ACTION-BomberClone/data/pixmaps/bomberclone.ico",
    "caph": "_sdl3work/GAME-SDL-EDUCATIONAL-Caph/icon.png",
    "formido": "GAME-SDL-ACTION-Formido/macosx/formido.icns",
    "gilbert": "GAME-SDL-ACTION-Gilbert_and_the_Doors/icone 256x256.png",
    "jumpnbump": "GAME-SDL-ACTION-JumpnBump/dist/jumpnbump.ico",
    "kobodeluxe": "GAME-SDL-ACTION-KoboDeluxe/kobodl.ico",
    "kuklomenos": "GAME-SDL-ACTION-Kuklomenos/icons/kuklomenos.ico",
    "mirrormagic": "GAME-SDL-STRATEGY-MirrorMagic/MirrorMagic.ico",
    "rocksndiamonds": "GAME-SDL-STRATEGY-RocksnDiamonds/graphics/gfx_classic/icons/icon.png",
    "sdlroids": "GAME-SDL-ACTION-SDLRoids/icons/sdlroids-48x48.xpm",
    "tinytrispc": "GAME-SDL-PUZZLE-TinyTrisPC/Tinytris.ico",
    "toppler": "GAME-SDL-STRATEGY-Toppler/dist/toppler40.xpm",
}


def os2_icon(data):
    """The first picture of an OS/2 .ico: a 'CI' colour icon, possibly inside a 'BA' array."""
    start = 14 if data[:2] == b"BA" else 0
    assert data[start:start + 2] == b"CI", "not an OS/2 colour icon"

    def part(pos):
        off = struct.unpack_from("<I", data, pos + 10)[0]
        fix = struct.unpack_from("<I", data, pos + 14)[0]
        if fix == 12:
            w, h, _, bits = struct.unpack_from("<4H", data, pos + 18)
            entry = 3
        else:
            w, h = struct.unpack_from("<2I", data, pos + 18)
            _, bits = struct.unpack_from("<2H", data, pos + 26)
            entry = 4
        table = pos + 14 + fix
        colours = [(data[table + i * entry + 2], data[table + i * entry + 1], data[table + i * entry])
                   for i in range(1 << bits)] if bits <= 8 else []
        return off, w, h, bits, colours, table + len(colours) * entry

    def value(off, w, bits, colours, x, row):
        line = off + row * ((w * bits + 31) // 32 * 4)
        if bits == 24:
            b, g, r = data[line + 3 * x:line + 3 * x + 3]
            return (r, g, b)
        byte = data[line + x * bits // 8]
        return colours[(byte >> (8 - bits - x * bits % 8)) & ((1 << bits) - 1)]

    moff, mw, mh, mbits, mcolours, second = part(start)
    off, w, h, bits, colours, _ = part(second)
    image = Image.new("RGBA", (w, h))
    for y in range(h):          # rows are stored bottom up; the AND mask follows the XOR mask
        row = h - 1 - y
        for x in range(w):
            hidden = value(moff, mw, mbits, mcolours, x, row + h) != (0, 0, 0)
            image.putpixel((x, y), (0, 0, 0, 0) if hidden else value(off, w, bits, colours, x, row) + (255,))
    return image


def xpm(text):
    """XPM 3, any number of characters per pixel."""
    lines = re.findall(r'"((?:[^"\\]|\\.)*)"', text)
    w, h, n, size = (int(v) for v in lines[0].split()[:4])
    colours = {}
    for line in lines[1:n + 1]:
        key, spec = line[:size], line[size:].split()
        name = spec[spec.index("c") + 1]
        if name.lower() == "none":
            colours[key] = (0, 0, 0, 0)
        elif name.startswith("#"):
            step = (len(name) - 1) // 3
            colours[key] = tuple(int(name[1 + i * step:3 + i * step], 16) for i in range(3)) + (255,)
        else:
            colours[key] = ImageColor.getrgb(name) + (255,)
    image = Image.new("RGBA", (w, h))
    for y, line in enumerate(lines[n + 1:n + 1 + h]):
        for x in range(w):
            image.putpixel((x, y), colours[line[x * size:(x + 1) * size]])
    return image


def load(path):
    if path.lower().endswith(".xpm"):
        return xpm(open(path, encoding="latin-1").read())
    data = open(path, "rb").read()
    if data[:2] in (b"CI", b"BA"):
        return os2_icon(data)
    return Image.open(path)


def square(image):
    """The picture centred on a transparent SIZE x SIZE canvas; small pixel art stays sharp."""
    image = image.convert("RGBA")
    scale = SIZE / max(image.size)
    how = Image.NEAREST if scale >= 2 else Image.LANCZOS
    size = (max(1, round(image.width * scale)), max(1, round(image.height * scale)))
    canvas = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    canvas.paste(image.resize(size, how), ((SIZE - size[0]) // 2, (SIZE - size[1]) // 2))
    return canvas


shots = sys.argv[1] if len(sys.argv) > 1 else None
out = os.path.join(ROOT, "catalogue", "icons")
os.makedirs(out, exist_ok=True)
for gid in open(os.path.join(ROOT, "catalogue", "published.txt")).read().split():
    target = os.path.join(out, gid + ".png")
    try:
        if gid in OWN:
            picture = load(os.path.join(GAMES, OWN[gid]))
        elif shots and os.path.exists(os.path.join(shots, gid + ".png")):
            picture = Image.open(os.path.join(shots, gid + ".png"))
            side = min(picture.size)
            left, top = (picture.width - side) // 2, (picture.height - side) // 2
            picture = picture.crop((left, top, left + side, top + side))
        else:
            if not os.path.exists(target):
                print("no icon for", gid)
            continue
        square(picture).save(target)
    except Exception as e:
        print(gid, "failed:", e)
