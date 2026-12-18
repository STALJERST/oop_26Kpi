#include "param_dialog.h"
#include <algorithm>
#include <cstdlib>
#include <cwchar>
#include <cwctype>
#include <string>

namespace {
    constexpr int IDC_EDIT_N   = 5001;
    constexpr int IDC_EDIT_MIN = 5002;
    constexpr int IDC_EDIT_MAX = 5003;

#pragma pack(push, 4)
    struct ParamDlgTemplate {
        DLGTEMPLATE tmpl;
        WORD menu;
        WORD windowClass;
        wchar_t title[48];
    };
#pragma pack(pop)

    std::wstring getEditString(HWND hDlg, int id) {
        HWND hEdit = GetDlgItem(hDlg, id);
        int len = GetWindowTextLengthW(hEdit);
        if (len <= 0) return L"";
        std::wstring s(len, L'\0');
        GetWindowTextW(hEdit, &s[0], len + 1);
        return s;
    }

    bool parseIntStrict(const std::wstring& raw, int& outVal) {
        std::wstring s = raw;
        while (!s.empty() && iswspace(s.front())) s.erase(s.begin());
        while (!s.empty() && iswspace(s.back())) s.pop_back();
        if (s.empty()) return false;

        wchar_t* endPtr = nullptr;
        long val = wcstol(s.c_str(), &endPtr, 10);
        if (endPtr == s.c_str() || *endPtr != L'\0') return false;
        outVal = static_cast<int>(val);
        return true;
    }

    bool parseDoubleStrict(const std::wstring& raw, double& outVal) {
        std::wstring s = raw;
        std::replace(s.begin(), s.end(), L',', L'.');
        while (!s.empty() && iswspace(s.front())) s.erase(s.begin());
        while (!s.empty() && iswspace(s.back())) s.pop_back();
        if (s.empty()) return false;

        wchar_t* endPtr = nullptr;
        double val = wcstod(s.c_str(), &endPtr);
        if (endPtr == s.c_str() || *endPtr != L'\0') return false;
        outVal = val;
        return true;
    }

    INT_PTR CALLBACK ParamsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
        auto* pParams = reinterpret_cast<Lab6IPC::Lab6Params*>(GetWindowLongPtrW(hDlg, DWLP_USER));

