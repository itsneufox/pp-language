#pragma dynamic 16384
#include <pp_language>

new failures;
new String:retained;

stock Check(bool:condition, const description[])
{
    if (!condition)
    {
        failures++;
        printf("FAIL: %s", description);
    }
}

stock CheckFormat(const expected[], const template[], OPEN_MP_TAGS:...)
{
    new output[128];
    PP_Format(output, sizeof(output), template, 2);
    Check(!strcmp(output, expected), output);
}

stock ArrayFormat(const template[], OPEN_MP_TAGS:...)
{
    new output[128];
    PP_Format(output, sizeof(output), template, 1);
    return output;
}

stock ForwardFormat(const template[], first)
{
    new output[128];
    PP_Format(output, sizeof(output), template, first, 2);
    return output;
}

stock CheckForward(const expected[], const template[], OPEN_MP_TAGS:...)
{
    Check(!strcmp(ForwardFormat(template, 2), expected), "nested caller formatting");
}


new sent_count, sent_playerid, sent_colour, sent_text[256];

forward CaptureClientMessage(playerid, colour, const text[]);
public CaptureClientMessage(playerid, colour, const text[])
{
    sent_count++;
    sent_playerid = playerid;
    sent_colour = colour;
    format(sent_text, sizeof(sent_text), "%s", text);
    return 1;
}

forward CaptureFormattedClientMessage(playerid, colour, const template[], const text[]);
public CaptureFormattedClientMessage(playerid, colour, const template[], const text[])
{
    Check(!strcmp(template, "%s"), "dynamic message is not reused as a format string");
    return CaptureClientMessage(playerid, colour, text);
}

new change_count, change_language[3];

public OnPlayerLanguageChange(playerid)
{
    change_count++;
    format(change_language, sizeof(change_language), "%s", Player_GetLanguage(playerid));
    return 1;
}

new dialog_seen[5][64], dialog_id, dialog_style;

forward CaptureGameText(playerid, const text[], time, style);
public CaptureGameText(playerid, const text[], time, style)
{
    Check(time == 3000 && style == 4, "game text is passed on unchanged");
    return CaptureClientMessage(playerid, 0, text);
}

forward CaptureTextDraw(textid, playerid, const text[]);
public CaptureTextDraw(textid, playerid, const text[])
{
    Check(textid == 12, "textdraw is passed on unchanged");
    return CaptureClientMessage(playerid, 0, text);
}

