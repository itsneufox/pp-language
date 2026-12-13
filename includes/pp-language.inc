/*
 * pp-language v2.3.1 - PawnPlus localization library.
 * Based on omp_language v1.07 by @KW46 (Kwarde).
 * Contributors: @NebulaGB, @itsneufox, @Trysha-rbrn.
 * See LICENSE for the original GPL-3.0 terms.
 */
#if defined _INC_pp_language
    #endinput
#endif
#define _INC_pp_language

#if !defined __PawnBuild
    #error pp-language requires compiler version 3.10.11
#endif
#if __PawnBuild != 11
    #error pp-language requires compiler version 3.10.11
#endif

/*-- Includes --*/
#include <open.mp>
#include <sscanf2>
// The Linux release of FileManager names this file in lower case.
#tryinclude <FileManager>
#if !defined _file_manager_included
    #include <filemanager>
#endif
// The original pp-hooks names this file with a hyphen.
#tryinclude <pp_hooks>
#if !defined _pp_hooks_included
    #include <pp-hooks>
#endif
#if !defined PP_VA_INCLUDED
    #include <pp-va>
#endif

#if defined LANGUAGE_SORT_LANGUAGES
    #undef LANGUAGE_SORT_LANGUAGES

    #if !defined _INC_md_sort
        #tryinclude <md-sort\md-sort>
    #endif
    #if !defined _INC_md_sort
        #tryinclude <md-sort/md-sort>
    #endif
    #if !defined _INC_md_sort
        #tryinclude <md-sort>
    #endif
    #if !defined _INC_md_sort
        #warning Failed to include md-sort.inc : Languages will not be sorted!
        #define LANGUAGE_SORT_LANGUAGES (0)
    #else
        #define LANGUAGE_SORT_LANGUAGES (1)
    #endif
#else
    #define LANGUAGE_SORT_LANGUAGES (0)
#endif

#if LANGUAGE_SORT_LANGUAGES
    #if !defined LANGUAGE_SORT_BY_NAME && !defined LANGUAGE_SORT_BY_CODE
        #error LANGUAGE_SORT_LANGUAGES defined, please also define either LANGUAGE_SORT_BY_NAME or LANGUAGE_SORT_BY_CODE
    #elseif defined LANGUAGE_SORT_BY_NAME && defined LANGUAGE_SORT_BY_CODE
        #error Define either LANGUAGE_SORT_BY_NAME or LANGUAGE_SORT_BY_CODE, not both
    #else
        #if defined LANGUAGE_SORT_BY_NAME
            #define _LANGUAGE_SORT_BY E_LANG_NAME
        #else
            #define _LANGUAGE_SORT_BY E_LANG_CODE
        #endif
    #endif

    #if !defined LANGUAGE_SORT_METHOD
        #define LANGUAGE_SORT_METHOD SORT_ASC
    #endif
#endif

#if !defined gLanguageColours
    #tryinclude <pp-language-colours>
#endif
#if !defined gLanguageColours
    #warning gLanguageColours not defined: Colour names used in language files will not work!
#endif

/*-- Macros/Constants --*/
#if !defined SQLITE_INVALID_HANDLE
    #define SQLITE_INVALID_HANDLE (DB:0)
#endif
#define LANGUAGE_INVALID_ID (-1)

#if !defined LANGUAGE_MAX_CONTENT_LENGTH
    #define LANGUAGE_MAX_CONTENT_LENGTH (1024)
#endif

#if !defined LANGUAGES_MAX
    #define LANGUAGES_MAX (4)
#endif

#if !defined LANGUAGE_DEFAULT
    #define LANGUAGE_DEFAULT "en"
#endif

#if !defined DEFAULT_MESSAGES_FILE_NAME
    #define DEFAULT_MESSAGES_FILE_NAME "_pp_language"
#endif

#if defined LANGUAGE_SQLITE_PERSISTENT_DATA
    #undef LANGUAGE_SQLITE_PERSISTENT_DATA
    #define LANGUAGE_SQLITE_PERSISTENT_DATA (1)

    #if !defined LANGUAGE_SQLITE_PERSISTENT_FILE
        #define LANGUAGE_SQLITE_PERSISTENT_FILE "languages.db"
    #endif
#else
    #define LANGUAGE_SQLITE_PERSISTENT_DATA (0)
#endif

#if !defined DIALOG_SELECT_LANGUAGE
    #if !defined FILTERSCRIPT
        #define DIALOG_SELECT_LANGUAGE (1)
    #else
        #define DIALOG_SELECT_LANGUAGE (2)
    #endif
#endif

#if defined LANGUAGE_PVAR_NAME
    #error Compiler constant LANGUAGE_PVAR_NAME used by pp-language, please undefine
#endif
#define LANGUAGE_PVAR_NAME "__pp_language_selectedLanguage"

#if !defined IsNull
    #define IsNull(%0) ((%0[(%0[0]) == '\1']) == '\0' || (%0[0]) == ucharmax + 1)
#endif

static enum E_LANG_DATA
{
    E_LANG_CODE[3],
    E_LANG_NAME[32]
};

/*-- Variables --*/
static DB:sLanguageDBHandle = SQLITE_INVALID_HANDLE,
    sLanguages[LANGUAGES_MAX][E_LANG_DATA],
    sDefaultLanguage[3], // Even though there is LANGUAGE_DEFAULT, still _may_ need this: If language LANGUAGE_DEFAULT doesn't exist, change default language to language id 0 (and store it in sDefaultLanguage)
    spLanguage[MAX_PLAYERS][3];

// Cache owns copies of keys and template arrays, never caller-owned String handles.
static Map:sLanguageTemplateCache;

stock Language_ClearCache()
{
    if (map_valid(sLanguageTemplateCache)) map_delete(sLanguageTemplateCache);
    sLanguageTemplateCache = map_new();
    return 1;
}

stock Language_CacheSize()
{
    return map_valid(sLanguageTemplateCache) ? map_size(sLanguageTemplateCache) : 0;
}

/*-- Functions --*/
// Local functions
static bool:Language_ScanLanguages()
{
    // Scans for languages in `scriptfiles/languages`, adds that language to sLanguages (if dir name is correct: `langCode_langName`)
    // It doesn't check if there are any files within that directory
    // Returns: (bool) true: Language scanned and added | false: Directory "scriptfiles/languages" doesn't exist
    // <!> Function will return true even if no languages exist
    if (!dir_exists("scriptfiles/languages"))
    {
        Print("[pp-language] ERROR: Language directory doesn't exist!");
        return false;
    }

    new
        dir:languagesDir,
        dirItem[35],
        dirItemType,
    #if LANGUAGE_SORT_LANGUAGES
        languages[LANGUAGES_MAX][E_LANG_DATA],
    #endif
        languagesAdded;
    languagesDir = dir_open("scriptfiles/languages");
    if (!languagesDir)
    {
        Print("[pp-language] ERROR: Could not open the language directory.");
        return false;
    }

    while (dir_list(languagesDir, dirItem, dirItemType))
    {
        if (dirItemType == FM_FILE || !strcmp(dirItem, ".") || !strcmp(dirItem, "..")) continue;

        new langCode[3], langName[32];
        if (sscanf(dirItem, "p<_>s[3]s[32]", langCode, langName))
        {
            PrintF("<!>[pp-language]: Invalid directory name '%s' found in 'scriptfiles/languages'!", dirItem);
            continue;
        }
        if (languagesAdded >= LANGUAGES_MAX)
        {
            PrintF("<!>[pp-language]: Cannot add language %s(%s): Maximum languages (%d) reached!", langName, langCode, LANGUAGES_MAX);
            continue; // Print a warning for every language that's not added
        }

        for (new i = 0; i < LANGUAGES_MAX; i++)
        {
        #if LANGUAGE_SORT_LANGUAGES
            if (IsNull(languages[i][E_LANG_CODE]))
            {
                format(languages[i][E_LANG_CODE], 3, langCode);
                format(languages[i][E_LANG_NAME], 32, langName);
                languagesAdded++;
                break;
            }
        #else
            if (IsNull(sLanguages[i][E_LANG_CODE]))
            {
                format(sLanguages[i][E_LANG_CODE], 3, langCode);
                format(sLanguages[i][E_LANG_NAME], 32, langName);
                languagesAdded++;
                break;
            }
        #endif
        }
    }
    dir_close(languagesDir);

#if LANGUAGE_SORT_LANGUAGES
    SortDeepArray(languages, _LANGUAGE_SORT_BY, .order = LANGUAGE_SORT_METHOD);

    for (new i = 0, j = -1; i < LANGUAGES_MAX; i++)
    {
        if (!IsNull(languages[i][E_LANG_CODE]))
        {
            format(sLanguages[++j][E_LANG_CODE], 3, languages[i][E_LANG_CODE]);
            format(sLanguages[j][E_LANG_NAME], 32, languages[i][E_LANG_NAME]);
        }
    }
#endif
    return true;
}

