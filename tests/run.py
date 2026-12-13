#!/usr/bin/env python3
"""Run localization regressions in a temporary localhost-only open.mp server."""

import argparse
import json
import os
from pathlib import Path
import socket
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--server-root", type=Path, required=True, help="open.mp installation containing omp-server, qawno, components and plugins")
    parser.add_argument("--include-dir", type=Path, action="append", default=[], help="additional compiler include directory (repeatable)")
    args = parser.parse_args()
    repo = args.server_root.resolve()
    library = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="lwd-pp-hooks-") as temporary:
        runtime = Path(temporary)
        for directory in ("components", "plugins", "gamemodes", "scriptfiles"):
            (runtime / directory).mkdir()
        for component in (repo / "components/LINUX/default").glob("*.so"):
            (runtime / "components" / component.name).symlink_to(component)
        (runtime / "components/sscanf.so").symlink_to(repo / "components/LINUX/sscanf.so")
        for plugin in ("crashdetect", "PawnPlus", "FileManager"):
            (runtime / "plugins" / f"{plugin}.so").symlink_to(repo / "plugins" / f"{plugin}.so")

        fixtures = {
            "en_English/tests.txt": "FORMAT %s has %d at %.2f%%.\nPLAIN 100%% ready\nTEMPLATE %s owes %d\nDYNAMIC %S has {1:d} at {2:.2f}%%.\nLONG {0:S}\nNAMED Total: {$env[\"amount\"]:d}\n# end\n",
            "en_English/edge.txt": "IT'S_HERE apostrophe\n  INDENTED indented\n\n  # indented comment\nMALFORMED\nCRLF windows\r\nREMOVED going away\nLAST tail\n",
            "en_English/sub/nested.txt": "KEY before\n",
            "pt_Portuguese/tests.txt": "OTHER Outro\n# end\n",
            "nl_Nederlands/tests.txt": "FORMAT %s heeft %d op %.2f%%.\nGREET Hallo {0:S}, {1:d}!\nPLAIN 100%% klaar\nTITLE Titel 100%%\nBODY Dag %s, %d van 100%%\nGREET_PLAIN Hallo {0:s}, {1:d} {008000}100%%!\nSWAP {1:.2f} {0:s}\nBARE Druk {1} voor %d {12}x\nBARE_PERCENT Druk {1} 100%% ok\nCOLOUR {008000}%d {FFFFFF}ok\nPERCENT {0:d} (100%%)\nOK Goed\nCANCEL Terug\n",
        }
        for name, content in fixtures.items():
            fixture = runtime / "scriptfiles/languages" / name
            fixture.parent.mkdir(parents=True, exist_ok=True)
            fixture.write_bytes(content.encode())

        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as port_probe:
            port_probe.bind(("127.0.0.1", 0))
            port = port_probe.getsockname()[1]
        config = {
            "name": "LWD isolated pp-hooks tests",
            "announce": False,
            "max_players": 2,
            "max_bots": 1,
            "network": {"bind": "127.0.0.1", "port": port},
            "pawn": {
                "legacy_plugins": ["crashdetect", "PawnPlus", "FileManager"],
                "main_scripts": ["pp_hooks_runtime"],
                "side_scripts": [],
            },
            "rcon": {"enable": False, "password": "isolated-test-only"},
        }
        (runtime / "config.json").write_text(json.dumps(config, indent=2))
        environment = os.environ.copy()
        environment["LD_LIBRARY_PATH"] = str(repo / "qawno")
        build = subprocess.run(
            [
                str(repo / "qawno/pawncc"),
                str(library / "tests/runtime.pwn"),
                f"-i{library / 'includes'}",
                *(f"-i{directory.resolve()}" for directory in args.include_dir),
                "-Dgamemodes", "-;+", "-(+", "-d3", "-Z+",
                f"-o{runtime / 'gamemodes/pp_hooks_runtime.amx'}",
            ],
            cwd=repo, env=environment, capture_output=True, text=True, timeout=60,
        )
        print(build.stdout + build.stderr, end="")
        if build.returncode or "warning " in build.stdout + build.stderr:
            raise SystemExit("Fixture compilation failed or produced warnings")
        try:
            run = subprocess.run(
                [str(repo / "omp-server")], cwd=runtime,
                capture_output=True, text=True, timeout=30,
            )
        except subprocess.TimeoutExpired as error:
            print(error.stdout or "")
            print(error.stderr or "")
            raise SystemExit("Test server did not finish within 30 seconds") from error
        output = run.stdout + run.stderr
        if (
            run.returncode
            or "PP_LANGUAGE_TEST_RESULT failures=0" not in output
            or "FAIL:" in output
            or "Run time error" in output
            or "[Error]" in output
            or "malformed translation row in `languages/en_English/edge.txt` at line 5" not in output
            or "pt: `check`:`MISSING` is missing" not in output
            or 'pt: `check`:`TYPE` uses placeholders "%d", but the default language uses "%s"' not in output
            or "pt: `check`:`EXTRA` does not exist in the default language" not in output
            or "nl: table `check` is missing (5 identifiers)" not in output
            or "rebuild failed; keeping the previous database" not in output
        ):
            print(output)
            raise SystemExit("Runtime regression tests failed")
        print("PASS: legacy and dynamic formatting, named maps, fallback, reloads, language check, failed rebuilds, removed languages, player messages, both placeholder styles, dialogs, change callback, and string ownership")


if __name__ == "__main__":
    main()