stock TestPositions(const playerid)
{
    new name[] = "Alice", text[128];

    new PlayerText:textdraw = CreatePlayerLanguageTextDraw(playerid, 10.0, 20.0, "tests", "GREET_PLAIN", name, 1);
    PlayerTextDrawGetString(playerid, textdraw, text);
    CheckText(text, "Hallo Alice, 1 {008000}100%!", "create player textdraw");
    PlayerTextDrawLanguageString(playerid, textdraw, "tests", "GREET_PLAIN", name, 2);
    PlayerTextDrawGetString(playerid, textdraw, text);
    CheckText(text, "Hallo Alice, 2 {008000}100%!", "update player textdraw");
    PlayerTextDrawLanguageString(playerid, textdraw, "tests", "PLAIN");
    PlayerTextDrawGetString(playerid, textdraw, text);
    CheckText(text, "100% klaar", "percent sign survives the textdraw native");
    PlayerTextDrawLanguageString(playerid, textdraw, "tests", "GREET_PLAIN", "%s%d", 2);
    PlayerTextDrawGetString(playerid, textdraw, text);
    CheckText(text, "Hallo %s%d, 2 {008000}100%!", "argument is not used as a format string");
    PlayerTextDrawDestroy(playerid, textdraw);

    new PlayerText3D:label = CreatePlayer3DLanguageTextLabel(playerid, "tests", "GREET_PLAIN", -1, 1.0, 2.0, 3.0, 10.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, false, name, 3);
    GetPlayer3DTextLabelText(playerid, label, text);
    CheckText(text, "Hallo Alice, 3 {008000}100%!", "create 3D label");
    UpdatePlayer3DLanguageTextLabelText(playerid, label, -1, "tests", "GREET_PLAIN", name, 4);
    GetPlayer3DTextLabelText(playerid, label, text);
    CheckText(text, "Hallo Alice, 4 {008000}100%!", "update 3D label");
    DeletePlayer3DTextLabel(playerid, label);

    new NativeHook:nativeHook = pawn_add_hook("TextDrawSetStringForPlayer", "iis", "CaptureTextDraw");
    TextDrawLanguageStringForPlayer(playerid, Text:12, "tests", "GREET_PLAIN", name, 5);
    CheckText(sent_text, "Hallo Alice, 5 {008000}100%!", "global textdraw for a player");
    pawn_remove_hook(nativeHook);

    Check(!GameLanguageTextForPlayer(INVALID_PLAYER_ID, "tests", "PLAIN", 3000, 4), "game text for a disconnected player fails");
    nativeHook = pawn_add_hook("GameTextForPlayer", "isii", "CaptureGameText");
    Check(GameLanguageTextForPlayer(playerid, "tests", "GREET_PLAIN", 3000, 4, name, 6), "game text reports success");
    CheckText(sent_text, "Hallo Alice, 6 {008000}100%!", "game text");
    sent_count = 0;
    GameLanguageTextForAll("tests", "GREET_PLAIN", 3000, 4, name, 7);
    Check(sent_count == 1, "game text for all reaches the player once");
    CheckText(sent_text, "Hallo Alice, 7 {008000}100%!", "game text for all");
    pawn_remove_hook(nativeHook);

    Check(!ShowPlayerLanguageDialog(INVALID_PLAYER_ID, 7, DIALOG_STYLE_MSGBOX, "tests", "TITLE", "GREET_PLAIN", "OK", "", name, 8), "positional dialog for a disconnected player fails");
    nativeHook = pawn_add_hook("ShowPlayerDialog", "iiisssss", "CaptureDialog");
    Check(ShowPlayerLanguageDialog(playerid, 9, DIALOG_STYLE_LIST, "tests", "TITLE", "GREET_PLAIN", "OK", "CANCEL", name, 8), "positional dialog reports success");
    Check(dialog_id == 9 && dialog_style == _:DIALOG_STYLE_LIST, "positional dialog ID and style");
    CheckText(dialog_seen[0], "Titel 100%", "positional dialog title");
    CheckText(dialog_seen[1], "%s", "positional dialog body is not reused as a format string");
    CheckText(dialog_seen[2], "Goed", "positional dialog first button");
    CheckText(dialog_seen[3], "Terug", "positional dialog second button");
    CheckText(dialog_seen[4], "Hallo Alice, 8 {008000}100%!", "positional dialog body");
    ShowPlayerLanguageDialog(playerid, 9, DIALOG_STYLE_MSGBOX, "tests", "TITLE", "GREET_PLAIN", "OK", "", name, 8);
    CheckText(dialog_seen[3], "", "positional dialog second button can be left out");
    pawn_remove_hook(nativeHook);
}

forward CaptureDialog(playerid, dialogid, style, const title[], const body[], const button1[], const button2[], const text[]);
public CaptureDialog(playerid, dialogid, style, const title[], const body[], const button1[], const button2[], const text[])
{
    dialog_id = dialogid;
    dialog_style = style;
    format(dialog_seen[0], 64, "%s", title);
    format(dialog_seen[1], 64, "%s", body);
    format(dialog_seen[2], 64, "%s", button1);
    format(dialog_seen[3], 64, "%s", button2);
    format(dialog_seen[4], 64, "%s", text);
    return 1;
}

stock WriteFile(const path[], const content[])
{
    new File:handle = fopen(path, io_write);
    if (!handle)
    {
        Check(false, path);
        return;
    }
    fwrite(handle, content);
    fclose(handle);
}

stock CheckText(const actual[], const expected[], const description[])
{
    // strcmp() treats an empty string as a match on some versions, so compare lengths too.
    new bool:same = strlen(actual) == strlen(expected) && !strcmp(actual, expected);
    Check(same, description);
    if (!same) printf("    expected \"%s\", got \"%s\"", expected, actual);
}

stock TestCheck()
{
    // Writes its own table, so the other fixtures only add a fixed amount of problems.
    new const before = Language_Check();
    WriteFile("languages/en_English/check.txt", "SAME %s has %d, 100%%\nORDER {0:S} {1:d} {008000}\nMISSING text\nTYPE %s\nLOST %d left\n");
    WriteFile("languages/pt_Portuguese/check.txt", "SAME %s tem %i, 100%% ou 50% de\nORDER {1:d} {0:S}\nTYPE %d\nLOST nada\nEXTRA texto\n");
    LanguageDB_BuildSingleTable("check.txt");
    // pt: MISSING, TYPE, LOST and EXTRA. nl: the whole table, 5 identifiers.
    new const found = Language_Check() - before;
    Check(found == 9, "language check finds every problem and nothing else");
    if (found != 9) printf("    expected 9, got %d", found);
    fremove("languages/en_English/check.txt");
    fremove("languages/pt_Portuguese/check.txt");
    LanguageDB_BuildSingleTable("check.txt");
    Check(Language_Check() == before, "language check is clean again");
}