static bool:Language_AddDataFromFile(const languageId, const string:file[], const string:subDir[] = "")
{
    // Creates a table either named `file` or `dir-file` and adds content of that file.
    // Doesn't check if given languageId is valid, so misusing it may (will) cause OOB RTEs.
    //  `languageId`: Array ID of sLanguages
    //  `file[]`: Name of the file, including file extension (.txt)
    //  `subDir[]`: Sub directory within the language directory, if any
    // Returns: (bool) true if the file was loaded successfully, false on a file or database error
    new fullPath[256], tableName[64], File:languageFile, languageFileContent[LANGUAGE_MAX_CONTENT_LENGTH + 128], languageFileCurrentLine;

    format(fullPath, sizeof(fullPath), "languages/%s_%s%s%s/%s", sLanguages[languageId][E_LANG_CODE], sLanguages[languageId][E_LANG_NAME], (IsNull(subDir) ? "" : "/"), subDir, file);
    format(tableName, sizeof(tableName), "%s%s%s", subDir, (IsNull(subDir) ? "" : "-"), file);

    for (new i = strlen(tableName); i > 0; i--)
    {
        if (tableName[i] == '.')
        {
            strdel(tableName, i, strlen(tableName));
            break;
        }
    }

    new DBResult:createResult = DB_ExecuteQuery(
        sLanguageDBHandle,
        "CREATE TABLE IF NOT EXISTS `%s` (lang TINYINT NOT NULL, ident VARCHAR(64) NOT NULL, content VARCHAR(%d) NOT NULL, PRIMARY KEY(lang, ident));",
        tableName,
        LANGUAGE_MAX_CONTENT_LENGTH
    );
    if (createResult == DBResult:0)
    {
        PrintF("[pp-language] Could not create table `%s` while loading `%s`.", tableName, fullPath);
        return false;
    }
    DB_FreeResultSet(createResult);

    languageFile = fopen(fullPath, io_read);
    if (!languageFile)
    {
        PrintF("<!>[pp-language] Cannot read language file `%s`", fullPath);
        return false;
    }

    while (fread(languageFile, languageFileContent))
    {
        languageFileCurrentLine++;

        new firstContentChar;
        while (
            languageFileContent[firstContentChar] == ' ' ||
            languageFileContent[firstContentChar] == '\t' ||
            languageFileContent[firstContentChar] == '\r' ||
            languageFileContent[firstContentChar] == '\n'
        ) firstContentChar++;
        if (languageFileContent[firstContentChar] == EOS || languageFileContent[firstContentChar] == '#') continue;

        // Separate data and report malformed non-comment lines.
        new identifier[64], content[LANGUAGE_MAX_CONTENT_LENGTH + 2], sscanfSpecifier[64];
        format(sscanfSpecifier, sizeof(sscanfSpecifier), "?<SSCANF_QUIET=1>s[64]s[%d]", LANGUAGE_MAX_CONTENT_LENGTH + 2);
        if (sscanf(languageFileContent, sscanfSpecifier, identifier, content))
        {
            PrintF("<!>[pp-language] Ignoring malformed translation row in `%s` at line %d.", fullPath, languageFileCurrentLine);
            continue;
        }

        new len = strlen(content);
        // Strip a trailing line ending, including on the last row in the file.
        if (len && content[len - 1] == '\n')
        {
            content[--len] = EOS;
            if (len && content[len - 1] == '\r') content[--len] = EOS;
        }
        else if (len && content[len - 1] == '\r') content[--len] = EOS;
        if (len > LANGUAGE_MAX_CONTENT_LENGTH) PrintF("<!>[pp-language] Content length of `%s`:`%s` in `%s` at line %d exceeds the maximum of %d; continuing to load it.", tableName, identifier, fullPath, languageFileCurrentLine, LANGUAGE_MAX_CONTENT_LENGTH);

    // Replace colour names with real colours, using variable gLanguageColours
        #if defined gLanguageColours
        new bool:failure = false, loopCount = 0;
        do
        {
            for (new i = 0; i < sizeof(gLanguageColours); i++)
            {
                new findPos = 1; // Start at index 1: If content would start with a colour name but without brackets, string appears to becomes empty

                while ((findPos = strfind(content, gLanguageColours[i][0], false, findPos)) != -1)
                {
                    new colourLen = strlen(gLanguageColours[i][0]), newLen = len - colourLen + 6;
                    if (newLen > LANGUAGE_MAX_CONTENT_LENGTH)
                    {
                        if (loopCount ==
                            1)
                            PrintF(
                            "<!>[pp-language] Cannot replace colour '%s' in `%s`:`%s` from `%s` at line %d since that would exceed LANGUAGE_MAX_CONTENT_LENGTH " #LANGUAGE_MAX_CONTENT_LENGTH,
                            gLanguageColours[i][0],
                            tableName,
                            identifier,
                            fullPath,
                            languageFileCurrentLine
                            );
                        findPos += colourLen;
                        failure = true;
                        continue;
                    }
                    new endPos = findPos + strlen(gLanguageColours[i][0]);
                    if (content[findPos - 1] == '{' && content[endPos] == '}')
                    {
                        strdel(content, findPos, endPos);
                        strins(content, gLanguageColours[i][1], findPos);
                    }
                    findPos += 7;
                    len = newLen;
                }
            }
            loopCount++;
            if (!failure) loopCount = 2;
        }
        while (loopCount < 2);
    #endif
        new DBResult:insertResult = DB_ExecuteQuery(sLanguageDBHandle, "INSERT INTO `%s` VALUES (%d, '%q', '%q') ON CONFLICT (lang, ident) DO UPDATE SET CONTENT = '%q';", tableName, languageId, identifier, content, content);
        if (insertResult == DBResult:0)
        {
            PrintF("[pp-language] Could not insert `%s`:`%s` from `%s` at line %d.", tableName, identifier, fullPath, languageFileCurrentLine);
            fclose(languageFile);
            return false;
        }
        DB_FreeResultSet(insertResult);
    }
    fclose(languageFile);
    return true;
}

static bool:LanguageDB_Close()
{
    // Closes connection with the SQLite database
    // Returns: (bool) true: closed | false: not closed (there was no connection)
    if (sLanguageDBHandle == SQLITE_INVALID_HANDLE) return false;

    DB_Close(sLanguageDBHandle);
    sLanguageDBHandle = SQLITE_INVALID_HANDLE;
    return true;
}

static DB:LanguageDB_Open(const string:name[])
{
    // Open a new database connection so a rebuild can be prepared without
    // disturbing the currently active database.
#if LANGUAGE_SQLITE_PERSISTENT_DATA
    return DB_Open(name);
#else
    return DB_Open(name, SQLITE_OPEN_MEMORY | SQLITE_OPEN_READWRITE);
#endif
}

forward __OnPlayerChangeLanguage(playerid);

public __OnPlayerChangeLanguage(playerid)
{
    // Called by Player_SetLanguage to make sure all scripts using pp-language update a player's language
    GetPVarString(playerid, LANGUAGE_PVAR_NAME, spLanguage[playerid]);
}

// Global functions
Language_Count()
{
    // Returns: (int) Amount of available languages
    new count;
    for (new i = 0; i < LANGUAGES_MAX; i++)
    {
        if (!IsNull(sLanguages[i][E_LANG_CODE]))
        {
            count++;
            continue;
        }
        break;
    }
    return count;
}

stock string:Language_Default()
return sDefaultLanguage;

bool:Language_GetDataFromID(const languageId, string:languageCode[], string:languageName[], const lenLanguageCode = sizeof(languageCode), const lenLanguageName = sizeof(languageName))
{
    // Gets language code and name from language ID.
    //  `languageId`: Language ID
    //  `string:languageCode[]`: (reference) Array to store language code in
    //  `string:languageName[]`: (reference) Array to store language name in
    //  `lenLanguageCode`: Size of languageCode[]
    //  `lenLanguageName`: Size of languageName[]
    // Returns: (bool) true: Data was found | false: Language doesn't exist (invalid array ID, or language simply doesn't exist)
    if (!(0 <= languageId < LANGUAGES_MAX)) return false;
    if (IsNull(sLanguages[languageId][E_LANG_CODE])) return false;

    format(languageCode, lenLanguageCode, sLanguages[languageId][E_LANG_CODE]);
    format(languageName, lenLanguageName, sLanguages[languageId][E_LANG_NAME]);
    return true;
}

