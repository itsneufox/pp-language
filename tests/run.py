#!/usr/bin/env python3
"""Run localization regressions in temporary localhost-only open.mp servers."""

import argparse
import json
import os
from pathlib import Path
import shutil
import socket
import subprocess
import sys
import tempfile
import time

LIBRARY = Path(__file__).resolve().parents[1]
WINDOWS = sys.platform == "win32"
EXECUTABLE = ".exe" if WINDOWS else ""
MODULE = ".dll" if WINDOWS else ".so"

FIXTURES = {
    "en_English/tests.txt": "FORMAT %s has %d at %.2f%%.\nPLAIN 100%% ready\nTEMPLATE %s owes %d\nDYNAMIC %S has {1:d} at {2:.2f}%%.\nLONG {0:S}\nNAMED Total: {$env[\"amount\"]:d}\n# end\n",
    "en_English/edge.txt": "IT'S_HERE apostrophe\n  INDENTED indented\n\n  # indented comment\nMALFORMED\nCRLF windows\r\nREMOVED going away\nLAST tail\n",
    "en_English/sub/nested.txt": "KEY before\n",
    "pt_Portuguese/tests.txt": "OTHER Outro\n# end\n",
    "nl_Nederlands/tests.txt": "FORMAT %s heeft %d op %.2f%%.\nGREET Hallo {0:S}, {1:d}!\nPLAIN 100%% klaar\nTITLE Titel 100%%\nBODY Dag %s, %d van 100%%\nGREET_PLAIN Hallo {0:s}, {1:d} {008000}100%%!\nSWAP {1:.2f} {0:s}\nBARE Druk {1} voor %d {12}x\nBARE_PERCENT Druk {1} 100%% ok\nCOLOUR {008000}%d {FFFFFF}ok\nPERCENT {0:d} (100%%)\nOK Goed\nCANCEL Terug\n",
}

# Messages the main suite has to log.
EXPECTED_LOG = (
    "malformed translation row in `languages/en_English/edge.txt` at line 5",
    "pt: `check`:`MISSING` is missing",
    'pt: `check`:`TYPE` uses placeholders "%d", but the default language uses "%s"',
    "pt: `check`:`EXTRA` does not exist in the default language",
    "nl: table `check` is missing (5 identifiers)",
    "rebuild failed; keeping the previous database",
)

# name: (defines for runtime.pwn, needs md-sort)
VARIANTS = {
    "default": ({}, False),
    "on-disk database": ({"LANGUAGE_SQLITE_PERSISTENT_DATA": ""}, False),
    "sorted by name": ({
        "LANGUAGE_SORT_LANGUAGES": "", "LANGUAGE_SORT_BY_NAME": "",
        "TEST_FIRST_LANGUAGE": '"en"', "TEST_LAST_LANGUAGE": '"pt"',
    }, True),
    "sorted by code, descending": ({
        "LANGUAGE_SORT_LANGUAGES": "", "LANGUAGE_SORT_BY_CODE": "", "LANGUAGE_SORT_METHOD": "SORT_DESC",
        "TEST_FIRST_LANGUAGE": '"pt"', "TEST_LAST_LANGUAGE": '"en"',
    }, True),
}


def prepare_server(runtime, server_root, main_script):
    """Link the server files and write the language fixtures and config."""
    for directory in ("components", "plugins", "gamemodes", "filterscripts", "scriptfiles"):
        (runtime / directory).mkdir()
    # Windows only allows symbolic links with special rights.
    link = shutil.copy if WINDOWS else os.symlink
    components = server_root / "components"
    if (components / "LINUX").is_dir():
        sources = [*(components / "LINUX/default").glob("*.so"), components / "LINUX/sscanf.so"]
    else:
        sources = components.glob(f"*{MODULE}")
    for component in sources:
        link(component, runtime / "components" / component.name)
    for plugin in ("crashdetect", "PawnPlus", "FileManager"):
        link(server_root / "plugins" / f"{plugin}{MODULE}", runtime / "plugins" / f"{plugin}{MODULE}")

    for name, content in FIXTURES.items():
        fixture = runtime / "scriptfiles/languages" / name
        fixture.parent.mkdir(parents=True, exist_ok=True)
        fixture.write_bytes(content.encode())

    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as port_probe:
        port_probe.bind(("127.0.0.1", 0))
        port = port_probe.getsockname()[1]
    config = {
        "name": "pp_language isolated tests",
        "announce": False,
        "max_players": 2,
        "max_bots": 1,
        "network": {"bind": "127.0.0.1", "port": port},
        "pawn": {
            "legacy_plugins": ["crashdetect", "PawnPlus", "FileManager"],
            "main_scripts": [main_script],
            "side_scripts": [],
        },
        "rcon": {"enable": False, "password": "isolated-test-only"},
    }
    (runtime / "config.json").write_text(json.dumps(config, indent=2))


