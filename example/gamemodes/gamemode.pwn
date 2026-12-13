#pragma dynamic 10000
#include <pp_language>

main() {}

public OnPlayerConnect(playerid)
{
    new name[MAX_PLAYER_NAME];
    GetPlayerName(playerid, name, sizeof(name));
    // "user-global" is languages/<language>/user/global.txt
    SendClientLanguageMessage(playerid, -1, "user-global", "JOIN", name, playerid);
    Player_SelectLanguage(playerid);
    return 1;
}

public OnPlayerSelectLanguage(playerid, response)
{
    if (!response) return 1;
    new name[MAX_PLAYER_NAME];
    GetPlayerName(playerid, name, sizeof(name));
    SendClientLanguageMessage(playerid, -1, "user-auth", "WELCOME_MESSAGE", name);
    return 1;
}