Language_GetIDFromData(const string:search[])
{
    // Gets language ID from language code or language name. Must match exactly except for case (case insensitive)
    //  `search[]`: Language code or name to get the ID from
    // Returns: (int) Language ID or LANGUAGE_INVALID_ID if it doesn't exist
    for (new i = 0; i < LANGUAGES_MAX; i++)
    {
        if (IsNull(sLanguages[i][E_LANG_CODE])) break;
        if (!strcmp(sLanguages[i][E_LANG_CODE], search, true) || !strcmp(sLanguages[i][E_LANG_NAME], search, true)) return i;
    }
    return LANGUAGE_INVALID_ID;
}

stock bool:Language_Exists(const string:search[])
{
    // Checks if a language exists
    //  `search[]`: Language code or name to check
    // Returns: (bool) true: Language exists | false: Language does not exist
    return Language_GetIDFromData(search) != LANGUAGE_INVALID_ID;
}

static void:Language_UpdateDefault()
{
    new languageCount = Language_Count();
    if (!languageCount)
    {
        sDefaultLanguage[0] = EOS;
        return;
    }

    if (!Language_Exists(LANGUAGE_DEFAULT))
    {
        PrintF(
            "\n<!> <!> <!> <!> <!> <!> <!> The default language \"%s\" (LANGUAGE_DEFAULT) does not exist! Setting default language to \"%s (%s)\"!",
            LANGUAGE_DEFAULT,
            sLanguages[0][E_LANG_NAME],
            sLanguages[0][E_LANG_CODE]
        );
        format(sDefaultLanguage, sizeof(sDefaultLanguage), sLanguages[0][E_LANG_CODE]);
    }
    else format(sDefaultLanguage, sizeof(sDefaultLanguage), LANGUAGE_DEFAULT);
}

static void:Language_ReconcilePlayerLanguages()
{
    for (new playerid = 0; playerid < MAX_PLAYERS; playerid++)
    {
        if (!IsPlayerConnected(playerid)) continue;

        new selectedLanguage[3];
        if (!IsNull(spLanguage[playerid]))
        {
            format(selectedLanguage, sizeof(selectedLanguage), spLanguage[playerid]);
        }
        else if (GetPVarType(playerid, LANGUAGE_PVAR_NAME) == PLAYER_VARTYPE_STRING)
        {
            GetPVarString(playerid, LANGUAGE_PVAR_NAME, selectedLanguage);
        }

        if (IsNull(selectedLanguage) || Language_Exists(selectedLanguage)) continue;

        if (IsNull(sDefaultLanguage))
        {
            spLanguage[playerid][0] = EOS;
            DeletePVar(playerid, LANGUAGE_PVAR_NAME);
        }
        else
        {
            format(spLanguage[playerid], sizeof(spLanguage[]), sDefaultLanguage);
            SetPVarString(playerid, LANGUAGE_PVAR_NAME, sDefaultLanguage);
        }
        CallRemoteFunction("__OnPlayerChangeLanguage", "d", playerid);
        CallRemoteFunction("OnPlayerLanguageChange", "d", playerid);
    }
}

bool:LanguageDB_Build()
{
    // (Re-)builds the entire language database for the current script.
    // Returns: (bool) true: Success | false: Directory scan or database build failed
    // <!> Function will return true even if no languages exist
    new oldLanguages[LANGUAGES_MAX][E_LANG_DATA], oldDB = _:sLanguageDBHandle;
    oldLanguages = sLanguages;

    #if !defined LANGUAGE_NO_BUILD_MESSAGE
    Print("===== Building language database =====");
#endif

    new wipe_sLanguages[LANGUAGES_MAX][E_LANG_DATA];
    sLanguages = wipe_sLanguages;
    if (!Language_ScanLanguages())
    {
        sLanguages = oldLanguages;
        return false;
    }

    new stageName[128];
#if LANGUAGE_SQLITE_PERSISTENT_DATA
    new backupName[128];
    format(stageName, sizeof(stageName), "%s.pp-language-stage", LANGUAGE_SQLITE_PERSISTENT_FILE);
    format(backupName, sizeof(backupName), "%s.pp-language-backup", LANGUAGE_SQLITE_PERSISTENT_FILE);
    if (fexist(backupName))
    {
        if (!fexist(LANGUAGE_SQLITE_PERSISTENT_FILE)) frename(backupName, LANGUAGE_SQLITE_PERSISTENT_FILE);
        else fremove(backupName);
    }
    if (fexist(stageName)) fremove(stageName);
    new DB:stagingDB = LanguageDB_Open(stageName);
#else
    format(stageName, sizeof(stageName), "_pp_language_staging");
    new DB:stagingDB = LanguageDB_Open(stageName);
#endif
    if (stagingDB == SQLITE_INVALID_HANDLE)
    {
        sLanguages = oldLanguages;
        sLanguageDBHandle = DB:oldDB;
#if LANGUAGE_SQLITE_PERSISTENT_DATA
        if (fexist(stageName)) fremove(stageName);
#endif
        Print("[pp-language] ERROR: Could not open a staging language database.");
        return false;
    }

    sLanguageDBHandle = stagingDB;
    new languageCount = Language_Count();
#if !defined LANGUAGE_NO_BUILD_MESSAGE
    PrintF("Found %d language(s):", languageCount);
    for (new i = 0; i < languageCount; i++)
    {
        new languageCode[3], languageName[32];
        Language_GetDataFromID(i, languageCode, languageName);
        PrintF("\t%d: (%s) %s", i, languageCode, languageName);
    }

    Print("> Adding language files to language database");
#endif
    new bool:buildSuccess = true;
    for (new i = 0; i < languageCount; i++)
    {
    #if !defined LANGUAGE_NO_BUILD_MESSAGE
        PrintF(">> Adding data for language \"%s\"...", sLanguages[i][E_LANG_NAME]);
    #endif

        new languageCode[3], languageName[32];
        Language_GetDataFromID(i, languageCode, languageName);

        new dir:languageDirRoot, dirRoot[64], dirItemRoot[64], dirItemTypeRoot;
        format(dirRoot, sizeof(dirRoot), "scriptfiles/languages/%s_%s", languageCode, languageName);
        languageDirRoot = dir_open(dirRoot);
        if (!languageDirRoot)
        {
            PrintF("[pp-language] ERROR: Could not open language directory `%s`", dirRoot);
            buildSuccess = false;
            break;
        }
        while (dir_list(languageDirRoot, dirItemRoot, dirItemTypeRoot))
        {
            if (!strcmp(dirItemRoot, ".") || !strcmp(dirItemRoot, "..")) continue;

            if (dirItemTypeRoot == FM_DIR)
            {
                new dir:languageDirSub, dirSub[256], dirItemSub[64], dirItemTypeSub;
                format(dirSub, sizeof(dirSub), "%s/%s", dirRoot, dirItemRoot);
                languageDirSub = dir_open(dirSub);
                if (!languageDirSub)
                {
                    PrintF("[pp-language] ERROR: Could not open language directory `%s`", dirSub);
                    buildSuccess = false;
                    break;
                }
                while (dir_list(languageDirSub, dirItemSub, dirItemTypeSub))
                {
                    if (dirItemTypeSub == FM_FILE && !Language_AddDataFromFile(i, dirItemSub, dirItemRoot))
                    {
                        buildSuccess = false;
                        break;
                    }
                }
                dir_close(languageDirSub);
                if (!buildSuccess) break;
            }
            else if (dirItemTypeRoot == FM_FILE && !Language_AddDataFromFile(i, dirItemRoot))
            {
                buildSuccess = false;
                break;
            }
        }
        dir_close(languageDirRoot);
        if (!buildSuccess) break;
    }

    if (!buildSuccess)
    {
        DB_Close(stagingDB);
        sLanguageDBHandle = DB:oldDB;
        sLanguages = oldLanguages;
#if LANGUAGE_SQLITE_PERSISTENT_DATA
        if (fexist(stageName)) fremove(stageName);
#endif
        Print("[pp-language] ERROR: Language database rebuild failed; keeping the previous database.");
        return false;
    }

#if LANGUAGE_SQLITE_PERSISTENT_DATA
    DB_Close(stagingDB);
    if (DB:oldDB != SQLITE_INVALID_HANDLE) DB_Close(DB:oldDB);
    sLanguageDBHandle = SQLITE_INVALID_HANDLE;

    new bool:hadPreviousDatabase = bool:fexist(LANGUAGE_SQLITE_PERSISTENT_FILE);
    if (hadPreviousDatabase && !frename(LANGUAGE_SQLITE_PERSISTENT_FILE, backupName))
    {
        sLanguageDBHandle = LanguageDB_Open(LANGUAGE_SQLITE_PERSISTENT_FILE);
        sLanguages = oldLanguages;
        fremove(stageName);
        Print("[pp-language] ERROR: Could not back up the previous language database.");
        return false;
    }
    if (!frename(stageName, LANGUAGE_SQLITE_PERSISTENT_FILE))
    {
        if (hadPreviousDatabase) frename(backupName, LANGUAGE_SQLITE_PERSISTENT_FILE);
        sLanguageDBHandle = LanguageDB_Open(LANGUAGE_SQLITE_PERSISTENT_FILE);
        sLanguages = oldLanguages;
        Print("[pp-language] ERROR: Could not publish the rebuilt language database.");
        return false;
    }

    sLanguageDBHandle = LanguageDB_Open(LANGUAGE_SQLITE_PERSISTENT_FILE);
    if (sLanguageDBHandle == SQLITE_INVALID_HANDLE)
    {
        fremove(LANGUAGE_SQLITE_PERSISTENT_FILE);
        if (hadPreviousDatabase) frename(backupName, LANGUAGE_SQLITE_PERSISTENT_FILE);
        sLanguageDBHandle = LanguageDB_Open(LANGUAGE_SQLITE_PERSISTENT_FILE);
        sLanguages = oldLanguages;
        Print("[pp-language] ERROR: Could not reopen the rebuilt language database.");
        return false;
    }
    if (hadPreviousDatabase) fremove(backupName);
#else
    if (DB:oldDB != SQLITE_INVALID_HANDLE) DB_Close(DB:oldDB);
    sLanguageDBHandle = stagingDB;
#endif

    Language_ClearCache();
    Language_UpdateDefault();
    Language_ReconcilePlayerLanguages();

#if !defined LANGUAGE_NO_BUILD_MESSAGE
    Print("===== Language database built =====");
#endif
    return true;
}

