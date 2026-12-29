"""Puts an installed app in the Steam library, with its artwork and a controller layout.

    steam_library.py <menu entry> <program> <name> <artwork directory>

Steam itself adds the app, as SteamOS's own `steamos-add-to-steam` asks it to, because it keeps
its shortcuts in memory while it runs. The facts are in docs/reference/steam-deck.md.
"""

import os
import shutil
import struct
import subprocess
import sys
import time
import urllib.parse
from pathlib import Path

ADD_TIMEOUT_S = 45
REQUEST_FILE = Path("/tmp/addnonsteamgamefile")
MAX_SHORTCUTS_BYTES = 16 * 1024 * 1024
LAYOUT = "controller_neptune_gamepad_joystick.vdf"
LAYOUT_SET = "configset_controller_neptune.vdf"
NOT_IN_A_KEY = '/\\?%*:|"<>.'
ARTWORK = {
    "portrait": "{}p.png",
    "landscape": "{}.png",
    "hero": "{}_hero.png",
    "logo": "{}_logo.png",
}


def text_at(data, at):
    end = data.index(b"\0", at)
    return data[at:end].decode("utf-8", "replace"), end + 1


def read_map(data, at):
    """One map of Valve's binary KeyValues, its keys in lower case, and where it ends."""
    entries = {}
    while data[at] != 0x08:
        kind = data[at]
        key, at = text_at(data, at + 1)
        if kind == 0x00:
            value, at = read_map(data, at)
        elif kind == 0x01:
            value, at = text_at(data, at)
        elif kind == 0x02:
            value, at = struct.unpack_from("<I", data, at)[0], at + 4
        else:
            raise ValueError(f"unknown kind {kind}")
        entries[key.lower()] = value
    return entries, at + 1


def shortcuts(file):
    try:
        if file.stat().st_size > MAX_SHORTCUTS_BYTES:
            return []
        root, _ = read_map(file.read_bytes() + b"\x08", 0)
    except (OSError, ValueError, IndexError, struct.error):
        return []
    found = root.get("shortcuts", {})
    return [entry for entry in found.values() if isinstance(entry, dict)]


def steam_directory():
    for path in ("~/.local/share/Steam", "~/.steam/steam"):
        directory = Path(path).expanduser()
        if (directory / "userdata").is_dir():
            return directory
    return None


def placed(steam, names):
    """The accounts whose library starts one of `names`, each with the id Steam gave it."""
    found = []
    for file in sorted(steam.glob("userdata/*/config/shortcuts.vdf")):
        for entry in shortcuts(file):
            started = " ".join(str(entry.get(key, "")) for key in ("exe", "launchoptions", "shortcutpath"))
            if any(name in started for name in names) and isinstance(entry.get("appid"), int):
                found.append((file.parent.parent, entry["appid"]))
    return found


def ask_steam(menu_entry):
    REQUEST_FILE.touch()
    url = "steam://addnonsteamgame/" + urllib.parse.quote(str(menu_entry), safe="")
    subprocess.Popen(
        ["steam", url],
        stdin=subprocess.DEVNULL,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        start_new_session=True,
    )


def wait_until_placed(steam, names):
    deadline = time.monotonic() + ADD_TIMEOUT_S
    while time.monotonic() < deadline:
        found = placed(steam, names)
        if found:
            return found
        time.sleep(0.5)
    return []


def copy_artwork(artwork, account, appid):
    grid = account / "config" / "grid"
    grid.mkdir(parents=True, exist_ok=True)
    for name, target in ARTWORK.items():
        picture = artwork / f"{name}.png"
        if picture.is_file():
            shutil.copyfile(picture, grid / target.format(appid))


def layout_key(name):
    return "".join(letter for letter in name.lower() if letter not in NOT_IN_A_KEY)


def choose_layout(steam, account, name):
    """Gives the app the gamepad layout, unless its owner already has one for it."""
    file = steam / "steamapps/common/Steam Controller Configs" / account.name / "config" / LAYOUT_SET
    key = layout_key(name)
    text = file.read_text("utf-8") if file.is_file() else '"controller_config"\n{\n}\n'
    end = text.rstrip().rfind("}")
    if f'"{key}"' in text.lower() or end < 0:
        return
    block = f'\t"{key}"\n\t{{\n\t\t"template"\t\t"{LAYOUT}"\n\t}}\n'
    file.parent.mkdir(parents=True, exist_ok=True)
    part = file.with_suffix(".part")
    part.write_text(text[:end] + block + text[end:], "utf-8")
    os.replace(part, file)


def main(menu_entry, program, name, artwork):
    steam = steam_directory()
    if steam is None:
        return 1
    names = (program, menu_entry)
    found = placed(steam, names)
    if not found:
        ask_steam(menu_entry)
        found = wait_until_placed(steam, names)
    for account, appid in found:
        copy_artwork(Path(artwork), account, appid)
        choose_layout(steam, account, name)
    return 0 if found else 1


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
