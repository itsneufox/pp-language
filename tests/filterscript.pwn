#define FILTERSCRIPT
#pragma dynamic 16384
#include <pp-language>

new changes;

public OnPlayerLanguageChange(playerid)
{
    changes++;
    return 1;
}

forward FS_Changes();
public FS_Changes() return changes;

forward FS_HasSelected(playerid);
public FS_HasSelected(playerid) return _:Player_HasSelectedLanguage(playerid);

forward FS_IsLanguage(playerid, const code[]);
public FS_IsLanguage(playerid, const code[]) return !strcmp(Player_GetLanguage(playerid), code);

forward FS_SetLanguage(playerid, const code[]);
public FS_SetLanguage(playerid, const code[]) return _:Player_SetLanguage(playerid, code);