forward __LanguageDB_BuildSingleTable(const string:file[], const string:subDir[], const string:tableName[]);

static bool:LanguageDB_ExecuteSQL(const string:query[])
{
    new DBResult:result = DB_ExecuteQuery(sLanguageDBHandle, query);
    if (result == DBResult:0) return false;
    DB_FreeResultSet(result);
    return true;
}

public __LanguageDB_BuildSingleTable(const string:file[], const string:subDir[], const string:tableName[])
{
#if !defined LANGUAGE_NO_BUILD_MESSAGE
    new languageCount, buildCount;
#endif

    if (sLanguageDBHandle == SQLITE_INVALID_HANDLE || !LanguageDB_ExecuteSQL("BEGIN TRANSACTION;"))
    {
        Print("[pp-language] ERROR: Could not start the single-table rebuild.");
        return 0;
    }

    new actualTableName[64], query[256];
    format(actualTableName, sizeof(actualTableName), "%s%s%s", subDir, (IsNull(subDir) ? "" : "-"), file);
    for (new i = strlen(actualTableName); i > 0; i--)
    {
        if (actualTableName[i] == '.')
        {
            strdel(actualTableName, i, strlen(actualTableName));
            break;
        }
    }
    format(query, sizeof(query), "CREATE TABLE IF NOT EXISTS `%s` (lang TINYINT NOT NULL, ident VARCHAR(64) NOT NULL, content VARCHAR(%d) NOT NULL, PRIMARY KEY(lang, ident));", actualTableName, LANGUAGE_MAX_CONTENT_LENGTH);
    if (!LanguageDB_ExecuteSQL(query))
    {
        LanguageDB_ExecuteSQL("ROLLBACK;");
        PrintF("[pp-language] ERROR: Could not create table `%s`.", actualTableName);
        return 0;
    }
    format(query, sizeof(query), "DELETE FROM `%s`;", actualTableName);
    if (!LanguageDB_ExecuteSQL(query))
    {
        LanguageDB_ExecuteSQL("ROLLBACK;");
        PrintF("[pp-language] ERROR: Could not clear table `%s`.", actualTableName);
        return 0;
    }

    for (new i = 0; i < LANGUAGES_MAX; i++)
    {
        if (!IsNull(sLanguages[i][E_LANG_CODE]))
        {
        #if !defined LANGUAGE_NO_BUILD_MESSAGE
            languageCount++;
        #endif

            new fullPath[256];
            format(fullPath, sizeof(fullPath), "languages/%s_%s/%s%s%s", sLanguages[i][E_LANG_CODE], sLanguages[i][E_LANG_NAME], subDir, (!IsNull(subDir) ? "/" : ""), file);

            if (!fexist(fullPath))
            {
                PrintF(
                    "<!>[pp-language] Table `%s` will have no entries for language `%s (%s)`: file `%s` does not exist",
                    tableName,
                    sLanguages[i][E_LANG_NAME],
                    sLanguages[i][E_LANG_CODE],
                    fullPath
                );
                continue;
            }

            if (!Language_AddDataFromFile(i, file, subDir))
            {
                LanguageDB_ExecuteSQL("ROLLBACK;");
                PrintF("[pp-language] ERROR: Could not rebuild table `%s`; previous translations were kept.", tableName);
                return 0;
            }
        #if !defined LANGUAGE_NO_BUILD_MESSAGE
            buildCount++;
        #endif
        }
    }

    if (!LanguageDB_ExecuteSQL("COMMIT;"))
    {
        LanguageDB_ExecuteSQL("ROLLBACK;");
        PrintF("[pp-language] ERROR: Could not commit table `%s`; previous translations were kept.", tableName);
        return 0;
    }
    Language_ClearCache();

#if !defined LANGUAGE_NO_BUILD_MESSAGE
    if (buildCount == languageCount) PrintF("[pp-language] Successfully completed (re-)building table `%s`", tableName);
#endif
    return 1;
}

stock void:LanguageDB_BuildSingleTable(const string:file[], const string:subDir[] = "")
{
    // (Re-)builds a single table for all running scripts.
    //  `file[]`: Full name of the file (including file extension)
    //  `subDir[]`: (optional) Directory the file is in. Ommit if it's in root dir.
    // `scriptfiles/languages/en_English/foo.txt` : LanguageDB_BuildSingleTable("foo.txt");
    // `scriptfiles/languages/en_English/global/foo.txt`: LanguageDB_BuildSingleTable("foo.txt", "global");
    // Returns: (nothing)
    new tableName[64];
    format(tableName, sizeof(tableName), "%s%s%s", subDir, (!IsNull(subDir) ? "-" : ""), file);
    for (new i = strlen(tableName); i > 0; i--)
    {
        if (tableName[i] == '.')
        {
            strdel(tableName, i, strlen(tableName));
            break;
        }
    }
#if !defined LANGUAGE_NO_BUILD_MESSAGE
    PrintF("[pp-language] (Re-)building table `%s`", tableName);
#endif
    CallRemoteFunction("__LanguageDB_BuildSingleTable", "sss", file, subDir, tableName);
}

static stock Language_GetPosition(const content[], const start)
{
    // Returns: (int) N if there is a PawnPlus placeholder `{N:...}` at `start`, otherwise -1
    if (content[start] != '{') return -1;
    // `{N}` without a format is not a placeholder: PawnPlus evaluates it as the number N.
    new index, end = start + 1;
    while (end < start + 3 && '0' <= content[end] <= '9') index = index * 10 + content[end++] - '0';
    return (end > start + 1 && content[end] == ':') ? index : -1;
}

stock bool:PPLanguage_HasPositions(const content[])
{
    // Checks if a translation has to be formatted by PawnPlus: format() doesn't know `{0:d}`
    for (new i = 0; content[i] != EOS; i++)
    {
        if (Language_GetPosition(content, i) != -1) return true;
    }
    return false;
}

static stock Language_GetPlaceholders(const content[], output[], const size = sizeof(output))
{
    // Lists the placeholders used in a translation, so two translations can be compared.
    // `%s has %.2f%%` becomes `%s%f`. Positional ones may be reordered by a translation,
    // so those are listed by index: both `{1:d} {0:S}` and `{0:S} {1:d}` become `{0}{1}`.
    new bool:positions[100], length;
    output[0] = EOS;
    for (new i = 0; content[i] != EOS; i++)
    {
        if (content[i] == '%')
        {
            if (content[i + 1] == '%')
            {
                i++;
                continue;
            }
            new end = i + 1;
            while (('0' <= content[end] <= '9') || content[end] == '.' || content[end] == '-' || content[end] == '+' || content[end] == '*') end++;
            if (!('a' <= content[end] <= 'z') && !('A' <= content[end] <= 'Z')) continue;
            if (length + 2 < size)
            {
                output[length++] = '%';
                output[length++] = (content[end] == 'i') ? 'd' : content[end];
                output[length] = EOS;
            }
            i = end;
        }
        else
        {
            new position = Language_GetPosition(content, i);
            if (position != -1) positions[position] = true;
        }
    }
    for (new i = 0; i < sizeof(positions); i++)
    {
        if (positions[i]) format(output, size, "%s{%d}", output, i);
    }
}

