"""Check that every game serializes the same three profiles and language."""
import struct
from pathlib import Path
import sys
import zlib

ROOT = Path(__file__).resolve().parents[1]
GAMES = [row.split("\t")[0] for row in (ROOT / "catalog.tsv").read_text().splitlines() if row]
NAMES = ("Nova", "Ёж", "小明")


def validate(path, locale):
    expected = bytearray(struct.pack("<IQB", 0x31424C50, 3, locale))
    for name in NAMES:
        expected += bytes([len(name)]) + name.encode("utf-16-le")
    expected += struct.pack("<I", zlib.crc32(expected))
    assert path.read_bytes() == expected, f"Profile data mismatch in {path}"


def check(folder):
    passed = 0
    for game in GAMES:
        for lid, language in enumerate(("en", "ru", "zh")):
            checks = list((folder / language).glob(game + "-*/profile-check/players.a"))
            assert checks, f"Missing test for {game} in {language}"
            for file in checks:
                validate(file, lid)
            passed += 1
    print("Verified profile interchange format across", passed, "game/language pairs.")


if __name__ == "__main__":
    check(Path(sys.argv[1]))
