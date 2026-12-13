# Changelog

## v3.0.0 - 2026/12/13

* Breaking
    * Renamed to pp_language. The include files are now `pp_language.inc` and `pp_language_colours.inc`: use `#include <pp_language>`
    * Requires [pp_hooks](https://github.com/itsneufox/pp_hooks) v2.0.0, [pp_va](https://github.com/itsneufox/pp_va) v2.0.0 and [pp_unique](https://github.com/itsneufox/pp_unique). y_unique is no longer needed

* Fixes
    * Player_HasSelectedLanguage() gave a run time error for invalid player ids

* Misc
    * Add `tests/setup.py`, which builds a test server from public downloads
    * Run the tests on Linux and Windows before every release

## v2.3.1 - 2026/12/13

* Fixes
    * Player_HasSelectedLanguage() returned false in scripts loaded after the player selected a language
    * Compile warning when using LANGUAGE_SQLITE_PERSISTENT_DATA
    * Accept the file names used by the original pp-hooks (`pp-hooks.inc`) and the Linux release of FileManager (`filemanager.inc`)

* Misc
    * Use [pp-hooks](https://github.com/itsneufox/pp-hooks) instead of the original pawn-plus-hooks
    * Test filterscripts, sorted languages and the on-disk database
    * Use the changelog as release notes

## v2.3.0 - 2026/12/13

* Features
    * All functions now accept both `%d` and PawnPlus `{0:d}` placeholders; the right formatter is picked per translation

* Fixes
    * Language_Get() and Player_Language_Get() without arguments no longer turn `%%` into `%` in translations with `{0:d}` placeholders, which made a following str_format() fail

## v2.2.0 - 2026/12/13

* Features
    * Language_Check() (log missing identifiers and mismatched placeholders between languages)
    * OnPlayerLanguageChange() (called whenever a player's language changes)
    * ShowPlayerLanguageDialog()
    * SendClientLanguageStringToAll() (send a message to everyone using PawnPlus formatting)

## v2.1.0 - 2026/12/13

* Features
    * SendClientLanguageString() (send a message using PawnPlus formatting)

* Fixes
    * Build replacement language databases before switching away from the active database
    * Remove entries deleted from files during single-table reloads
    * Refresh the default language after a successful full rebuild
    * Move connected players to the default language if a rebuild removes their selected language
    * Handle failed translation lookup queries without using an invalid result handle
    * Ignore unused language slots when looking up a language code or name, and guard bulk message helpers against invalid language IDs
    * Escape apostrophes in translation identifiers before inserting them into SQLite
    * Log malformed and overlong translation rows with their file and line number
    * Avoid caching missing translation lookups
    * Strip the line ending from the last row of a file

* Misc
    * Make the example gamemode use SendClientLanguageMessage(); move PawnPlus formatting to its own example
    * Add regression tests for loading, reloading, failed rebuilds, removed languages and player messages

## v2.0.0 - 2026/09/14

Based on omp_language v1.07. pp-language now uses its own semantic versioning.

* Features
    * Language_GetString(), Player_Language_GetString() (PawnPlus strings and positional formatting)
    * Language_FormatMap() (named values from a PawnPlus map)
    * Language_Template(), Language_ClearCache(), Language_CacheSize()
    * Cache language templates; clear cache when rebuilding and clean up on script exit

* Fixes
    * N/A

* Misc
    * Rename the fork to pp-language
    * Replace YSI hooks with pp-hooks and standalone y_unique for automatic hook names
    * Use plain open.mp dialogs and pp-va for variadic formatting
    * Update examples and dependency installation instructions

## v1.07 - 2026/08/03
* Features
    * LanguageDB_BuildSingleTable() #36
* Fixes
    * Repeated colours sometimes not being converted #38
    * YSI inclusion order #43
    * Possible OOB/string overflow when replacing colours #37
    * Possible colour mismatch #40
* Misc
    * If one file has multiple identifiers with the same name, last one is now used instead of the first one ...
    * ... (This is a by-effect of #36 , ON CONFLICT DO UPDATE now used in INSERT query)

## v1.06 - 2026/02/20
* Features
    * Sync player language between multiple scripts #28
    * Player_HasSelectedLanguage() #25

* Fixes
    * OnDialogResponse not being hooked when y_hooks is enabled but y_dialog/y_inline isn't #31
    * Seperate dialog ID for filterscripts #30
    * Dumb typo (FITERSCRIPT -> FILTERSCRIPT)

* Misc
    * Prevent compiling if compiler is not version 3.10.11 #26 #27
    * OnPlayerSelectLanguage() now has response parameter (see documentation README) #25
    * Selected player language resets when player leaves the server
    * OnPlayerSelectedLanguage() -> OnPlayerSelectLanguage() (mixed those up in docs/code)

## v1.05 - 2025/03/27
* Features
    * Allow sorting languages (see gamemode compile option: LANGUAGE_SORT_LANGUAGES) #22
    * PlayerTextDrawLanguageString(), TextDrawLanguageStringForPlayer(), CreatePlayerLanguageTextDraw() #21 (by @itsneufox)
    * SendPlayerLanguageMessageToAll(), SendPlayerLanguageMessageToPlayer() #18
    * CreatePlayer3DLanguageTextLabel(), UpdatePlayer3DLanguageTextLabelText() #18

* Fixes
    * Unreachable code warning in On[FilterScript|GameMode]Init() when not using YSI #22
    * OnPlayerSelectedLanguage() not being called if there's just one available language

* Misc
    * Query db for each language instead of for each player in 'to all' functions #22

## v1.04 - 2025/03/22
* Features
    * N/A

* Fixes
    * Wrong variable name #19 (happened in a silent patch - shame on me!)
    * Tag mismatch warning #17 (by @NebulaGB)

* Misc
    * N/A

## v1.03 - 2025/01/04
* Features
    * Prints a warning if language content length exceeds LANGUAGE_MAX_CONTENT_LENGTH #8
    * GameLanguageTextForPlayer() + GameLanguageTextForAll() #9

* Fixes
    * Possibility of having incorrect table names #7

* Misc
    * N/A

## v1.02 - 2024/11/05
* Features
    * N/A

* Fixes
    * N/A

* Misc
    * Allows excluding YSI explicitly and partially (see gamemode compile options: LANGUAGE_NO_YSI[_\*]) #5

## v1.01 - 2024/08/27
* Features
    * N/A

* Fixes
    * Missing characters when using language files using LF #1

* Misc
    * For convenience, add include version on top of include file #2

## v1.00 - 2024/07/08
Initial release