static stock Language_CheckTable(const table[], const languageId, const defaultId)
{
    // Compares one table of a language with the default language. Returns: (int) Amount of problems found
    new problems, identifier[64], DBResult:result;

    result = DB_ExecuteQuery(sLanguageDBHandle, "SELECT (SELECT COUNT(*) FROM `%s` WHERE lang = %d) AS present, (SELECT COUNT(*) FROM `%s` WHERE lang = %d) AS expected;", table, languageId, table, defaultId);
    if (result == DBResult:0) return 0;
    new languageRows = DB_GetFieldInt(result, 0), defaultRows = DB_GetFieldInt(result, 1);
    DB_FreeResultSet(result);

    if (!languageRows && defaultRows)
    {
        PrintF("[pp-language] %s: table `%s` is missing (%d identifiers)", sLanguages[languageId][E_LANG_CODE], table, defaultRows);
        return defaultRows;
    }

    // open.mp returns no result when two columns share a name, hence the aliases.
    result = DB_ExecuteQuery(
        sLanguageDBHandle,
        "SELECT d.ident, d.content AS expected, t.lang IS NULL AS missing, t.content AS actual FROM `%s` d LEFT JOIN `%s` t ON t.ident = d.ident AND t.lang = %d WHERE d.lang = %d ORDER BY d.ident;",
        table,
        table,
        languageId,
        defaultId
    );
    if (result != DBResult:0)
    {
        for (new row = 0, rows = DB_GetRowCount(result); row < rows; row++, DB_SelectNextRow(result))
        {
            DB_GetFieldString(result, 0, identifier);
            if (DB_GetFieldInt(result, 2))
            {
                PrintF("[pp-language] %s: `%s`:`%s` is missing", sLanguages[languageId][E_LANG_CODE], table, identifier);
                problems++;
                continue;
            }
            new content[LANGUAGE_MAX_CONTENT_LENGTH], expected[128], actual[128];
            DB_GetFieldString(result, 1, content);
            Language_GetPlaceholders(content, expected);
            DB_GetFieldString(result, 3, content);
            Language_GetPlaceholders(content, actual);
            if (strlen(expected) != strlen(actual) || strcmp(expected, actual))
            {
                PrintF("[pp-language] %s: `%s`:`%s` uses placeholders \"%s\", but the default language uses \"%s\"", sLanguages[languageId][E_LANG_CODE], table, identifier, actual, expected);
                problems++;
            }
        }
        DB_FreeResultSet(result);
    }
    else PrintF("[pp-language] ERROR: Could not check table `%s` for language `%s`.", table, sLanguages[languageId][E_LANG_CODE]);

    result = DB_ExecuteQuery(sLanguageDBHandle, "SELECT ident FROM `%s` WHERE lang = %d AND ident NOT IN (SELECT ident FROM `%s` WHERE lang = %d) ORDER BY ident;", table, languageId, table, defaultId);
    if (result != DBResult:0)
    {
        for (new row = 0, rows = DB_GetRowCount(result); row < rows; row++, DB_SelectNextRow(result))
        {
            DB_GetFieldString(result, 0, identifier);
            PrintF("[pp-language] %s: `%s`:`%s` does not exist in the default language", sLanguages[languageId][E_LANG_CODE], table, identifier);
            problems++;
        }
        DB_FreeResultSet(result);
    }
    else PrintF("[pp-language] ERROR: Could not check table `%s` for language `%s`.", table, sLanguages[languageId][E_LANG_CODE]);
    return problems;
}

stock Language_Check()
{
    // Compares every language with the default language and logs missing identifiers,
    // identifiers the default language doesn't have, and different placeholders.
    // Returns: (int) Amount of problems found
    new defaultId = IsNull(sDefaultLanguage) ? LANGUAGE_INVALID_ID : Language_GetIDFromData(sDefaultLanguage);
    if (sLanguageDBHandle == SQLITE_INVALID_HANDLE || defaultId == LANGUAGE_INVALID_ID) return 0;

    new problems, DBResult:tables = DB_ExecuteQuery(sLanguageDBHandle, "SELECT name FROM sqlite_master WHERE type = 'table' ORDER BY name;");
    if (tables == DBResult:0) return 0;
    for (new row = 0, rows = DB_GetRowCount(tables), languageCount = Language_Count(); row < rows; row++, DB_SelectNextRow(tables))
    {
        new table[64];
        DB_GetFieldString(tables, 0, table);
        for (new i = 0; i < languageCount; i++)
        {
            if (i != defaultId) problems += Language_CheckTable(table, i, defaultId);
        }
    }
    DB_FreeResultSet(tables);
    PrintF("[pp-language] Language check finished: %d problem(s) found", problems);
    return problems;
}

// Returns an independent, unformatted PawnPlus string. Percent placeholders stay intact.
stock String:Language_Template(const languageCode[], const table[], const identifier[])
{
    if (!map_valid(sLanguageTemplateCache)) Language_ClearCache();
    new cacheLanguageId = Language_GetIDFromData(languageCode);
    if (cacheLanguageId == LANGUAGE_INVALID_ID) cacheLanguageId = Language_GetIDFromData(sDefaultLanguage);
    new cacheLanguage[3], cacheLanguageName[32];
    if (cacheLanguageId != LANGUAGE_INVALID_ID) Language_GetDataFromID(cacheLanguageId, cacheLanguage, cacheLanguageName);
    new String:key = str_format("%d:%s%d:%s%d:%s", strlen(cacheLanguage), cacheLanguage, strlen(table), table, strlen(identifier), identifier);
    if (map_has_str_s_key(sLanguageTemplateCache, key))
    {
        new String:cached = map_str_s_get_str_s(sLanguageTemplateCache, key);
        str_delete(key);
        return cached;
    }
    new output[LANGUAGE_MAX_CONTENT_LENGTH], bool:foundContent = false, DBResult:result;

    if (sLanguageDBHandle != SQLITE_INVALID_HANDLE)
    {
        result = DB_ExecuteQuery(sLanguageDBHandle, "SELECT content FROM `%s` WHERE ident = '%q' AND lang = %d;", table, identifier, Language_GetIDFromData(languageCode));
        if (result != DBResult:0)
        {
            if (DB_GetRowCount(result)) foundContent = DB_GetFieldString(result, 0, output);
            DB_FreeResultSet(result);
        }

        // A locale may be intentionally incomplete while it is being translated.  In
        // that case, use the server's default language rather than exposing pp-language's
        // diagnostic marker to the player.  Keep the marker when the identifier is also
        // absent from the default locale so genuinely invalid lookups remain visible.
        if (!foundContent && !IsNull(sDefaultLanguage) && strcmp(languageCode, sDefaultLanguage, true))
        {
            result = DB_ExecuteQuery(sLanguageDBHandle, "SELECT content FROM `%s` WHERE ident = '%q' AND lang = %d;", table, identifier, Language_GetIDFromData(sDefaultLanguage));
            if (result != DBResult:0)
            {
                if (DB_GetRowCount(result)) foundContent = DB_GetFieldString(result, 0, output);
                DB_FreeResultSet(result);
            }
        }
    }

    if (foundContent)
    {

        // Replace "\n" and "\t" (they are otherwise string literals)
        new findPos = 0;
        while ((findPos = strfind(output, "\\n", false, findPos)) != -1)
        {
            strdel(output, findPos, findPos + 2);
            strins(output, "\n", findPos);
        }
        findPos = 0;
        while ((findPos = strfind(output, "\\t", false, findPos)) != -1)
        {
            strdel(output, findPos, findPos + 2);
            strins(output, "\t", findPos);
        }
    }
    else format(output, sizeof(output), "[%s]%s:%s", languageCode, table, identifier);
    // Cache resolved templates only. Missing keys can be arbitrary and would
    // otherwise grow the cache for the lifetime of the script.
    if (foundContent) map_str_s_add_str(sLanguageTemplateCache, key, output);
    str_delete(key);
    return str_new(output);
}

// Formats a template with PawnPlus. Consumes the template and the argument list;
// on a formatting error the raw template is returned instead.
stock String:PPLanguage_FormatArguments(String:template, List:arguments, const table[], const identifier[])
{
    new result;
    new amx_err:error = pawn_try_call_native("str_format_s", result, "il", template, arguments);
    list_delete(arguments);
    if (error != amx_err_none)
    {
        printf("[pp-language] Formatting failed for %s:%s (error %d)", table, identifier, _:error);
        return template;
    }
    str_delete(template);
    return String:result;
}

