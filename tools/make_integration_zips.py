#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
# SPDX-License-Identifier: AGPL-3.0-only
"""Zip each integration in a folder; the same sources always give the same zip.

    make_integration_zips.py <integrationsDir> <outDir>
"""
import json
import os
import sys
import zipfile

FIXED_TIME = (2026, 1, 1, 0, 0, 0)
MANIFEST = "integration.json"
# The same names core/integrations/IntegrationFiles.cpp leaves out of an install.
LEFT_OUT_FOLDERS = {"__pycache__", "__MACOSX"}
MADE_BY_THE_SYSTEM = {".DS_Store", "Thumbs.db", "desktop.ini"}


def made_by_the_system(name: str) -> bool:
    return name in MADE_BY_THE_SYSTEM or name.startswith("._")


def entries_of(folder: str) -> list[tuple[str, str]]:
    out = []
    for root, dirs, files in os.walk(folder):
        dirs[:] = sorted(d for d in dirs if d not in LEFT_OUT_FOLDERS and not made_by_the_system(d))
        for name in sorted(files):
            if made_by_the_system(name):
                continue
            path = os.path.join(root, name)
            out.append((path, os.path.relpath(path, folder).replace(os.sep, "/")))
    return out


def pack(folder: str, out_dir: str) -> str:
    name = os.path.basename(os.path.normpath(folder))
    with open(os.path.join(folder, MANIFEST), encoding="utf-8") as f:
        manifest = json.load(f)
    if manifest.get("id") != name:
        raise SystemExit(f"error: {folder}/{MANIFEST} has id {manifest.get('id')!r}, its folder is {name!r}")
    target = os.path.join(out_dir, name + ".zip")
    with zipfile.ZipFile(target, "w", zipfile.ZIP_DEFLATED) as z:
        for path, arc in entries_of(folder):
            info = zipfile.ZipInfo(arc, FIXED_TIME)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            with open(path, "rb") as f:
                z.writestr(info, f.read())
    return target


def main() -> int:
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    src, out_dir = sys.argv[1:3]
    os.makedirs(out_dir, exist_ok=True)
    folders = sorted(d for d in os.listdir(src) if os.path.isfile(os.path.join(src, d, MANIFEST)))
    if not folders:
        raise SystemExit(f"error: no integration folders with {MANIFEST} under {src}")
    for d in folders:
        print("wrote " + pack(os.path.join(src, d), out_dir))
    return 0


if __name__ == "__main__":
    sys.exit(main())
