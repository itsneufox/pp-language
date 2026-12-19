"""Run with pp_kit_tests."""

from pathlib import Path

FILES = {
    "scriptfiles/languages/en_English/tests.txt": "FORMAT %s has %d at %.2f%%.\nPLAIN 100%% ready\nTEMPLATE %s owes %d\nDYNAMIC %S has {1:d} at {2:.2f}%%.\nLONG {0:S}\nNAMED Total: {$env[\"amount\"]:d}\n# end\n",
    "scriptfiles/languages/en_English/edge.txt": "IT'S_HERE apostrophe\n  INDENTED indented\n\n  # indented comment\nMALFORMED\nCRLF windows\r\nREMOVED going away\nLAST tail\n",
    "scriptfiles/languages/en_English/sub/nested.txt": "KEY before\n",
    "scriptfiles/languages/pt_Portuguese/tests.txt": "OTHER Outro\n# end\n",
    "scriptfiles/languages/nl_Nederlands/tests.txt": "FORMAT %s heeft %d op %.2f%%.\nGREET Hallo {0:S}, {1:d}!\nPLAIN 100%% klaar\nTITLE Titel 100%%\nBODY Dag %s, %d van 100%%\nGREET_PLAIN Hallo {0:s}, {1:d} {008000}100%%!\nSWAP {1:.2f} {0:s}\nBARE Druk {1} voor %d {12}x\nBARE_PERCENT Druk {1} 100%% ok\nCOLOUR {008000}%d {FFFFFF}ok\nPERCENT {0:d} (100%%)\nOK Goed\nCANCEL Terug\n",
}

# Messages that must be in the log.
EXPECTED_LOG = (
    ("malformed translation row in `languages/en_English/edge.txt` at line 5", 2),
    "pt: `check`:`MISSING` is missing",
    'pt: `check`:`TYPE` uses placeholders "%d", but the default language uses "%s"',
    "pt: `check`:`EXTRA` does not exist in the default language",
    "nl: table `check` is missing (5 identifiers)",
    "rebuild failed; keeping the previous database",
)

# name: defines for runtime.pwn
VARIANTS = {
    "default": {},
    "on-disk database": {"LANGUAGE_SQLITE_PERSISTENT_DATA": ""},
    "sorted by name": {
        "LANGUAGE_SORT_LANGUAGES": "", "LANGUAGE_SORT_BY_NAME": "",
        "TEST_FIRST_LANGUAGE": '"en"', "TEST_LAST_LANGUAGE": '"pt"',
    },
    "sorted by code, descending": {
        "LANGUAGE_SORT_LANGUAGES": "", "LANGUAGE_SORT_BY_CODE": "", "LANGUAGE_SORT_METHOD": "SORT_DESC",
        "TEST_FIRST_LANGUAGE": '"pt"', "TEST_LAST_LANGUAGE": '"en"',
    },
}


def tests(run):
    needs = {"plugins": ("crashdetect", "PawnPlus", "FileManager"), "components": ("sscanf",), "files": FILES}
    code = Path(__file__).with_name("runtime.pwn").read_text(encoding="utf-8")
    for name, defines in VARIANTS.items():
        # The compiler's own options can't define texts.
        lines = "".join(f"#define {define} {value}\n" for define, value in defines.items())
        run(name, "runtime", source=lines + code, expected=EXPECTED_LOG, **needs)
    run("filterscript", "filterscript_host", filterscripts=["filterscript"], autoload=False, **needs)