stock TestLoading()
{
    #if LANGUAGE_SORT_LANGUAGES
        Check(Language_GetIDFromData(TEST_FIRST_LANGUAGE) == 0, "first language after sorting");
        Check(Language_GetIDFromData(TEST_LAST_LANGUAGE) == 2, "last language after sorting");
    #endif
    #if LANGUAGE_SQLITE_PERSISTENT_DATA
        Check(bool:fexist(LANGUAGE_SQLITE_PERSISTENT_FILE), "database is stored on disk");
    #endif
    CheckText(Language_Get("en", "edge", "IT'S_HERE"), "apostrophe", "identifier containing an apostrophe");
    CheckText(Language_Get("en", "edge", "INDENTED"), "indented", "indented row");
    CheckText(Language_Get("en", "edge", "CRLF"), "windows", "CRLF line ending is stripped");
    CheckText(Language_Get("en", "edge", "LAST"), "tail", "line ending on the last row is stripped");
    Check(Language_GetIDFromData("xx") == LANGUAGE_INVALID_ID, "unknown language has no ID");
    Check(Language_GetIDFromData("") == LANGUAGE_INVALID_ID, "empty language has no ID");
    CheckText(Language_Get("xx", "edge", "LAST"), "tail", "unknown language falls back to the default");

    CheckText(Language_Get("nl", "tests", "GREET_PLAIN", "Alice", 3), "Hallo Alice, 3 {008000}100%!", "Language_Get accepts PawnPlus placeholders");
    CheckText(Language_Get("nl", "tests", "SWAP", "a", 1.5), "1.50 a", "PawnPlus placeholders can be reordered");
    CheckText(Language_Get("nl", "tests", "BARE", 5), "Druk {1} voor 5 {12}x", "a number in braces is plain text");
    CheckText(Language_Get("nl", "tests", "BARE_PERCENT"), "Druk {1} 100% ok", "a number in braces does not keep escaped percent signs");
    CheckText(Language_Get("nl", "tests", "COLOUR", 5), "{008000}5 {FFFFFF}ok", "colours are not placeholders");
    CheckText(Language_Get("nl", "tests", "GREET_PLAIN"), "Hallo {0:s}, {1:d} {008000}100%%!", "PawnPlus template without arguments stays untouched");
    new String:formatted = str_format(Language_Get("nl", "tests", "PERCENT"), 42), percent[32];
    str_get(formatted, percent);
    str_delete(formatted);
    CheckText(percent, "42 (100%)", "str_format accepts an untouched PawnPlus template");

    new count = Language_CacheSize();
    CheckText(Language_Get("en", "edge", "NOPE"), "[en]edge:NOPE", "missing identifier returns its marker");
    CheckText(Language_Get("en", "no_such_table", "NOPE"), "[en]no_such_table:NOPE", "missing table returns its marker");
    Check(Language_CacheSize() == count, "missing translations are not cached");
}

stock TestSingleTableReload()
{
    CheckText(Language_Get("en", "edge", "REMOVED"), "going away", "entry exists before reload");
    WriteFile("languages/en_English/edge.txt", "LAST changed\n");
    LanguageDB_BuildSingleTable("edge.txt");
    CheckText(Language_Get("en", "edge", "LAST"), "changed", "public single-table reload without a sub-directory");
    CheckText(Language_Get("en", "edge", "REMOVED"), "[en]edge:REMOVED", "entry deleted from the file is removed");

    CheckText(Language_Get("en", "sub-nested", "KEY"), "before", "sub-directory table");
    WriteFile("languages/en_English/sub/nested.txt", "KEY after\n");
    LanguageDB_BuildSingleTable("nested.txt", "sub");
    CheckText(Language_Get("en", "sub-nested", "KEY"), "after", "public single-table reload with a sub-directory");
}

