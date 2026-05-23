#define UNICODE
#define _UNICODE
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <commctrl.h>
#include <fstream>
#include <string>
#include <vector>
#include "resource.h"
#include "Database.hpp"
#include "PhishLogic.hpp"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(linker, "\"/manifestdependency:type='win32' \
name='Microsoft.Windows.Common-Controls' version='6.0.0.0' \
processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

// ============================================================
// String helpers
// ============================================================
static std::wstring ToWide(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring w(n - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], n);
    return w;
}
static std::string ToUTF8(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s(n - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], n, nullptr, nullptr);
    return s;
}

// ============================================================
// Globals
// ============================================================
static HWND hMain, hListView, hStatusBar;
static PhishDB*    g_db     = nullptr;
static PhishEngine* g_engine = nullptr;
static std::wstring g_exeDir;

static void SetStatus(const std::wstring& msg) {
    SendMessage(hStatusBar, SB_SETTEXT, 0, (LPARAM)msg.c_str());
}

// ============================================================
// ListView helpers
// ============================================================
static void LV_Clear(HWND hLV) {
    ListView_DeleteAllItems(hLV);
    while (ListView_DeleteColumn(hLV, 0)) {}
}
static void LV_AddCol(HWND hLV, int i, const wchar_t* text, int w) {
    LVCOLUMN c = {};
    c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    c.iSubItem = i; c.pszText = (LPWSTR)text; c.cx = w;
    ListView_InsertColumn(hLV, i, &c);
}
static void LV_AddRow(HWND hLV, int row, std::vector<std::wstring> cols) {
    LVITEM item = {};
    item.mask = LVIF_TEXT; item.iItem = row;
    item.pszText = (LPWSTR)cols[0].c_str();
    ListView_InsertItem(hLV, &item);
    for (int i = 1; i < (int)cols.size(); i++)
        ListView_SetItemText(hLV, row, i, (LPWSTR)cols[i].c_str());
}

// ============================================================
// Refresh victim list
// ============================================================
static void RefreshList() {
    LV_Clear(hListView);
    LV_AddCol(hListView, 0, L"ID",      55);
    LV_AddCol(hListView, 1, L"Email",  280);
    LV_AddCol(hListView, 2, L"Клики",   65);
    LV_AddCol(hListView, 3, L"Обновлено", 175);
    auto victims = g_db->get_all_victims();
    int row = 0;
    for (auto& v : victims)
        LV_AddRow(hListView, row++, {
            ToWide(std::to_string(v.id)),
            ToWide(v.email),
            ToWide(std::to_string(v.click_count)),
            ToWide(v.last_seen)
        });
    SetStatus(L"  Записей: " + ToWide(std::to_string(victims.size())));
}

// ============================================================
// Open file with default app
// ============================================================
static void OpenFile(const std::wstring& path) {
    ShellExecuteW(nullptr, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

// ============================================================
// Dialog: single text input
// ============================================================
static std::wstring g_dlgInput;

static INT_PTR CALLBACK InputDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM) {
    switch (msg) {
    case WM_INITDIALOG:
        SetFocus(GetDlgItem(hDlg, IDC_INPUT));
        return FALSE;
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            wchar_t buf[512];
            GetDlgItemText(hDlg, IDC_INPUT, buf, 512);
            g_dlgInput = buf;
            EndDialog(hDlg, IDOK);
        } else if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(hDlg, IDCANCEL);
        }
        break;
    }
    return FALSE;
}

static std::wstring AskInput(UINT dlgId, const wchar_t* caption) {
    g_dlgInput.clear();
    HWND hDlg = CreateDialog(GetModuleHandle(nullptr), MAKEINTRESOURCE(dlgId), hMain, InputDlgProc);
    SetWindowText(hDlg, caption);
    INT_PTR r = DialogBox(GetModuleHandle(nullptr), MAKEINTRESOURCE(dlgId), hMain, InputDlgProc);
    if (r == IDOK) return g_dlgInput;
    return {};
}

