// Gamemode side of the filterscript test. filterscript.pwn is loaded after the
// player has already chosen a language.
#pragma dynamic 16384
#include <pp-language>

new failures, changes, test_player;

main() {}

stock Check(bool:condition, const description[])
{
    if (condition) return;
    failures++;
    printf("FAIL: %s", description);
}

stock bool:IsLanguage(const code[])
{
    return !strcmp(Player_GetLanguage(test_player), code);
}

public OnGameModeInit()
{
    // NPCs can only be created once the network has started.
    SetTimer("RunTests", 50, false);
    return 1;
}

public OnPlayerLanguageChange(playerid)
{
    changes++;
    return 1;
}

forward RunTests();
public RunTests()
{
    test_player = NPC_Create("LanguageTest");
    Check(!Player_HasSelectedLanguage(test_player), "no language selected at first");
    Check(Player_SetLanguage(test_player, "pt"), "gamemode sets the language");

    SendRconCommand("loadfs language_filterscript");
    Check(CallRemoteFunction("FS_HasSelected", "i", test_player) == 1, "late filterscript knows a language was selected");
    Check(CallRemoteFunction("FS_IsLanguage", "is", test_player, "pt") == 1, "late filterscript gets the language");

    Player_SetLanguage(test_player, "en");
    Check(CallRemoteFunction("FS_IsLanguage", "is", test_player, "en") == 1, "gamemode change reaches the filterscript");
    Check(CallRemoteFunction("FS_Changes") == 1, "filterscript gets the change callback once");

    CallRemoteFunction("FS_SetLanguage", "is", test_player, "pt");
    Check(IsLanguage("pt"), "filterscript change reaches the gamemode");
    Check(changes == 3, "gamemode gets every change callback once");

    SendRconCommand("unloadfs language_filterscript");
    Check(IsLanguage("pt"), "language survives unloading the filterscript");
    Check(!strcmp(Player_Language_Get(test_player, "tests", "OTHER"), "Outro"), "translations survive unloading the filterscript");
    SendRconCommand("loadfs language_filterscript");
    Check(CallRemoteFunction("FS_IsLanguage", "is", test_player, "pt") == 1, "reloaded filterscript gets the language");

    // The disconnect is handled after this callback.
    NPC_Destroy(test_player);
    SetTimer("FinishTests", 50, false);
    return 1;
}

forward FinishTests();
public FinishTests()
{
    Check(!Player_HasSelectedLanguage(test_player), "selection ends when the player leaves");
    printf("PP_LANGUAGE_TEST_RESULT failures=%d", failures);
    SendRconCommand("exit");
    return 1;
}
