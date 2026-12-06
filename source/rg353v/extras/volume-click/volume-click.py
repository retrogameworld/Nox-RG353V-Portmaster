#!/usr/bin/env python3
"""Volume click for ArkOS: plays a short tick after each volume-key press, so the new level can be heard
in games (ArkOS has no on-screen volume bar over games). ArkOS's own ogage still changes the volume;
this only listens. The tick goes through the default ALSA device (softvol "Master" + dmix), so it is
played at the new volume and mixes with the game's sound.
Install: /usr/local/bin/volume-click.py + volume-click.service (User=ark). Remove: disable the service."""
import glob, os, select, struct, subprocess, time, wave, math

KEY_VOLUMEDOWN, KEY_VOLUMEUP, EV_KEY = 114, 115, 1
EVENT = struct.Struct("llHHi")  # struct input_event on aarch64
CLICK = "/home/ark/.config/volume-click.wav"
DELAY = 0.07      # let ogage set the volume first
MIN_GAP = 0.09    # at most ~11 ticks a second while a key is held


def make_click(path):
    rate, ms = 44100, 28
    n = rate * ms // 1000
    frames = bytearray()
    for i in range(n):
        env = math.exp(-i / (n / 5.0))  # fast decay: a tick, not a beep
        s = int(0.55 * 32767 * env * math.sin(2 * math.pi * 1700 * i / rate))
        frames += struct.pack("<hh", s, s)
    with wave.open(path, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(bytes(frames))


def has_volume_keys(dev):
    # /sys/class/input/eventN/device/capabilities/key is a hex bitmap, highest word first
    try:
        words = open(f"/sys/class/input/{os.path.basename(dev)}/device/capabilities/key").read().split()
    except OSError:
        return False
    bits = 0
    for w in words:
        bits = (bits << 64) | int(w, 16)
    return bool(bits >> KEY_VOLUMEUP & 1 or bits >> KEY_VOLUMEDOWN & 1)


def main():
    if not os.path.exists(CLICK):
        make_click(CLICK)
    fds = []
    for dev in sorted(glob.glob("/dev/input/event*")):
        if has_volume_keys(dev):
            try:
                fds.append(os.open(dev, os.O_RDONLY | os.O_NONBLOCK))
            except OSError:
                pass
    if not fds:
        raise SystemExit("no input device with volume keys")
    last = 0.0
    while True:
        ready, _, _ = select.select(fds, [], [])
        hit = False
        for fd in ready:
            try:
                data = os.read(fd, EVENT.size * 64)
            except BlockingIOError:
                continue
            for off in range(0, len(data) - EVENT.size + 1, EVENT.size):
                _, _, typ, code, value = EVENT.unpack_from(data, off)
                if typ == EV_KEY and code in (KEY_VOLUMEUP, KEY_VOLUMEDOWN) and value in (1, 2):
                    hit = True
        now = time.monotonic()
        if hit and now - last >= MIN_GAP:
            last = now
            time.sleep(DELAY)
            subprocess.Popen(["aplay", "-q", CLICK], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


if __name__ == "__main__":
    main()