// ============================================================
// Main window procedure
// ============================================================
static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        HINSTANCE hInst = ((CREATESTRUCT*)lParam)->hInstance;

        hListView = CreateWindowEx(0, WC_LISTVIEW, L"",
            WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SHOWSELALWAYS,
            0, 0, 0, 0, hwnd, (HMENU)(UINT_PTR)IDC_LISTVIEW, hInst, nullptr);
        ListView_SetExtendedListViewStyle(hListView,
            LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_HEADERDRAGDROP);

        hStatusBar = CreateWindowEx(0, STATUSCLASSNAME, nullptr,
            WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
            0, 0, 0, 0, hwnd, (HMENU)(UINT_PTR)IDC_STATUSBAR, hInst, nullptr);

        RefreshList();
        return 0;
    }

    case WM_SIZE: {
        SendMessage(hStatusBar, WM_SIZE, wParam, lParam);
        RECT rc, sbrc;
        GetClientRect(hwnd, &rc);
        GetWindowRect(hStatusBar, &sbrc);
        MoveWindow(hListView, 0, 0, rc.right, rc.bottom - (sbrc.bottom - sbrc.top), TRUE);
        return 0;
    }

    case WM_COMMAND:
        switch (LOWORD(wParam)) {

        case ID_MENU_ADD: {
            std::wstring email = AskInput(IDD_EMAIL, L"Добавить запись");
            if (email.empty()) break;
            if (g_engine->run_add_target(ToUTF8(email)))
                SetStatus(L"  " + ToWide(g_engine->get_log()));
            else
                MessageBox(hwnd, ToWide(g_engine->get_log()).c_str(), L"Ошибка", MB_OK | MB_ICONWARNING);
            RefreshList();
            break;
        }

        case ID_MENU_INCREMENT: {
            std::wstring sid = AskInput(IDD_BYID, L"Инкремент счётчика");
            if (sid.empty()) break;
            int id = 0;
            try { id = std::stoi(ToUTF8(sid)); } catch (...) { break; }
            if (g_db->add_click(id))
                SetStatus(L"  Счётчик обновлён (ID " + sid + L")");
            else
                MessageBox(hwnd, ToWide(g_db->get_last_error()).c_str(), L"Ошибка", MB_OK | MB_ICONERROR);
            RefreshList();
            break;
        }

        case ID_MENU_DELETE: {
            std::wstring sid = AskInput(IDD_BYID, L"Удалить запись");
            if (sid.empty()) break;
            int id = 0;
            try { id = std::stoi(ToUTF8(sid)); } catch (...) { break; }
            if (g_db->delete_victim(id))
                SetStatus(L"  Запись удалена (ID " + sid + L")");
            else
                MessageBox(hwnd, ToWide(g_db->get_last_error()).c_str(), L"Ошибка", MB_OK | MB_ICONERROR);
            RefreshList();
            break;
        }

        case ID_MENU_CLEAR: {
            int r = MessageBox(hwnd,
                L"Удалить все записи из базы данных?",
                L"Подтверждение", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
            if (r == IDYES) {
                g_db->clear_all_victims();
                SetStatus(L"  База очищена.");
                RefreshList();
            }
            break;
        }

        case ID_MENU_APPLE: {
            std::wstring email = AskInput(IDD_EMAIL, L"Apple ID — введите email");
            if (email.empty()) break;
            std::string html = g_engine->generate_apple_template(ToUTF8(email));
            std::wstring path = g_exeDir + L"trap_apple.html";
            std::ofstream out(ToUTF8(path));
            if (out.is_open()) {
                out << html;
                out.close();
                SetStatus(L"  Шаблон создан: trap_apple.html");
                OpenFile(path);
            }
            break;
        }

        case ID_MENU_BANK: {
            std::wstring path = g_exeDir + L"trap_bank.html";
            if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) {
                SetStatus(L"  Открываю trap_bank.html...");
                OpenFile(path);
            } else {
                MessageBox(hwnd,
                    L"Файл trap_bank.html не найден рядом с программой.",
                    L"Ошибка", MB_OK | MB_ICONWARNING);
            }
            break;
        }

        case ID_MENU_EXPORT: {
            std::wstring path = g_exeDir + L"report.txt";
            g_engine->export_report(ToUTF8(path));
            SetStatus(L"  Отчёт сохранён: report.txt");
            OpenFile(path);
            break;
        }

        case ID_MENU_EXIT:
            DestroyWindow(hwnd);
            break;
        }
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

// ============================================================
// Entry point
// ============================================================
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES };
    InitCommonControlsEx(&icc);

    // Exe directory
    wchar_t exePath[MAX_PATH];
    GetModuleFileName(nullptr, exePath, MAX_PATH);
    wchar_t* slash = wcsrchr(exePath, L'\\');
    if (slash) *(slash + 1) = L'\0';
    g_exeDir = exePath;

    std::string dbPath = ToUTF8(g_exeDir + L"phishing_campaign.db");
    PhishDB    db(dbPath);
    PhishEngine engine(db);
    g_db     = &db;
    g_engine = &engine;

    if (!db.init_tables()) {
        MessageBox(nullptr, ToWide(db.get_last_error()).c_str(),
            L"Ошибка БД", MB_OK | MB_ICONERROR);
        return 1;
    }

    WNDCLASSEX wc    = {};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = MainWndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszMenuName  = MAKEINTRESOURCE(IDR_MAINMENU);
    wc.lpszClassName = L"PhishMgrWnd";
    wc.hIcon         = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hIconSm       = LoadIcon(nullptr, IDI_APPLICATION);
    RegisterClassEx(&wc);

    hMain = CreateWindowEx(0, L"PhishMgrWnd",
        L"Phishing Campaign Manager",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 680, 460,
        nullptr, nullptr, hInst, nullptr);

    ShowWindow(hMain, nCmdShow);
    UpdateWindow(hMain);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}