        switch (msg) {
        case WM_INITDIALOG: {
            pParams = reinterpret_cast<Lab6IPC::Lab6Params*>(lParam);
            SetWindowLongPtrW(hDlg, DWLP_USER, reinterpret_cast<LONG_PTR>(pParams));

            HINSTANCE hInst = (HINSTANCE)GetWindowLongPtrW(hDlg, GWLP_HINSTANCE);
            HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

            auto addLabel = [&](const wchar_t* text, int x, int y, int w, int h) {
                HWND hCtrl = CreateWindowW(L"STATIC", text, WS_CHILD | WS_VISIBLE, x, y, w, h, hDlg, nullptr, hInst, nullptr);
                SendMessageW(hCtrl, WM_SETFONT, (WPARAM)hFont, TRUE);
            };
            auto addEdit = [&](int id, const wchar_t* defText, int x, int y, int w, int h) {
                HWND hCtrl = CreateWindowExW(
                    WS_EX_CLIENTEDGE, L"EDIT", defText,
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                    x, y, w, h, hDlg, (HMENU)(INT_PTR)id, hInst, nullptr
                );
                SendMessageW(hCtrl, WM_SETFONT, (WPARAM)hFont, TRUE);
                return hCtrl;
            };

            wchar_t bufN[32], bufMin[32], bufMax[32];
            swprintf_s(bufN,   L"%d",   pParams ? pParams->n : 24);
            swprintf_s(bufMin, L"%.2f", pParams ? pParams->minVal : -50.0);
            swprintf_s(bufMax, L"%.2f", pParams ? pParams->maxVal : 50.0);

            addLabel(L"Кількість елементів (n):",   16, 18, 175, 22);
            HWND hEditN = addEdit(IDC_EDIT_N, bufN, 195, 15, 110, 24);

            addLabel(L"Мінімальне значення (Min):", 16, 50, 175, 22);
            addEdit(IDC_EDIT_MIN, bufMin, 195, 47, 110, 24);

            addLabel(L"Максимальне значення (Max):",16, 82, 175, 22);
            addEdit(IDC_EDIT_MAX, bufMax, 195, 79, 110, 24);

            HWND hOk = CreateWindowW(
                L"BUTTON", L"Так",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                65, 122, 85, 28, hDlg, (HMENU)(INT_PTR)IDOK, hInst, nullptr
            );
            SendMessageW(hOk, WM_SETFONT, (WPARAM)hFont, TRUE);

            HWND hCancel = CreateWindowW(
                L"BUTTON", L"Відміна",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                170, 122, 85, 28, hDlg, (HMENU)(INT_PTR)IDCANCEL, hInst, nullptr
            );
            SendMessageW(hCancel, WM_SETFONT, (WPARAM)hFont, TRUE);

            RECT rcParent{}, rcDlg{};
            HWND hParent = GetParent(hDlg);
            GetWindowRect(hDlg, &rcDlg);
            if (hParent && IsWindow(hParent)) {
                GetWindowRect(hParent, &rcParent);
                int x = rcParent.left + ((rcParent.right - rcParent.left) - (rcDlg.right - rcDlg.left)) / 2;
                int y = rcParent.top  + ((rcParent.bottom - rcParent.top) - (rcDlg.bottom - rcDlg.top)) / 2;
                SetWindowPos(hDlg, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
            }

            SetFocus(hEditN);
            SendMessageW(hEditN, EM_SETSEL, 0, -1);
            return FALSE;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDOK && pParams) {
                int n = 0;
                double minVal = 0.0, maxVal = 0.0;

                if (!parseIntStrict(getEditString(hDlg, IDC_EDIT_N), n) || n <= 0 || n > 10000) {
                    MessageBoxW(hDlg, L"Введіть коректне ціле число n (від 1 до 10000).", L"Помилка параметрів", MB_OK | MB_ICONWARNING);
                    SetFocus(GetDlgItem(hDlg, IDC_EDIT_N));
                    return TRUE;
                }
                if (!parseDoubleStrict(getEditString(hDlg, IDC_EDIT_MIN), minVal)) {
                    MessageBoxW(hDlg, L"Введіть коректне число Min.", L"Помилка параметрів", MB_OK | MB_ICONWARNING);
                    SetFocus(GetDlgItem(hDlg, IDC_EDIT_MIN));
                    return TRUE;
                }
                if (!parseDoubleStrict(getEditString(hDlg, IDC_EDIT_MAX), maxVal)) {
                    MessageBoxW(hDlg, L"Введіть коректне число Max.", L"Помилка параметрів", MB_OK | MB_ICONWARNING);
                    SetFocus(GetDlgItem(hDlg, IDC_EDIT_MAX));
                    return TRUE;
                }
                if (minVal > maxVal) {
                    MessageBoxW(hDlg, L"Значення Min не може бути більшим за Max.", L"Помилка параметрів", MB_OK | MB_ICONWARNING);
                    SetFocus(GetDlgItem(hDlg, IDC_EDIT_MIN));
                    return TRUE;
                }

                pParams->n = n;
                pParams->minVal = minVal;
                pParams->maxVal = maxVal;
                EndDialog(hDlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                EndDialog(hDlg, IDCANCEL);
                return TRUE;
            }
            break;
        }

        case WM_CLOSE:
            EndDialog(hDlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    }
}

bool ShowParamsDialog(HINSTANCE hInstance, HWND hwndParent, Lab6IPC::Lab6Params& params) {
    ParamDlgTemplate dlg{};
    dlg.tmpl.style = WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME;
    dlg.tmpl.dwExtendedStyle = WS_EX_DLGMODALFRAME;
    dlg.tmpl.cdit = 0;
    dlg.tmpl.x = 0;
    dlg.tmpl.y = 0;
    dlg.tmpl.cx = 165;
    dlg.tmpl.cy = 85;
    dlg.menu = 0;
    dlg.windowClass = 0;
    wcsncpy_s(dlg.title, L"Параметри (Варіант 2)", _TRUNCATE);

    INT_PTR res = DialogBoxIndirectParamW(
        hInstance,
        &dlg.tmpl,
        hwndParent,
        ParamsDlgProc,
        reinterpret_cast<LPARAM>(&params)
    );
    return res == IDOK;
}