// Dynamic APIs use PawnPlus formatting: positional placeholders, %S, variants,
// custom format selectors and locale directives. Returned strings follow normal
// PawnPlus temporary-string ownership; acquire/release to keep across callbacks.
stock String:Language_GetString(const languageCode[], const table[], const identifier[], AnyTag:...)
{
    new String:template = Language_Template(languageCode, table, identifier);
    return PPLanguage_FormatArguments(template, PP_GetArgumentReferences(3), table, identifier);
}

stock String:Player_Language_GetString(playerid, const table[], const identifier[], AnyTag:...)
{
    new String:template = Language_Template(Player_GetLanguage(playerid), table, identifier);
    return PPLanguage_FormatArguments(template, PP_GetArgumentReferences(3), table, identifier);
}

// Named values can be referenced by PawnPlus expressions in a trusted template.
// The caller owns the map; the formatting environment is restored even on error.
stock String:Language_FormatMap(const languageCode[], const table[], const identifier[], Map:values)
{
    new String:template = Language_Template(languageCode, table, identifier);
    pp_format_env_push(values);
    new result;
    new format_error_text[192];
    new amx_err:error = pawn_try_call_native_msg("str_format_s", result, format_error_text, sizeof(format_error_text), "i", template);
    pp_format_env_pop();
    if (error != amx_err_none)
    {
        printf("[pp-language] Named formatting failed for %s:%s: %s", table, identifier, format_error_text);
        return template;
    }
    str_delete(template);
    return String:result;
}

stock string:Language_Get(const string:languageCode[], const string:table[], const string:identifier[], OPEN_MP_TAGS:...)
{
    new output[LANGUAGE_MAX_CONTENT_LENGTH];
    new String:template = Language_Template(languageCode, table, identifier);
    str_get(template, output);
    new bool:hasPositions = PPLanguage_HasPositions(output);
    if (numargs() > 3 && hasPositions)
    {
        template = PPLanguage_FormatArguments(template, PP_GetArgumentReferences(3), table, identifier);
        str_get(template, output);
        str_delete(template);
        return output;
    }
    str_delete(template);
    if (numargs() > 3)
    {
        PP_Format(output, sizeof(output), output, 3);
    }
    else
    {
        // Some callers retrieve a localized format template and apply
        // its arguments in a surrounding format call.  Formatting it
        // here without variadic arguments corrupts placeholders such
        // as %s and %dh before that caller can use them.  Preserve
        // those templates, while retaining the existing conversion
        // of escaped literal percent signs (%%) for plain strings.
        new bool:has_format_specifier = hasPositions;
        for (new format_index = 0; !has_format_specifier && output[format_index] != '\0'; format_index++)
        {
            if (output[format_index] != '%') continue;
            if (output[format_index + 1] == '%')
            {
                format_index++;
                continue;
            }

            has_format_specifier = true;
            break;
        }

        if (!has_format_specifier)
        {
            format(output, sizeof(output), output);
        }
    }
    return output;
}

stock bool:Player_SetLanguage(const playerid, const string:language[])
{
    // Sets the language of a player
    //  `playerid`: Player to set the language for
    //  `language[]`: Language to set, using either language code or language name
    // Returns: (bool) true: Language was changed | false: Language wasn't changed: Language doesn't exist
    if (!IsPlayerConnected(playerid)) return false;

    new languageId = Language_GetIDFromData(language);
    if (languageId == LANGUAGE_INVALID_ID) return false;

    new languageCode[3], languageName[1], previousLanguage[3];
    Language_GetDataFromID(languageId, languageCode, languageName);
    format(previousLanguage, sizeof(previousLanguage), "%s", Player_GetLanguage(playerid));
    format(spLanguage[playerid], sizeof(spLanguage[]), languageCode);
    SetPVarString(playerid, LANGUAGE_PVAR_NAME, spLanguage[playerid]);
    CallRemoteFunction("__OnPlayerChangeLanguage", "d", playerid);
    if (strcmp(previousLanguage, languageCode, true)) CallRemoteFunction("OnPlayerLanguageChange", "d", playerid);
    return true;
}

stock bool:Player_HasSelectedLanguage(const playerid)
{
    // Checks if a player selected a language
    //  `playerid`: Player to check
    // Returns: (bool) true: Player has selected a language | false: Player did not select a language
    if (!IsNull(spLanguage[playerid])) return true;
    // The choice may have been made before this script was loaded.
    return IsPlayerConnected(playerid) && GetPVarType(playerid, LANGUAGE_PVAR_NAME) == PLAYER_VARTYPE_STRING;
}

stock string:Player_GetLanguage(const playerid)
{
    // Retrieves the language of a player
    //  `playerid`: Player to get the language from
    // Returns: (string) Language code of player, or the server's default language if no language was selected yet.
    if (!IsPlayerConnected(playerid)) return sDefaultLanguage;

    if (IsNull(spLanguage[playerid]))
    {
        if (GetPVarType(playerid, LANGUAGE_PVAR_NAME) == PLAYER_VARTYPE_STRING) GetPVarString(playerid, LANGUAGE_PVAR_NAME, spLanguage[playerid]);
        else return sDefaultLanguage;
    }
    return spLanguage[playerid];
}

// Format using the arguments of the function calling this helper.
stock string:PPLanguage_Forward(const language[], const table[], const identifier[], first)
{
    new output[LANGUAGE_MAX_CONTENT_LENGTH];
    format(output, sizeof(output), "%s", Language_Get(language, table, identifier));
    if (PPLanguage_HasPositions(output))
    {
        new List:arguments = PP_GetArgumentReferences(first, 2);
        // Without arguments the template is returned as is, like `%d` templates.
        if (!list_size(arguments))
        {
            list_delete(arguments);
            return output;
        }
        new String:text = PPLanguage_FormatArguments(str_new(output), arguments, table, identifier);
        str_get(text, output);
        str_delete(text);
        return output;
    }
    PP_Format(output, sizeof(output), output, first, 2);
    return output;
}

stock string:Player_Language_Get(const playerid, const string:table[], const string:identifier[], OPEN_MP_TAGS:...)
{
    // Retrieves a string from the language database, formats it (if needed) and returns it
    //  `playerid`: Player to retrieve the string for (used to determine what language to fetch)
    //  `table[]`: Table to get the content from
    //  `identifier[]`: Identifier from given table to retrieve
    //  `OPEN_MP_TAGS:...` (optional) Used for formatting format specifiers used in retrieved content (formatted by PP_Format)
    // Returns: (string) Retrieved, formatted language string
    //         Missing entries fall back to the server's default language. If the
    //         entry is also missing there, returns `[languageCode]table:identifier`.
    return PPLanguage_Forward(Player_GetLanguage(playerid), table, identifier, 3);
}

stock bool:SendClientLanguageMessage(const playerid, const colour, const string:table[], const string:identifier[], OPEN_MP_TAGS:...)
{
    // Sends a client message to a player using the language system
    //  `playerid`: Player to send the message to
    //  `colour`: Colour of the message
    //  `table[]`: Table to get the content from
    //  `identifier[]`: Identifier from given table to retrieve
    //  `OPEN_MP_TAGS:...` (optional) Used for formatting format specifiers used in retrieved content (formatted by PP_Format)
    // Returns: (bool) Output of SendClientMessage (thus true: message sent, false: message not sent, player not connected)
    return SendClientMessage(playerid, colour, PPLanguage_Forward(Player_GetLanguage(playerid), table, identifier, 4));
}

stock bool:SendClientLanguageString(const playerid, const colour, const string:table[], const string:identifier[], AnyTag:...)
{
    // Same as SendClientLanguageMessage, but the content is formatted by PawnPlus ({0:S}, %S, variants, ...)
    //  `playerid`: Player to send the message to
    //  `colour`: Colour of the message
    //  `table[]`: Table to get the content from
    //  `identifier[]`: Identifier from given table to retrieve
    //  `AnyTag:...` (optional) Used for formatting the retrieved content
    // Returns: (bool) Output of SendClientMessage (thus true: message sent, false: message not sent, player not connected)
    new String:template = Language_Template(Player_GetLanguage(playerid), table, identifier);
    new String:text = PPLanguage_FormatArguments(template, PP_GetArgumentReferences(4), table, identifier);
    new output[LANGUAGE_MAX_CONTENT_LENGTH];
    str_get(text, output);
    str_delete(text);
    return SendClientMessage(playerid, colour, "%s", output);
}

