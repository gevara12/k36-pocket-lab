"""Export only the 25 native executables, launchers and dependency notices."""
from pathlib import Path
import hashlib
import struct
import sys
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
BUNDLE = "K36-Pocket-Lab.zip"
GAMES = {game: title for game, family, code, title in
         (line.split("\t") for line in (ROOT / "catalog.tsv").read_text().splitlines() if line)}
NOTICES = ("DejaVu", "NotoCJK", "ICU", "SDL2", "stb")


def filename(game):
    return GAMES[game].replace(" ", "-").replace("'", "") + "-K36.zip"


def entries(game, build):
    binary = (build / game / game).read_bytes()
    if binary[:6] != b"\x7fELF\x02\x01" or struct.unpack_from("<H", binary, 18)[0] != 183:
        raise ValueError(f"{game} is not an AArch64 ELF")
    if b"libSDL2-2.0.so.0" not in binary or b"POCKET_TEST_LANGUAGE" in binary:
        raise ValueError(f"{game} is not a release binary")
    for asset in (build / (game + "-k36.art"), build / "fonts.bin"):
        if not asset.stat().st_size or asset.read_bytes() not in binary:
            raise ValueError(f"Missing {asset.name} in {game}")
    launcher = (ROOT / "launcher.sh").read_text().replace("@GAME@", game)
    assert launcher.startswith("#!/bin/bash\n") and "\r" not in launcher
    prefix = "pocket-" + game + "/"
    files = {GAMES[game] + ".sh": (0o755, launcher.encode()),
             prefix + game: (0o755, binary)}
    for name in NOTICES:
        leaf = "licenses/" + name + ".txt"
        files[prefix + leaf] = (0o644, (ROOT / leaf).read_bytes())
    return files


def archive(path, files):
    tmp = path.with_name(path.name + ".writing")
    with ZipFile(tmp, "w") as z:
        for name, (mode, body) in sorted(files.items()):
            entry = ZipInfo(name, (2026, 12, 28, 0, 0, 0))
            entry.create_system = 3
            entry.external_attr = (0o100000 | mode) << 16
            z.writestr(entry, body, compress_type=ZIP_DEFLATED, compresslevel=9)
    with ZipFile(tmp) as z:
        assert not z.testzip() and sorted(z.namelist()) == sorted(files)
        for name, (mode, body) in files.items():
            assert z.read(name) == body
            assert z.getinfo(name).external_attr >> 16 == 0o100000 | mode
    tmp.replace(path)
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    print(path.name, path.stat().st_size, "bytes", digest)
    return digest + "  " + path.name + "\n"


def package(build, release):
    assert len(GAMES) == 25
    release.mkdir(parents=True, exist_ok=True)
    combined, hashes = {}, []
    for game in GAMES:
        files = entries(game, build)
        hashes.append(archive(release / filename(game), files))
        assert combined.keys().isdisjoint(files)
        combined.update(files)
    hashes.insert(0, archive(release / BUNDLE, combined))
    (release / "SHA256SUMS").write_text("".join(hashes))


if __name__ == "__main__":
    package(Path(sys.argv[1]), Path(sys.argv[2]))
