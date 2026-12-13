// Optional PawnPlus formatting: positional arguments ({0:S}) and named values.
// See gamemode.pwn for the basic usage, which most scripts should start with.
#pragma dynamic 10000
#include <pp-language>

main() {}

public OnPlayerConnect(playerid)
{
    new name[MAX_PLAYER_NAME];
    GetPlayerName(playerid, name, sizeof(name));
    // WELCOME Welcome, {0:S}!
    SendClientLanguageString(playerid, -1, "pawnplus", "WELCOME", str_new(name));
    Player_SelectLanguage(playerid);
    return 1;
}

public OnPlayerSelectLanguage(playerid, response)
{
    if (!response) return 1;
    // TOTAL Total: {$env["amount"]:d}
    new Map:values = map_new();
    map_str_add(values, "amount", 42);
    new String:message = Language_FormatMap(Player_GetLanguage(playerid), "pawnplus", "TOTAL", values);
    new output[144];
    str_get(message, output);
    SendClientMessage(playerid, -1, "%s", output);
    map_delete(values);
    return 1;
}