stock TestFailedRebuild()
{
    // A backtick ends the quoted table name early, so SQLite rejects this file.
    WriteFile("languages/en_English/bad`name.txt", "KEY value\n");
    WriteFile("languages/en_English/edge.txt", "LAST not published\n");
    Check(!LanguageDB_Build(), "broken file fails the full rebuild");
    CheckText(Language_Get("en", "edge", "LAST"), "changed", "failed full rebuild keeps the previous translations");
    Check(Language_Count() == 3, "failed full rebuild keeps the languages");

    LanguageDB_BuildSingleTable("bad`name.txt");
    fremove("languages/en_English/bad`name.txt");
    LanguageDB_BuildSingleTable("edge.txt");
    CheckText(Language_Get("en", "edge", "LAST"), "not published", "failed single-table reload does not block the next one");
    Check(LanguageDB_Build(), "full rebuild recovers once the broken file is gone");
    CheckText(Language_Get("en", "edge", "LAST"), "not published", "full rebuild serves the new database");
}

stock TestPlayers()
{
    new playerid = NPC_Create("LanguageTest");
    Check(bool:IsPlayerConnected(playerid), "test player connected");

    Check(!SendClientLanguageString(INVALID_PLAYER_ID, -1, "tests", "PLAIN"), "dynamic message to a disconnected player fails");

    CheckText(Player_GetLanguage(playerid), "en", "player starts with the default language");
    Check(!Player_SetLanguage(playerid, "xx"), "unknown language is refused");
    Check(Player_SetLanguage(playerid, "en"), "default language can be set");
    Check(change_count == 0, "no change callback when the language stays the same");
    Check(Player_SetLanguage(playerid, "nl"), "player language can be set");
    Check(change_count == 1, "change callback is called once");
    CheckText(change_language, "nl", "change callback sees the new language");

    Check(!ShowPlayerLanguageDialog(INVALID_PLAYER_ID, 7, DIALOG_STYLE_MSGBOX, "tests", "TITLE", "BODY", "OK"), "dialog for a disconnected player fails");
    new NativeHook:dialogHook = pawn_add_hook("ShowPlayerDialog", "iiisssss", "CaptureDialog");
    Check(ShowPlayerLanguageDialog(playerid, 7, DIALOG_STYLE_LIST, "tests", "TITLE", "BODY", "OK", "CANCEL", "Alice", 42), "dialog reports success");
    Check(dialog_id == 7 && dialog_style == _:DIALOG_STYLE_LIST, "dialog ID and style");
    CheckText(dialog_seen[0], "Titel 100%", "dialog title");
    CheckText(dialog_seen[1], "%s", "dialog body is not reused as a format string");
    CheckText(dialog_seen[2], "Goed", "first dialog button");
    CheckText(dialog_seen[3], "Terug", "second dialog button");
    CheckText(dialog_seen[4], "Dag Alice, 42 van 100%", "dialog body with arguments");
    ShowPlayerLanguageDialog(playerid, 7, DIALOG_STYLE_MSGBOX, "tests", "TITLE", "BODY", "OK");
    CheckText(dialog_seen[3], "", "second dialog button can be left out");
    pawn_remove_hook(dialogHook);
    TestPositions(playerid);
    sent_count = 0;

    new NativeHook:messageHook = pawn_add_hook("SendClientMessage", "iiss", "CaptureFormattedClientMessage");
    new String:name = str_new("Alice");
    Check(SendClientLanguageString(playerid, 0x11223344, "tests", "GREET", name, 42), "dynamic message reports success");
    Check(sent_count == 1 && sent_playerid == playerid && sent_colour == 0x11223344, "dynamic message target and colour");
    CheckText(sent_text, "Hallo Alice, 42!", "dynamic message uses the player's language and PawnPlus formatting");
    Check(str_valid(name), "dynamic message leaves the caller's string alone");
    str_delete(name);
    SendClientLanguageString(playerid, -1, "tests", "PLAIN");
    CheckText(sent_text, "100% klaar", "dynamic message without arguments");
    sent_count = 0;
    name = str_new("Bob");
    SendClientLanguageStringToAll(0x55667788, "tests", "GREET", name, 7);
    Check(sent_count == 1 && sent_colour == 0x55667788, "dynamic message to all reaches the player once");
    CheckText(sent_text, "Hallo Bob, 7!", "dynamic message to all uses each player's language");
    str_delete(name);
    pawn_remove_hook(messageHook);

    messageHook = pawn_add_hook("SendClientMessage", "iis", "CaptureClientMessage");
    SendClientLanguageMessage(playerid, -1, "tests", "GREET_PLAIN", "Alice", 42);
    CheckText(sent_text, "Hallo Alice, 42 {008000}100%!", "plain message accepts PawnPlus placeholders");
    sent_count = 0;
    SendClientLanguageMessageToAll(-1, "tests", "GREET_PLAIN", "Bob", 7);
    Check(sent_count == 1, "plain message to all with PawnPlus placeholders reaches the player once");
    CheckText(sent_text, "Hallo Bob, 7 {008000}100%!", "plain message to all accepts PawnPlus placeholders");
    sent_count = 0;
    SendClientLanguageMessage(playerid, -1, "tests", "FORMAT", "Alice", 42, 1.25);
    CheckText(sent_text, "Alice heeft 42 op 1.25%.", "plain message uses the player's language");

    // Remove the player's language while they are using it.
    fremove("languages/nl_Nederlands/tests.txt");
    Check(bool:dir_delete("scriptfiles/languages/nl_Nederlands"), "remove a language directory");
    Check(LanguageDB_Build(), "rebuild without the removed language");
    Check(Language_Count() == 2 && !Language_Exists("nl"), "removed language is gone");
    CheckText(Player_GetLanguage(playerid), "en", "player moves to the default language");
    Check(change_count == 2, "change callback is called when a language is removed");
    CheckText(change_language, "en", "change callback sees the default language");
    sent_count = 0;
    SendClientLanguageMessageToAll(-1, "edge", "LAST");
    Check(sent_count == 1, "message to all reaches the player once");
    CheckText(sent_text, "not published", "message to all after a language was removed");
    pawn_remove_hook(messageHook);

    NPC_Destroy(playerid);
}