def compile_script(source, output, server_root, include_dirs, defines=None):
    """Compile a script, with defines placed before its first line."""
    if defines:
        text = "".join(f"#define {name} {value}\n" for name, value in defines.items()) + source.read_text(encoding="utf-8")
        source = output.with_suffix(".pwn")
        source.write_text(text, encoding="utf-8", newline="\n")
    environment = os.environ.copy()
    environment["LD_LIBRARY_PATH"] = str(server_root / "qawno")
    build = subprocess.run(
        [
            str(server_root / f"qawno/pawncc{EXECUTABLE}"),
            str(source),
            f"-i{LIBRARY / 'includes'}",
            *(f"-i{directory.resolve()}" for directory in include_dirs),
            "-Dgamemodes", "-;+", "-(+", "-d3", "-Z+",
            f"-o{output}",
        ],
        cwd=server_root, env=environment, capture_output=True, text=True, timeout=120,
    )
    if build.returncode or "warning " in build.stdout + build.stderr:
        print(build.stdout + build.stderr)
        raise SystemExit(f"{source.name} failed to compile or produced warnings")


def run_until_result(command, cwd, timeout=60):
    """Run the server and return (exit code, output).

    open.mp sometimes hangs while shutting down, so stop it if it is still running
    5 seconds after the tests printed their result. The exit code is 0 in that case.
    """
    log = Path(cwd) / "server-output.txt"
    with log.open("wb") as output:
        server = subprocess.Popen(command, cwd=cwd, stdin=subprocess.DEVNULL, stdout=output, stderr=subprocess.STDOUT)
        try:
            deadline = time.monotonic() + timeout
            finished = False
            while server.poll() is None and time.monotonic() < deadline:
                if not finished and b"_RESULT failures=" in log.read_bytes():
                    finished = True
                    deadline = time.monotonic() + 5
                time.sleep(0.1)
            stopped = server.poll() is None
        finally:
            if server.poll() is None:
                server.kill()
            server.wait()
    text = log.read_text(encoding="utf-8", errors="replace")
    if stopped and not finished:
        print(text)
        raise SystemExit(f"Test server did not finish within {timeout} seconds")
    return 0 if stopped else server.returncode, text


def run_server(runtime, server_root, name, expected_log=()):
    returncode, output = run_until_result([str(server_root / f"omp-server{EXECUTABLE}")], runtime)
    missing = [message for message in expected_log if message not in output]
    if (
        returncode
        or "PP_LANGUAGE_TEST_RESULT failures=0" not in output
        or "FAIL:" in output
        or "Run time error" in output
        or "[Error]" in output
        or missing
    ):
        print(output)
        for message in missing:
            print(f"Missing from the log: {message}")
        raise SystemExit(f"FAILED: {name}")
    print(f"PASS: {name}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--server-root", type=Path, required=True, help="open.mp installation containing omp-server, qawno, components and plugins")
    parser.add_argument("--include-dir", type=Path, action="append", default=[], help="additional compiler include directory (repeatable)")
    parser.add_argument("--md-sort", type=Path, help="directory containing md-sort.inc; the sorting tests are skipped without it")
    args = parser.parse_args()
    server_root = args.server_root.resolve()

    for name, (defines, needs_sort) in VARIANTS.items():
        if needs_sort and not args.md_sort:
            print(f"SKIP: {name} (--md-sort not given)")
            continue
        includes = args.include_dir + ([args.md_sort] if needs_sort else [])
        with tempfile.TemporaryDirectory(prefix="pp_language-", ignore_cleanup_errors=True) as temporary:
            runtime = Path(temporary)
            prepare_server(runtime, server_root, "language_tests")
            compile_script(LIBRARY / "tests/runtime.pwn", runtime / "gamemodes/language_tests.amx", server_root, includes, defines)
            run_server(runtime, server_root, name, EXPECTED_LOG)

    with tempfile.TemporaryDirectory(prefix="pp_language-", ignore_cleanup_errors=True) as temporary:
        runtime = Path(temporary)
        prepare_server(runtime, server_root, "language_host")
        compile_script(LIBRARY / "tests/filterscript_host.pwn", runtime / "gamemodes/language_host.amx", server_root, args.include_dir)
        compile_script(LIBRARY / "tests/filterscript.pwn", runtime / "filterscripts/language_filterscript.amx", server_root, args.include_dir)
        run_server(runtime, server_root, "filterscript")


if __name__ == "__main__":
    main()
