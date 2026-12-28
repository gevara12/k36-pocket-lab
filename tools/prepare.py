"""Compile phrase tables, offline Pinyin candidates and SDL font atlases."""
from collections import defaultdict
from io import BytesIO
from pathlib import Path
from struct import pack
import ast
import json
import re
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
OUT = Path(sys.argv[1]).resolve()
OUT.mkdir(parents=True, exist_ok=True)
LATIN = Path("/usr/share/fonts/truetype/dejavu")
CJK = Path("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc")
SANS = "DejaVuSansCondensed"
BOLD = SANS + "-Bold"
SERIF = "DejaVuSerifCondensed-Bold"
SIZES = [(BOLD, 14), (SANS, 16), (BOLD, 16), (SANS, 18), (BOLD, 19),
         (BOLD, 22), (SERIF, 24), (SERIF, 30), (SERIF, 44), (SERIF, 49)]
CHARS = ("".join(chr(c) for c in range(32, 127)) +
         "".join(chr(c) for c in range(1040, 1104)) +
         "Ёё«»№…—–·→↑←↓¬↔↕×•✓◆−Ω≈°²³⁴≤≥≠±÷√πΔλρ∞αβΣ∑µμθτφωηνσγ⇒∅₂₃₄₀₁₅₆₇₈₉↗↘↙↖↻‘’“”")