stock TestDefaultLanguage()
{
    fremove("languages/en_English/tests.txt");
    fremove("languages/en_English/edge.txt");
    fremove("languages/en_English/sub/nested.txt");
    dir_delete("scriptfiles/languages/en_English/sub");
    Check(bool:dir_delete("scriptfiles/languages/en_English"), "remove the default language directory");
    Check(LanguageDB_Build(), "rebuild without the default language");
    CheckText(Language_Default(), "pt", "default moves to an available language");
    dir_create("scriptfiles/languages/en_English");
    WriteFile("languages/en_English/tests.txt", "FORMAT back\n");
    Check(LanguageDB_Build(), "rebuild after restoring the default language");
    CheckText(Language_Default(), "en", "default returns once it is available again");
}

new unique_hook_sequence;

#include <pp_hooks>
hook UniqueHookTest(value)
{
    unique_hook_sequence = value;
    return 0;
}

#include <pp_hooks>
hook ret UniqueHookTest(&ret, value)
{
    unique_hook_sequence += value;
    ret = 31;
    return 1;
}

#include <pp_hooks>
hook UniqueHookTest(value)
{
    unique_hook_sequence += 100 * value;
    return 0;
}

#if !defined PP_VA_DISABLE_SPREAD
stock string:SpreadTranslation(const language[], const table[], const identifier[], OPEN_MP_TAGS:...)
{
    return Language_Get(language, table, identifier, ___(3));
}
#endif

main() {}

