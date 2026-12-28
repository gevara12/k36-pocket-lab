"""Exercise the unmodified, extracted Ports launchers against a 44.1 kHz ALSA sink."""
from array import array
import os
from pathlib import Path
import select
import subprocess
import sys
import tempfile
import time
import zipfile

RELEASE = Path(sys.argv[1]).resolve()
WORK = Path(sys.argv[2]).resolve()
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from package import BUNDLE, GAMES, NOTICES, filename

COUNT = 2 + len(NOTICES)


def verify_zip(ports):
    names = set()
    with zipfile.ZipFile(RELEASE / BUNDLE) as both:
        assert both.testzip() is None
        assert len(GAMES) == 25
        for game in GAMES:
            with zipfile.ZipFile(RELEASE / filename(game)) as single:
                assert single.testzip() is None and len(single.infolist()) == COUNT
                assert not names.intersection(single.namelist())
                for f in single.infolist():
                    name = f.filename
                    assert both.read(name) == single.read(name)
                    assert both.getinfo(name).external_attr == f.external_attr
                    names.add(name)
                    assert not Path(name).is_absolute() and ".." not in Path(name).parts
                    path = Path(both.extract(name, ports))
                    path.chmod(f.external_attr >> 16 & 0o777)
        assert len(both.namelist()) == COUNT * len(GAMES) and set(both.namelist()) == names


def exercise(game, title, ports):
    folder = ports / ("pocket-" + game)
    command = ports / (title + ".sh")
    assert os.access(command, os.X_OK) and os.access(folder / game, os.X_OK)
    subprocess.run(["bash", "-n", command], check=True)
    fifo = ports.parent.parent / (game + "-out.raw")
    os.mkfifo(fifo)
    # ALSA_CONFIG_PATH is a whitespace-delimited search list.
    # Keep the launcher in a path with spaces but the device config outside it.
    alsa = ports.parent.parent / "alsa.conf"
    alsa.write_text(f"""
</usr/share/alsa/alsa.conf>
pcm.capture {{
  type file
  slave.pcm "null"
  file "{fifo}"
  format raw
}}
pcm.!default {{ type plug slave {{ pcm "capture" rate 44100 }} }}
pcm.!plughw {{
 @args [ CARD DEV SUBDEV ]
 @args.CARD {{ type string default "0" }}
 @args.DEV {{ type integer default 0 }}
 @args.SUBDEV {{ type integer default -1 }}
 type null
}}
""")
    # Simulate the front end passing a bad device. The launcher must clear it.
    env = dict(os.environ, SDL_VIDEODRIVER=os.getenv("TEST_VIDEO", "dummy"),
               SDL_RENDER_DRIVER="software", SDL_AUDIO_DEVICE_NAME="missing_device",
               AUDIODEV="plughw:0,0", ALSA_CONFIG_PATH=str(alsa),
               EGL_PLATFORM="surfaceless", LIBGL_ALWAYS_SOFTWARE="1")
    log = folder / (game + ".log")
    samples = array("h")
    peak = 0
    fd = os.open(fifo, os.O_RDONLY | os.O_NONBLOCK)
    try:
        with subprocess.Popen([str(command)], cwd=WORK, env=env) as proc:
            try:
                limit = time.monotonic()+8
                while time.monotonic()<limit and proc.poll() is None and peak<200:
                    if select.select([fd], [], [], .04)[0]:
                        block = os.read(fd, 32768)
                        if block:
                            wave = array("h", block)
                            samples.extend(wave)
                            peak = max(peak, max(map(abs, wave)))
                            if len(samples)>441000:
                                del samples[:220500]
                        else:
                            time.sleep(.002)
            finally:
                if proc.poll() is None:
                    proc.terminate()
                limit = time.monotonic()+5
                # The ALSA worker may be waiting on the pipe during SDL_Quit.
                while time.monotonic()<limit and proc.poll() is None:
                    if select.select([fd], [], [], .04)[0]:
                        os.read(fd, 32768)
                if proc.poll() is None:
                    proc.kill()
                proc.wait()
    finally:
        os.close(fd)
    output = log.read_text()
    print(output, end="")
    assert proc.returncode == 0, (title, proc.returncode)
    assert "Audio alsa default stereo 44100" in output
    assert peak>200, (title, peak)
    assert not (folder / "saves").exists(), "Player screen must not modify saves"
    print("PASS", title, "standalone script, audio peak", peak, "graceful SIGTERM")


with tempfile.TemporaryDirectory(prefix="ports.", dir=WORK) as folder:
    path = Path(folder) / "Внешняя карта" / "ports"
    verify_zip(path)
    subprocess.run(["sha256sum", "-c", "SHA256SUMS"], cwd=RELEASE, check=True)
    for game, title in GAMES.items():
        exercise(game, title, path)
    assert not (path / ".pocket-lab").exists()
    print("PASS all 25 unmodified launchers and 26 archives")