literal = re.compile(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"(?:\s*"(?:\\.|[^"\\])*")*')
cyrillic = re.compile("[А-ЯЁа-яё]")
east = re.compile("[\u4e00-\u9fff\u3000-\u303f\uff00-\uffef]")


def source_phrases():
    # Preserve spaces in fragments such as " V" and " / ". The translation
    # catalogue only contains the actual words, once per source phrase.
    terms = set()
    for folder in sorted(ROOT.glob("pocket-*")):
        for path in sorted(folder.rglob("*.hpp")):
            if "tests" in path.parts or path.name == "electricity.hpp":
                continue
            for token in literal.findall(path.read_text()):
                if token.startswith('"') and cyrillic.search(token):
                    terms.add(ast.literal_eval("(" + token + ")"))
    return terms


def strings():
    entries = {}
    for line in (ROOT / "locales/text.tsv").read_text().splitlines():
        if not line or line.startswith("#"):
            continue
        key, en, zh = line.split("\t")
        if not all((key, en, zh)) or key in entries or cyrillic.search(en + zh) or re.fullmatch(r"Key[0-9]+", en):
            raise ValueError("Invalid or duplicate row: " + line)
        entries[key] = (en, zh)
    result = []
    missing = set()
    terms = source_phrases()
    for key in sorted(terms):
        core = key.strip()
        if core not in entries:
            missing.add(core)
            continue
        l, r = key[:len(key)-len(key.lstrip())], key[len(key.rstrip()):]
        variants = [key] + [l + word + r for word in entries[core]]
        result.append("    {" + ", ".join(json.dumps(s, ensure_ascii=False) for s in variants) + "},")
    if missing:
        raise ValueError("Untranslated: " + repr(sorted(missing)[:20]))
    (OUT / "dictionary.inc").write_text("constexpr Phrase phrases[] = {\n" + "\n".join(result) + "\n};\n")
    print(len(entries), "phrases,", len(result), "exact forms")
    # Direct UI labels (keyboard, controller tips, context-sensitive units)
    # can also introduce glyphs that aren't in the main phrase table.
    sources = [p for d in [ROOT / "shared", *ROOT.glob("pocket-*")]
               for p in d.rglob("*") if p.suffix in {".hpp", ".inc", ".cpp"}]
    return "".join("".join(x) for x in entries.values()) + "".join(p.read_text() for p in sources)


def names(extra):
    # The first level of GB 2312 covers 3,755 common characters. Also make
    # every Han character used in a game available to the name keyboard.
    preferred = "星月小明天龙云海阳风林山一二三王李陈张刘黄吴周赵孙马杨飞乐宇文伟子雨华红白蓝金玉勇光雪可梦欣安晓美杰强涛晶娜宁宁东"
    frequent = "".join(bytes([row, col]).decode("gb2312", errors="ignore")
                       for row in range(0xb0, 0xd8) for col in range(0xa1, 0xff))
    han = list(dict.fromkeys(preferred + frequent + "".join(sorted(set(extra)))))
    han = [c for c in han if "\u4e00" <= c <= "\u9fff"]
    lines = subprocess.check_output(["uconv", "-x", "Han-Latin; Latin-ASCII; Lower;"],
                                    input="\n".join(han), text=True).splitlines()
    assert len(lines) == len(han)
    groups = defaultdict(list)
    for c, word in zip(han, lines):
        if re.fullmatch("[a-z]+", word):
            groups[word].append(c)
    for word, chars in {"lv":"吕绿旅律", "nv":"女", "le":"乐", "yue":"乐月", "zhong":"重中", "chang":"长", "zhang":"长张"}.items():
        for c in chars:
            if c in han and c not in groups[word]:
                groups[word].append(c)
    supported = "".join(sorted(set("".join("".join(x) for x in groups.values()))))
    rows = [f'constexpr char32_t nameCharacters[] = U"{supported}";', 'constexpr Syllable pinyin[] = {']
    for word, chars in sorted(groups.items()):
        rows.append('    {"' + word + '", U"' + "".join(chars) + '"},')
    (OUT/"pinyin.inc").write_text("\n".join(rows) + "\n};\n")
    return supported


def bake(chars, size, face, base, width):
    metrics = []
    x, y, row = 2, 2, 0
    for ch in chars:
        left, top, right, bottom = face.getbbox(ch, anchor="ls")
        w, h = max(1, right-left), max(1, bottom-top)
        if x + w + 2 >= width:
            x, y, row = 2, y + row + 3, 0
        advance = 64 * base.getlength(ch) if base else 64 * size
        metrics.append((ord(ch), x, y, w, h, left, top, round(advance)))
        x += w + 3
        row = max(row, h)
    if y + row + 2 > 2048:
        raise OverflowError(f"Atlas too tall at size {size}, height {y + row + 2}")
    bitmap = Image.new("L", (width, y + row + 2))
    draw = ImageDraw.Draw(bitmap)
    for code, x, y, w, h, left, top, advance in metrics:
        draw.text((x-left, y-top), chr(code), font=face, anchor="ls", fill=255)
    pixels = BytesIO()
    bitmap.save(pixels, format="PNG", compress_level=7)
    meta = pack("<HH", size, len(metrics))
    meta += b"".join(pack("<HHHHHhhH", *glyph) for glyph in metrics)
    return meta + pack("<I", pixels.tell()) + pixels.getvalue()


def western(index, family, size, density):
    path = str(LATIN / (family + ".ttf"))
    base = ImageFont.truetype(path, size)
    face = ImageFont.truetype(path, size * density)
    chars = "0123456789/.,−+%" if index == 8 else CHARS
    if index == 9:
        chars = "".join(c for c in chars if c.isalpha() or c in "?!: '’.-")
    return bake(chars, size, face, base, 1024 if density == 1 else 2048)


def build():
    text = strings()
    if "--words" in sys.argv:
        return
    extra = set(east.findall(text))
    extra.update(names(extra))
    chars = "".join(sorted(extra))
    for size in (26, 25, 24, 23, 22):
        try:
            # Index 2 selects the Simplified Chinese face in Ubuntu's Noto collection.
            font = ImageFont.truetype(str(CJK), size, index=2)
            assert font.getname()[0].endswith(" SC")
            han = bake(chars, size, font, None, 2048)
            print(len(chars), "CJK glyphs at", size, "px")
            break
        except OverflowError:
            if size == 22:
                raise
    count = 4 if "--desktop" in sys.argv else 1
    with (OUT/"fonts.bin").open("wb") as f:
        f.write(pack("<I", count))
        for d in range(1, count+1):
            block = b"".join(western(i,family,size,d) for i,(family,size) in enumerate(SIZES))
            f.write(pack("<I", len(block)))
            f.write(block)
        f.write(han)


if __name__ == "__main__":
    build()