public OnGameModeInit()
{
    Check(pawn_call_public("UniqueHookTest", "i", 7) == 31 && unique_hook_sequence == 14, "automatic unique names preserve mixed hook order and stopping");
    #if !defined PP_VA_DISABLE_SPREAD
        Check(!strcmp(SpreadTranslation("en", "tests", "FORMAT", "Alice", 42, 1.25), "Alice has 42 at 1.25%."), "spread into array-returning language API");
        Check(!strcmp(SpreadTranslation("en", "tests", "PLAIN"), "100% ready"), "empty spread into language API");
    #endif
    CheckFormat("hello", "hello");
    CheckFormat("name=Alice n=42 f=1.25 %", "name=%s n=%d f=%.2f %%", "Alice", 42, 1.25);
    Check(!strcmp(ArrayFormat("%s:%d", "nested", 7), "nested:7"), "array-return variadic formatting");
    CheckFormat("%d remains a template", "%d remains a template");
    CheckForward("Alice has 42", "%s has %d", "Alice", 42);
    Check(!strcmp(Language_Get("en", "tests", "FORMAT", "Alice", 42, 1.25), "Alice has 42 at 1.25%."), "localized variadic formatting");
    Check(!strcmp(Player_Language_Get(INVALID_PLAYER_ID, "tests", "FORMAT", "Bob", 7, 2.5), "Bob has 7 at 2.50%."), "player localization forwarding");
    Check(!strcmp(Language_Get("pt", "tests", "FORMAT", "Alice", 42, 1.25), "Alice has 42 at 1.25%."), "missing translation falls back");
    Check(!strcmp(Language_Get("en", "tests", "PLAIN"), "100% ready"), "escaped percent without arguments");
    new template_result[LANGUAGE_MAX_CONTENT_LENGTH];
    format(template_result, sizeof(template_result), "%s", Language_Get("en", "tests", "TEMPLATE"));
    Check(!strcmp(template_result, "%s owes %d"), "localized template remains unformatted");

    new String:dynamic_name = str_new("Alice");
    new String:dynamic_text = Language_GetString("en", "tests", "DYNAMIC", dynamic_name, 42, 1.25);
    new dynamic_output[128];
    str_get(dynamic_text, dynamic_output);
    Check(!strcmp(dynamic_output, "Alice has 42 at 1.25%."), "PawnPlus dynamic string and positional formatting");
    str_delete(dynamic_text);
    str_delete(dynamic_name);
    dynamic_text = Player_Language_GetString(INVALID_PLAYER_ID, "tests", "FORMAT", "Bob", 7, 2.5);
    str_get(dynamic_text, dynamic_output);
    Check(!strcmp(dynamic_output, "Bob has 7 at 2.50%."), "PawnPlus player formatting fallback");
    str_delete(dynamic_text);
    new Map:values = map_new();
    map_str_add(values, "amount", 42);
    dynamic_text = Language_FormatMap("en", "tests", "NAMED", values);
    str_get(dynamic_text, dynamic_output);
    Check(!strcmp(dynamic_output, "Total: 42"), "named translation values");
    str_delete(dynamic_text);
    map_delete(values);
    new cached_count = Language_CacheSize();
    dynamic_text = Language_Template("en", "tests", "FORMAT");
    str_delete(dynamic_text);
    Check(Language_CacheSize() == cached_count, "repeated translation uses cache");
    Language_ClearCache();
    Check(Language_CacheSize() == 0, "translation cache can be cleared");
    dynamic_text = Language_Template("pt", "tests", "FORMAT");
    str_get(dynamic_text, dynamic_output);
    Check(!strcmp(dynamic_output, "%s has %d at %.2f%%."), "raw fallback template retains percent escapes");
    str_delete(dynamic_text);


    retained = str_acquire(Language_Template("en", "tests", "FORMAT"));
    new String:changed = Language_Template("en", "tests", "FORMAT");
    str_set_format(changed, "changed");
    str_delete(changed);
    changed = Language_Template("en", "tests", "FORMAT");
    str_get(changed, dynamic_output);
    Check(!strcmp(dynamic_output, "%s has %d at %.2f%%."), "caller mutation does not alter cached template");
    str_delete(changed);

    new String:long_name = str_new("");
    str_resize(long_name, 1400, 'x');
    changed = Language_GetString("en", "tests", "LONG", long_name);
    Check(str_len(changed) == 1400, "dynamic result exceeds legacy array limit");
    str_delete(changed);
    str_delete(long_name);

    new File:translation = fopen("languages/en_English/tests.txt", io_write);
    fwrite(translation, "FORMAT Updated %s %d %.2f\n# end\n");
    fclose(translation);
    __LanguageDB_BuildSingleTable("tests.txt", "", "tests");
    Check(Language_CacheSize() == 0, "single-table reload invalidates cache");
    Check(!strcmp(Language_Get("en", "tests", "FORMAT", "Alice", 7, 2.5), "Updated Alice 7 2.50"), "single-table reload returns new content");
    LanguageDB_Build();
    Check(Language_CacheSize() == 0, "full reload invalidates cache");
    TestCheck();
    TestLoading();
    TestSingleTableReload();
    TestFailedRebuild();
    SetTimer("FinishTests", 1, false);
    return 1;
}

forward FinishTests();
public FinishTests()
{
    new output[128];
    str_get(retained, output);
    Check(!strcmp(output, "%s has %d at %.2f%%."), "acquired string survives reload and callback boundary");
    str_release(retained);
    // NPCs can only be created once the network has started.
    TestPlayers();
    TestDefaultLanguage();
    Check(!Player_HasSelectedLanguage(INVALID_PLAYER_ID), "invalid player has no selected language");
    Check(!Player_HasSelectedLanguage(-1), "negative player id has no selected language");
    printf("PP_LANGUAGE_TEST_RESULT failures=%d", failures);
    SendRconCommand("exit");
    return 1;
}