stock bool:SendClientLanguageMessageToAll(const colour, const string:table[], const string:identifier[], OPEN_MP_TAGS:...)
{
    // Sends a client message to all players using the language system
    //  `colour`: Colour of the message
    //  `table[]`: Table to get the content from
    //  `identifier[]`: Identifier from given table to retrieve
    //  `OPEN_MP_TAGS:...` (optional) Used for formatting format specifiers used in retrieved content (formatted by PP_Format)
    // Returns: (bool) Always returns true
    new fetchedData[LANGUAGES_MAX][LANGUAGE_MAX_CONTENT_LENGTH];

    // Note that I didn't use array size 128 (which is limit for text output in open.mp)
    // Some people may have a script that breaks longer messages in multiple messages, so that's why
    for (new i = 0; i < LANGUAGES_MAX; i++)
    {
        if (IsNull(sLanguages[i][E_LANG_NAME])) break;

        format(fetchedData[i], LANGUAGE_MAX_CONTENT_LENGTH, "%s", PPLanguage_Forward(sLanguages[i][E_LANG_CODE], table, identifier, 3));
    }

    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (!IsPlayerConnected(i)) continue;

        new languageId = Language_GetIDFromData(Player_GetLanguage(i));
        if (languageId == LANGUAGE_INVALID_ID) languageId = Language_GetIDFromData(sDefaultLanguage);
        if (languageId == LANGUAGE_INVALID_ID) continue;

        SendClientMessage(i, colour, fetchedData[languageId]);
    }
    return true;
}

stock bool:SendClientLanguageStringToAll(const colour, const string:table[], const string:identifier[], AnyTag:...)
{
    // Same as SendClientLanguageMessageToAll, but the content is formatted by PawnPlus ({0:S}, %S, variants, ...)
    //  `colour`: Colour of the message
    //  `table[]`: Table to get the content from
    //  `identifier[]`: Identifier from given table to retrieve
    //  `AnyTag:...` (optional) Used for formatting the retrieved content
    // Returns: (bool) Always returns true
    new defaultId = Language_GetIDFromData(sDefaultLanguage), output[LANGUAGE_MAX_CONTENT_LENGTH];
    for (new i = 0, languageCount = Language_Count(); i < languageCount; i++)
    {
        new bool:formatted = false;
        for (new playerid = 0; playerid < MAX_PLAYERS; playerid++)
        {
            if (!IsPlayerConnected(playerid)) continue;

            new languageId = Language_GetIDFromData(Player_GetLanguage(playerid));
            if (languageId == LANGUAGE_INVALID_ID) languageId = defaultId;
            if (languageId != i) continue;

            // Only format languages that are in use, and only once.
            if (!formatted)
            {
                new String:template = Language_Template(sLanguages[i][E_LANG_CODE], table, identifier);
                new String:text = PPLanguage_FormatArguments(template, PP_GetArgumentReferences(3), table, identifier);
                str_get(text, output);
                str_delete(text);
                formatted = true;
            }
            SendClientMessage(playerid, colour, "%s", output);
        }
    }
    return true;
}

stock bool:ShowPlayerLanguageDialog(const playerid, const dialogid, const DIALOG_STYLE:style, const string:table[], const string:title[], const string:body[], const string:button1[], const string:button2[] = "", OPEN_MP_TAGS:...)
{
    // Shows a dialog to a player using the language system
    //  `playerid`: Player to show the dialog to
    //  `dialogid`: Dialog ID, as used in OnDialogResponse
    //  `style`: Style of the dialog
    //  `table[]`: Table to get all of the content from
    //  `title[]`, `body[]`, `button1[]`: Identifiers from given table to retrieve
    //  `button2[]`: (optional) Identifier of the second button. Leave empty to hide that button
    //  `OPEN_MP_TAGS:...` (optional) Used for formatting format specifiers used in the body (formatted by PP_Format)
    // Returns: (bool) Output of ShowPlayerDialog (thus true: dialog shown, false: player not connected)
    new content[LANGUAGE_MAX_CONTENT_LENGTH], secondButton[64];
    format(content, sizeof(content), "%s", PPLanguage_Forward(Player_GetLanguage(playerid), table, body, 8));
    if (!IsNull(button2)) format(secondButton, sizeof(secondButton), "%s", Player_Language_Get(playerid, table, button2));
    return ShowPlayerDialog(
        playerid,
        dialogid,
        style,
        Player_Language_Get(playerid, table, title),
        "%s",
        Player_Language_Get(playerid, table, button1),
        secondButton,
        content
    );
}

stock PlayerTextDrawLanguageString(const playerid, PlayerText:textid, const string:table[], const string:identifier[], OPEN_MP_TAGS:...)
{
    // Sets a player-textdraw string using the language system
    //  `playerid`: Player who owns the textdraw
    //  `textid`: The PlayerTextDraw to set the string for
    //  `table[]`: Table to get the content from
    //  `identifier[]`: Identifier from given table to retrieve
    //  `OPEN_MP_TAGS:...` (optional) Used for formatting format specifiers used in retrieved content (formatted by PP_Format)
    // Returns: Always returns 1
    PlayerTextDrawSetString(playerid, textid, PPLanguage_Forward(Player_GetLanguage(playerid), table, identifier, 4));
    return 1;
}

stock TextDrawLanguageStringForPlayer(const playerid, Text:textid, const string:table[], const string:identifier[], OPEN_MP_TAGS:...)
{
    // Sets a textdraw string for a specific player using the language system
    //  `playerid`: Player to show the textdraw to
    //  `textid`: The TextDraw to set the string for
    //  `table[]`: Table to get the content from
    //  `identifier[]`: Identifier from given table to retrieve
    //  `OPEN_MP_TAGS:...` (optional) Used for formatting format specifiers used in retrieved content (formatted by PP_Format)
    // Returns: Always returns 1
    TextDrawSetStringForPlayer(textid, playerid, PPLanguage_Forward(Player_GetLanguage(playerid), table, identifier, 4));
    return 1;
}

stock PlayerText:CreatePlayerLanguageTextDraw(const playerid, Float:x, Float:y, const string:table[], const string:identifier[], OPEN_MP_TAGS:...)
{
    // Creates a player-textdraw using the language system
    //  `playerid`: Player to create the textdraw for
    //  `Float:x`: X-Coordinate
    //  `Float:y`: Y-Coordinate
    //  `table[]`: Table to get the content from
    //  `identifier[]`: Identifier from given table to retrieve
    //  `OPEN_MP_TAGS:...` (optional) Used for formatting format specifiers used in retrieved content (formatted by PP_Format)
    // Returns: PlayerText:The ID of the created textdraw
    return CreatePlayerTextDraw(playerid, x, y, PPLanguage_Forward(Player_GetLanguage(playerid), table, identifier, 5));
}

stock bool:GameLanguageTextForPlayer(const playerid, const string:table[], const string:identifier[], const time, const style, OPEN_MP_TAGS:...)
{
    // Sends a game text to a player using the language system
    //  `playerid`: Player to to show the gametext for
    //  `table[]`: Table to get the content from
    //  `identifier[]`: Identifier from given table to retrieve
    //  `time`: The duration of the text being shown in milliseconds
    //  `style`: The style of text to be displayed
    //  `OPEN_MP_TAGS:...` (optional) Used for formatting format specifiers used in retrieved content (formatted by PP_Format)
    // Returns: (bool) output of GameTextForPlayer(), thus true: Function executed or false: Player not connected or string (retrieved from table:identifier) is null
    return bool:GameTextForPlayer(playerid, PPLanguage_Forward(Player_GetLanguage(playerid), table, identifier, 5), time, style);
}

stock void:GameLanguageTextForAll(const string:table[], const string:identifier[], const time, const style, OPEN_MP_TAGS:...)
{
    // Shows a game text to all players using the language system
    //  `table[]`: Table to get the content from
    //  `identifier[]`: Identifier from given table to retrieve
    //  `time`: The duration of the text being shown in milliseconds
    //  `style`: The style of text to be displayed
    //  `OPEN_MP_TAGS:...` (optional) Used for formatting format specifiers used in retrieved content (formatted by PP_Format)
    // Returns: Nothing
    new fetchedData[LANGUAGES_MAX][LANGUAGE_MAX_CONTENT_LENGTH];

    // Default LANGUAGE_MAX_CONTENT_LENGTH may be too much for a gametext.
    // Since I couldn't find limits on gametext lengths (except using colour codes beyond the 255th character may crash a client), just going with LANGUAGE_MAX_CONTENT_LENGTH
    for (new i = 0; i < LANGUAGES_MAX; i++)
    {
        if (IsNull(sLanguages[i][E_LANG_NAME])) break;

        format(fetchedData[i], LANGUAGE_MAX_CONTENT_LENGTH, "%s", PPLanguage_Forward(sLanguages[i][E_LANG_CODE], table, identifier, 4));
    }

    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (!IsPlayerConnected(i)) continue;

        new languageId = Language_GetIDFromData(Player_GetLanguage(i));
        if (languageId == LANGUAGE_INVALID_ID) languageId = Language_GetIDFromData(sDefaultLanguage);
        if (languageId == LANGUAGE_INVALID_ID) continue;

        GameTextForPlayer(i, fetchedData[languageId], time, style);
    }
}

