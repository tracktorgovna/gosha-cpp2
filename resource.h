#pragma once

#define IDR_MAINMENU        100
#define IDD_EMAIL           101
#define IDD_BYID            102

#define ID_MENU_ADD         201
#define ID_MENU_DELETE      202
#define ID_MENU_INCREMENT   203
#define ID_MENU_CLEAR       204
#define ID_MENU_APPLE       211
#define ID_MENU_BANK        212
#define ID_MENU_EXPORT      221
#define ID_MENU_EXIT        231

#define IDC_LISTVIEW        301
#define IDC_STATUSBAR       302

#define IDC_INPUT           401

// Win32 constants for windres
#ifndef DS_SETFONT
#define DS_SETFONT          0x0040
#define DS_MODALFRAME       0x0080
#define DS_CENTER           0x0800
#define WS_POPUP            0x80000000L
#define WS_CAPTION          0x00C00000L
#define WS_SYSMENU          0x00080000L
#define ES_AUTOHSCROLL      0x0080L
#define IDC_STATIC          (-1)
#define IDOK                1
#define IDCANCEL            2
#endif
