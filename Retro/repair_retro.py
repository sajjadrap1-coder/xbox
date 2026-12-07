#!/usr/bin/env python3
"""Offline, opt-in repair for an existing Xbox 360 USB homebrew layout.
Dry-run by default; never formats, downloads games, or changes console clocks.
Python 3.10+. Close all apps using the USB drive before applying.
"""
import argparse
import datetime
import json
import pathlib
import re
import shutil
import sqlite3

PROFILE = {
    "CPUSpeed": "0", "AnisotropyLevel": "2", "Enable Logging": "False",
    "FrameSkip": "0", "FrameRate": "60", "ForceMaxEmulatedFPS": "60",
    "TextureFiltering": "1", "InternalResolution": "0", "TrueColor": "True",
    "TexScalingLevel": "0", "MipMap": "False", "VertexCache": "False",
    "Jit": "True", "SeparateCPUThread": "True", "SeparateIOThread": "True",
    "RenderingMode": "0", "SoftwareRendering": "False", "HardwareTransform": "True",
    "FastMemoryAccess": "True",
}

def update_ini(path, changes, backup, apply, required=True):
    raw = path.read_bytes()
    enc = "utf-8-sig" if raw.startswith(b"\xef\xbb\xbf") else "utf-8"
    text = raw.decode(enc)
    for key, value in changes.items():
        pattern = r"(?m)^" + re.escape(key) + r"[ \t]*=[^\r\n]*"
        text, count = re.subn(pattern, lambda _: key + " = " + value, text)
        if count != 1 and required:
            raise ValueError(f"{path.name}: expected one {key}, found {count}")
    if apply:
        shutil.copy2(path, backup / path.name)
        path.write_bytes(text.encode(enc))

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=pathlib.Path, help="External drive root, e.g. F:/")
    parser.add_argument("--apply", action="store_true")
    parser.add_argument("--local-psp", action="store_true", help="Move ISO files to Apps/PPSSPP")
    parser.add_argument("--flatten-n64", action="store_true", help="Move nested N64 ROMs to roms/n64")
    parser.add_argument("--aurora-device-id", help="Exact current USB device ID from console-generated MountedDevices")
    args = parser.parse_args()
    root = args.root.resolve()
    psp = root / "Apps/PPSSPP"
    salvia = root / "Apps/Salvia"
    db = root / "Apps/Aurora/Data/Databases"
    if not (psp / "default.xex").is_file() or not (psp / "ppsspp.ini").is_file():
        parser.error("Expected existing PPSSPP installation not found; check target.")
    backup = root / "_Tarasheh" / ("Backup-Retro-" + datetime.datetime.now().strftime("%Y%m%d-%H%M%S-%f"))
    moves = []
    changes = dict(PROFILE)
    if args.local_psp:
        for p in (root / "roms/psp").glob("*.iso"):
            moves.append((p, psp / p.name))
        changes.update({"DefaultGameFolder": "game:\\", "CurrentDirectory": "game:\\"})
    if args.flatten_n64:
        n64 = root / "roms/n64"
        if not (salvia / "config/n64.cfg").is_file():
            parser.error("Expected Salvia N64 configuration missing.")
        for p in n64.rglob("*"):
            if p.is_file() and p.suffix.lower() in (".z64", ".n64", ".zip") and p.parent != n64:
                moves.append((p, n64 / p.name))
    seen = set()
    for old, new in moves:
        key = str(new).casefold()
        if new.exists() or key in seen:
            parser.error(f"Destination collision: {new}")
        seen.add(key)
    # Validate settings before moving any game.
    update_ini(psp / "ppsspp.ini", changes, backup, False)
    if args.aurora_device_id:
        with sqlite3.connect((db / "content.db").resolve().as_uri() + "?mode=ro", uri=True) as conn:
            row = conn.execute("SELECT DeviceId FROM MountedDevices WHERE DeviceId=? AND MountPoint LIKE 'Usb%'", (args.aurora_device_id,)).fetchall()
        if len(row) != 1:
            parser.error("USB ID not found uniquely in existing console-generated database.")
        with sqlite3.connect((db / "settings.db").resolve().as_uri() + "?mode=ro", uri=True) as conn:
            count = conn.execute("SELECT COUNT(*) FROM ScanPaths WHERE Path IN (?,?,?)", (r"\Games", r"\Content\0000000000000000", r"\Apps")).fetchone()[0]
        if count != 3:
            parser.error("Expected three existing scan paths, no automatic rewrite attempted.")
    if args.flatten_n64:
        update_ini(salvia / "config/n64.cfg", {"menu_directory_recursive": "no"}, backup, False)
        update_ini(salvia / "salvia.cfg", {"showEmptyEmulators": "no"}, backup, False)
    print("Target:", root, "moves:", len(moves), "apply:", args.apply)
    if not args.apply:
        print("Dry run: no files changed."); return
    backup.mkdir(parents=True)
    (backup / "moves.json").write_text(json.dumps([{"old": str(a.relative_to(root)), "new": str(b.relative_to(root)), "bytes": a.stat().st_size} for a,b in moves], indent=2), encoding="utf-8")
    update_ini(psp / "ppsspp.ini", changes, backup, True)
    if args.local_psp:
        for name in ("searchdirs.txt", "recent.txt"):
            f = psp / name
            if f.exists(): shutil.copy2(f, backup / name)
        (psp / "searchdirs.txt").write_bytes(b"game:\\\n")
        (psp / "recent.txt").write_bytes(b"")
    if args.flatten_n64:
        update_ini(salvia / "config/n64.cfg", {"menu_directory_recursive": "no"}, backup, True)
        update_ini(salvia / "salvia.cfg", {"showEmptyEmulators": "no"}, backup, True)
    for old, new in moves:
        size = old.stat().st_size
        old.rename(new)
        if new.stat().st_size != size: raise IOError(f"Size mismatch: {new}")
    if args.aurora_device_id:
        shutil.copy2(db / "settings.db", backup / "settings.db")
        with sqlite3.connect(db / "settings.db") as conn:
            conn.execute("UPDATE ScanPaths SET DeviceId=? WHERE Path IN (?,?,?)", (args.aurora_device_id, r"\Games", r"\Content\0000000000000000", r"\Apps"))
            conn.execute("UPDATE SystemSettings SET Value='0' WHERE Name='ScanAutoStart'")
            if conn.execute("PRAGMA integrity_check").fetchone()[0] != "ok":
                raise IOError("SQLite integrity check failed")
    print("Completed. Backup:", backup)
if __name__ == "__main__":
    main()
