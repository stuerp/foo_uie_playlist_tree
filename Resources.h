
/** $VER: Resources.h (2026.12.21) P. Stuer **/

#pragma once

#define TOSTRING_IMPL(x) #x
#define TOSTRING(x) TOSTRING_IMPL(x)

#define NUM_FILE_MAJOR          1
#define NUM_FILE_MINOR          6
#define NUM_FILE_PATCH          0
#define NUM_FILE_PRERELEASE     0

#define NUM_PRODUCT_MAJOR       1
#define NUM_PRODUCT_MINOR       6
#define NUM_PRODUCT_PATCH       0
#define NUM_PRODUCT_PRERELEASE  0

#define STR_PRERELEASE          "-alpha2"

/** Component specific **/

#define STR_COMPONENT_NAME          "Playlist Tree"
#define STR_COMPONENT_VERSION       TOSTRING(NUM_FILE_MAJOR) "." TOSTRING(NUM_FILE_MINOR) "." TOSTRING(NUM_FILE_PATCH) "." TOSTRING(NUM_FILE_PRERELEASE) STR_PRERELEASE
#define STR_COMPONENT_BASENAME      "foo_uie_playlist_tree"
#define STR_COMPONENT_FILENAME      STR_COMPONENT_BASENAME ".dll"
#define STR_COMPONENT_COMPANY_NAME  ""
#define STR_COMPONENT_COPYRIGHT     "Copyright (c) 2026 P. Stuer. All rights reserved."
#define STR_COMPONENT_COMMENTS      ""
#define STR_COMPONENT_DESCRIPTION   "A user interface element to organize playlists using a treeview"
#define STR_COMPONENT_COMMENT       ""
#define STR_COMPONENT_URL           "https://github.com/stuerp/" STR_COMPONENT_BASENAME

/** Generic **/

#define STR_COMPANY_NAME            TEXT(STR_COMPONENT_COMPANY_NAME)
#define STR_INTERNAL_NAME           TEXT(STR_COMPONENT_NAME)
#define STR_COMMENTS                TEXT(STR_COMPONENT_COMMENTS)
#define STR_COPYRIGHT               TEXT(STR_COMPONENT_COPYRIGHT)

#define STR_FILE_NAME               TEXT(STR_COMPONENT_FILENAME)
#define STR_FILE_VERSION            TEXT(STR_COMPONENT_VERSION)
#define STR_FILE_DESCRIPTION        TEXT(STR_COMPONENT_DESCRIPTION)

#define STR_PRODUCT_NAME            STR_INTERNAL_NAME
#define STR_PRODUCT_VERSION         TEXT(TOSTRING(NUM_PRODUCT_MAJOR)) TEXT(".") TEXT(TOSTRING(NUM_PRODUCT_MINOR)) TEXT(".") TEXT(TOSTRING(NUM_PRODUCT_PATCH)) TEXT(".") TEXT(TOSTRING(NUM_PRODUCT_PRERELEASE)) TEXT(STR_PRERELEASE)

#define STR_ABOUT_NAME              STR_INTERNAL_NAME
#define STR_ABOUT_WEB               TEXT(STR_COMPONENT_URL)

#define STR_ABOUT_EMAIL             TEXT("mailto:peter.stuer@outlook.com")

/** Window **/

#define GUID_UI_ELEMENT             { 0x91b12d45, 0xa6e4, 0x462b, { 0xaa, 0xd8, 0x04, 0x67, 0xab, 0x48, 0x1a, 0xa2 } }
#define GUID_PREFERENCES            { 0xd4ea153a, 0x8c25, 0x4ef3, { 0xaf, 0xc8, 0xf3, 0x1b, 0x5f, 0x48, 0x1b, 0xde } }
#define STR_WINDOW_CLASS_NAME       STR_COMPONENT_BASENAME "_{54B8006E-CFE2-4AE1-BCDD-DFD0DF91D2BB}"

/** Controls **/

#define IDC_TREEVIEW        1
#define IDC_EDITBOX         2

/** Configuration **/

#define IDD_PREFERENCES     101

/** Resources **/

#define IDM_CONTEXT_MENU        1

#define IDM_NEW_FOLDER          10
#define IDM_NEW_PLAYLIST        11

#define IDM_RENAME              20
#define IDM_REMOVE              21
#define IDM_FROZEN              22

#define IDM_LOCK_ADD_ITEMS      30
#define IDM_LOCK_REMOVE_ITEMS   31
#define IDM_LOCK_REORDER_ITEMS  32
#define IDM_LOCK_REPLACE_ITEMS  33

#define IDM_LOCK_RENAME         34
#define IDM_LOCK_REMOVE         35
#define IDM_LOCK_DEFAULT_ACTION 36

#define IDM_LOCK_ALL            37
#define IDM_LOCK_NONE           39

#define IDM_SORT                50
#define IDM_PREFERENCES         51

#define IDM_LOAD                60
#define IDM_SAVE                61
#define IDM_SAVE_ALL            62

#define IDM_AUTOPLAYLIST        70

#define IDM_IMPORT              80
#define IDM_EXPORT              81

#define IDM_CLEAR_HISTORY       1000
#define IDM_HISTORY             (IDM_CLEAR_HISTORY + 1)

#define IDM_PLAYLIST            2000
