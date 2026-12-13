#!/usr/bin/env python3
"""Build a test server from public downloads, for use with run.py --server-root."""

import argparse
import hashlib
import io
from pathlib import Path
import sys
import tarfile
import urllib.request
import zipfile

OMP = "openmultiplayer/open.mp/releases/download/v1.5.8.3079/"
COMPILER = "openmultiplayer/compiler/releases/download/v3.10.11/"
SSCANF = "Y-Less/sscanf/releases/download/v2.13.8/"
PAWNPLUS = "IS4Code/PawnPlus/releases/download/v1.5.3/"
FILEMANAGER = "Se8870/SA-MP-FileManager/releases/download/1.5.1/"
CRASHDETECT = "AmyrAhmady/samp-plugin-crashdetect/releases/download/v4.22/"

# (path on github.com, SHA-256)
RELEASES = {
    "linux": {
        "server": (OMP + "open.mp-linux-x86.tar.gz", "5df708898cbbb97f6c299ad5c1ff663a52ad4d3d39b3d561f1fe08a32df424f4"),
        "compiler": (COMPILER + "pawnc-3.10.11-linux.tar.gz", "13977433acb1dfb23e3ec6354f622115d5073e97aced9395058a9db59d2564c2"),
        "sscanf": (SSCANF + "sscanf-2.13.8-linux.tar.gz", "7e407864dfed5203bcd2a1134fdab60fce233b7b5c89fca8ccd06d8b7b0f5889"),
        "pawnplus": (PAWNPLUS + "PawnPlus.so", "c95414adcaba9be737edbfa72b2351c38f4a93bb647931bc341707156fa33603"),
        "filemanager": (FILEMANAGER + "FileManager_1.5.1_Linux.zip", "398def9722e306a26cb9af86c89916d03dc735c737108ace3fb9fd5149b75bed"),
        "crashdetect": (CRASHDETECT + "crashdetect-4.22-linux.tar.gz", "150698395221d58f69cfa6a850f540d702734c49a527bb72d889e635a24a9bae"),
    },
    "windows": {
        # This one includes the compiler.
        "server": (OMP + "open.mp-win-x86.zip", "d1b5ea1d09e7de0f144bf0055183e3ceaad5ff8a0a8e791021141e8973f84e03"),
        "sscanf": (SSCANF + "sscanf-2.13.8-win32.zip", "bb50ba3ea8fc2331a6730215d6fc89ba4e81fe82ffea3ff5bbc5dbeccfd32530"),
        "pawnplus": (PAWNPLUS + "PawnPlus.dll", "e37b9273e84780c9f52f8edc5fa43cc34ea0e4c31e934119b29c287d706873c3"),
        "filemanager": (FILEMANAGER + "FileManager_1.5.1_Windows.zip", "49b748935ecc23860e5aa3fcaaa166594ea04d1d9a16238dd1629412ce465623"),
        "crashdetect": (CRASHDETECT + "crashdetect-4.22-win32.zip", "5d472adb747287baa99d143739ddefa6a6940b4e848b8e6b53123049bb11dfad"),
    },
}
PAWNPLUS_INCLUDE = (PAWNPLUS + "PawnPlus.inc", "00a6eaa94f4bd76087f1c41d8bb6711ddb9663fb9b0570aece3c2483434bfc47")

# Includes, pinned by commit: (repository, commit, folder to copy, destination)
SOURCES = (
    ("itsneufox/pp-hooks", "dfe5386e9ad45c19e18d4ac18b1405b24653d355", "", "deps"),
    ("AGraber/y_unique", "81c5fc60eba60643c57ac30488f39a6550cced34", "YSI-Coding/", "deps/YSI-Coding"),
    ("itsneufox/pp-va", "89b0d6fe1b2a2250dd5aaeae80e2b875ed5c26c2", "includes/", "deps"),
    ("oscar-broman/md-sort", "65c72b6685576ee7e5a6102406970c2f9ef04980", "", "md-sort"),
)


def download(path, sha256=None):
    print(f"Downloading {path}")
    with urllib.request.urlopen(f"https://github.com/{path}", timeout=120) as response:
        data = response.read()
    if sha256 and hashlib.sha256(data).hexdigest() != sha256:
        raise SystemExit(f"Unexpected checksum for {path}")
    return data


def unpack(name, data):
    """Return {path: content} of the files in an archive."""
    if name.endswith(".zip"):
        with zipfile.ZipFile(io.BytesIO(data)) as archive:
            return {entry: archive.read(entry) for entry in archive.namelist() if not entry.endswith("/")}
    with tarfile.open(fileobj=io.BytesIO(data)) as archive:
        return {entry.name: archive.extractfile(entry).read() for entry in archive if entry.isfile()}


def write(path, data, executable=False):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    if executable:
        path.chmod(0o755)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("target", type=Path, help="new or empty folder for the server")
    parser.add_argument("--platform", choices=RELEASES, default="windows" if sys.platform == "win32" else "linux")
    args = parser.parse_args()
    target = args.target
    if target.exists() and any(target.iterdir()):
        raise SystemExit(f"{target} is not empty")
    extension = ".dll" if args.platform == "windows" else ".so"

    def release(name):
        path, sha256 = RELEASES[args.platform][name]
        return unpack(path, download(path, sha256))

    for name, data in release("server").items():
        path = name.removeprefix("Server/")
        if path.startswith(("components/", "qawno/include/", "omp-server")) or path in ("qawno/pawncc.exe", "qawno/pawnc.dll"):
            write(target / path, data, path == "omp-server")
    if args.platform == "linux":
        for name, data in release("compiler").items():
            if name.endswith(("/pawncc", "/libpawnc.so")):
                write(target / "qawno" / Path(name).name, data, name.endswith("/pawncc"))
    files = release("sscanf")
    write(target / f"components/sscanf{extension}", files[f"components/sscanf{extension}"])
    write(target / "deps/sscanf2.inc", files["qawno/include/sscanf2.inc"])
    for name, data in release("filemanager").items():
        # Keep the include's own name: it differs between platforms.
        write(target / (f"plugins/FileManager{extension}" if name.endswith(extension) else f"deps/{name}"), data)
    for name, data in release("crashdetect").items():
        if name.endswith(extension):
            write(target / f"plugins/crashdetect{extension}", data)
    write(target / f"plugins/PawnPlus{extension}", download(*RELEASES[args.platform]["pawnplus"]))
    write(target / "deps/PawnPlus.inc", download(*PAWNPLUS_INCLUDE))

    for repository, commit, folder, destination in SOURCES:
        for name, data in unpack(".tar.gz", download(f"{repository}/archive/{commit}.tar.gz")).items():
            path = name.split("/", 1)[1]
            if path.startswith(folder) and path.endswith(".inc"):
                write(target / destination / path.removeprefix(folder), data)
    print(f"Ready: python3 tests/run.py --server-root {target} --include-dir {target / 'deps'} --md-sort {target / 'md-sort'}")


if __name__ == "__main__":
    main()