stock bool:SendPlayerLanguageMessageToAll(const senderid, const string:table[], const string:identifier[], OPEN_MP_TAGS:...)
{
    // Sends a message in the name of a player to all other players on the server using the language system
    //  `senderid`: The ID of the sender. If invalid, the message will not be sent
    //  `table[]`: Table to get the content from
    //  `identifier[]`: Identifier from given table to retrieve
    //  `OPEN_MP_TAGS:...` (optional) Used for formatting format specifiers used in retrieved content (formatted by PP_Format)
    // Returns: Always returns true
    new fetchedData[LANGUAGES_MAX][LANGUAGE_MAX_CONTENT_LENGTH];

    for (new i = 0; i < LANGUAGES_MAX; i++)
    {
        if (IsNull(sLanguages[i][E_LANG_NAME])) break;

        format(fetchedData[i], LANGUAGE_MAX_CONTENT_LENGTH, "%s", PPLanguage_Forward(sLanguages[i][E_LANG_CODE], table, identifier, 3));
    }

    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (!IsPlayerConnected(i)) continue;

        new languageId = Language_GetIDFromData(Player_GetLanguage(i));
        if (languageId == LANGUAGE_INVALID_ID) languageId = Language_GetIDFromData(sDefaultLanguage);
        if (languageId == LANGUAGE_INVALID_ID) continue;

        SendPlayerMessageToPlayer(i, senderid, fetchedData[languageId]);
    }
    return true;
}

stock bool:SendPlayerLanguageMessageToPlayer(const playerid, const senderid, const string:table[], const string:identifier[], OPEN_MP_TAGS:...)
{
    // Sends a message in the name of a player to another player on the server using the language system
    //  `playerid`: The ID of the player who will receive the message.
    //  `senderid`: The ID of the sender. If invalid, the message will not be sent
    //  `table[]`: Table to get the content from
    //  `identifier[]`: Identifier from given table to retrieve
    //  `OPEN_MP_TAGS:...` (optional) Used for formatting format specifiers used in retrieved content (formatted by PP_Format)
    // Returns: Output of SendPlayerMessageToPlayer(), thus true: function executed successfully or false: Failed ot execute (specified player does not exist)
    return SendPlayerMessageToPlayer(playerid, senderid, PPLanguage_Forward(Player_GetLanguage(playerid), table, identifier, 4));
}

// native PlayerText3D:CreatePlayer3DTextLabel(playerid, const text[], colour, Float:x, Float:y, Float:z, Float:drawDistance, parentPlayerid = INVALID_PLAYER_ID, parentVehicleid = INVALID_VEHICLE_ID, bool:testLOS = false, OPEN_MP_TAGS:...);
// native bool:UpdatePlayer3DTextLabelText(playerid, PlayerText3D:textid, colour, const text[], OPEN_MP_TAGS:...);
stock PlayerText3D:CreatePlayer3DLanguageTextLabel(
    const playerid,
    const string:table[],
    const string:identifier[],
    const colour,
    const Float:x,
    const Float:y,
    const Float:z,
    const Float:drawDistance,
    const parentPlayerid = INVALID_PLAYER_ID,
    const parentVehicleid = INVALID_VEHICLE_ID,
    const bool:testLOS = false,
    OPEN_MP_TAGS:...
)
{
    // Creates a 3D text label for a specific player using the language system
    //  `playerid`: The ID of the player to create the 3D text label for
    //  `table[]`: Table to get the content from
    //  `identifier[]`: Identifier from given table to retrieve
    //  `colour`: The text colour
    //  `Float:x`: X coordinate (or offset if attached)
    //  `Float:y`: Y coordinate (or offset if attached)
    //  `Float:z`: Z coordinate (or offset if attached)
    //  `Float:drawDistance`: The distance where you are able to see the 3D Text Label
    //  `parentPlayerid`: The player you want to attach the 3D Text Label to (None: INVALID_PLAYER_ID)
    //  `parentVehicleid`: The vehicle you want to attach the 3D Text Label to (None: INVALID_VEHICLE_ID)
    //  `testLOS`: Test the line of sight (true) so this text can't be seen through walls - or not (false)
    //  `OPEN_MP_TAGS:...` (optional) Used for formatting format specifiers used in retrieved content (formatted by PP_Format)
    // Returns: Output of CreatePlayer3DTextLabel(): ID of the newly created label or INVALID_3DTEXT_ID if the Player 3D Text Label limit (MAX_3DTEXT_PLAYER) was reached
    return CreatePlayer3DTextLabel(playerid, PPLanguage_Forward(Player_GetLanguage(playerid), table, identifier, 11), colour, x, y, z, drawDistance, parentPlayerid, parentVehicleid, testLOS);
}

stock bool:UpdatePlayer3DLanguageTextLabelText(const playerid, const PlayerText3D:textid, const colour, const string:table[], const string:identifier[], OPEN_MP_TAGS:...)
{
    // Updates a player 3D Text Label's text and colour using the language system
    //  `playerid`: The ID of the player for which the 3D Text Label was created
    //  `textid`: The 3D Text Label you want to update
    //  `colour`: The color the 3D Text Label should have from now on
    //  `table[]`: Table to get the content from
    //  `identifier[]`: Identifier from given table to retrieve
    //  `OPEN_MP_TAGS:...` (optional) Used for formatting format specifiers used in retrieved content (formatted by PP_Format)
    // Returns: Always return true
    UpdatePlayer3DTextLabelText(playerid, textid, colour, PPLanguage_Forward(Player_GetLanguage(playerid), table, identifier, 5));
    return true;
}

stock void:Player_SelectLanguage(const playerid)
{
    // Shows dialog with available languages. When selected, change player's language to that language.
    // If only one language is available, language is set to that language.
    //   `playerid`: Player to show the dialog to
    // Returns: Nothing
    if (!IsPlayerConnected(playerid)) return;

    new languageCount = Language_Count();
    if (languageCount > 1)
    {
        new dialogStr[64 * LANGUAGES_MAX];
        for (new i = 0; i < languageCount; i++)
        {
            new languageCode[3], languageName[32];
            if (Language_GetDataFromID(
                    i,
                    languageCode,
                    languageName
                )) format(dialogStr, sizeof(dialogStr), "%s- %s (%s)%s", dialogStr, languageCode, languageName, ((i == languageCount - 1) ? "" : "\n"));
        }

        ShowPlayerDialog(
            playerid,
            DIALOG_SELECT_LANGUAGE,
            DIALOG_STYLE_LIST,
            Player_Language_Get(playerid, DEFAULT_MESSAGES_FILE_NAME, "DIALOG_TITLE"),
            dialogStr,
            Player_Language_Get(playerid, DEFAULT_MESSAGES_FILE_NAME, "DIALOG_BUTTON_SELECT"),
            Player_Language_Get(playerid, DEFAULT_MESSAGES_FILE_NAME, "DIALOG_BUTTON_CANCEL")
        );
    }
    else
    {
        Player_SetLanguage(playerid, sDefaultLanguage);
        CallRemoteFunction("OnPlayerSelectLanguage", "dd", playerid, -1);
    }
}

/*-- Callbacks --*/
forward OnPlayerSelectLanguage(playerid, response);
forward OnPlayerLanguageChange(playerid);

#if defined FILTERSCRIPT
    hook OnFilterScriptInit()
#else
    hook OnGameModeInit()
#endif
{
    LanguageDB_Build();

    if (Language_Count() == 0)
    {
        PrintF("\n<!> <!> <!> <!> <!> <!> <!> No languages have been added!\n");
    }

    return 0;
}

hook OnDialogResponse(playerid, dialogid, response, listitem, inputtext[])
{
    if (dialogid == DIALOG_SELECT_LANGUAGE)
    {
        if (response)
        {
            new languageCode[3], languageName[32];
            Language_GetDataFromID(listitem, languageCode, languageName);
            Player_SetLanguage(playerid, languageCode);
            SendClientLanguageMessage(playerid, -1, DEFAULT_MESSAGES_FILE_NAME, "MSG_SELECTED_LANGUAGE", languageName);
        }
        CallRemoteFunction("OnPlayerSelectLanguage", "dd", playerid, response);
        return 1;
    }

    return 0;
}

hook OnPlayerDisconnect(playerid, reason)
{
    spLanguage[playerid][0] = EOS;

    return 0;
}

#if defined FILTERSCRIPT
    hook OnFilterScriptExit()
#else
    hook OnGameModeExit()
#endif
{
    if (map_valid(sLanguageTemplateCache)) map_delete(sLanguageTemplateCache);
    sLanguageTemplateCache = Map:0;
    LanguageDB_Close();
    return 0;
}
