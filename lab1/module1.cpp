#include "module1.h"
#include "utils.h"

#define ID_MOD1_BTN_YES 1001
#define ID_MOD1_EDIT    1002

static LRESULT CALLBACK DialogWndProc1(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HWND hEdit = AddEdit(hWnd, ID_MOD1_EDIT, 20, 20, 260, 25);
            AddButton(hWnd, ID_MOD1_BTN_YES, L"Так",     50,  60, 80, 30, true);
            AddButton(hWnd, IDCANCEL,        L"Відміна", 170, 60, 80, 30);
            SetFocus(hEdit);
            return 0;
        }
        case WM_SETFOCUS: {
            HWND hEdit = GetDlgItem(hWnd, ID_MOD1_EDIT);
            if (hEdit) SetFocus(hEdit);
            return 0;
        }
        case WM_COMMAND: {
            WORD btnId = LOWORD(wParam);
            if (btnId == ID_MOD1_BTN_YES || btnId == IDOK) {
                auto* pOutText = reinterpret_cast<std::wstring*>(GetPropW(hWnd, L"Lab1UserData"));
                if (pOutText) {
                    *pOutText = GetItemText(hWnd, ID_MOD1_EDIT);
                }
                EndModalDialog(hWnd, 1);
                return 0;
            } else if (btnId == IDCANCEL) {
                EndModalDialog(hWnd, 0);
                return 0;
            }
            break;
        }
        case WM_CLOSE: {
            EndModalDialog(hWnd, 0);
            return 0;
        }
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

bool StartModule1(HINSTANCE hInstance, HWND hParent, std::wstring& outText) {
    return RunModalDialog(
        hInstance,
        hParent,
        DialogWndProc1,
        L"Робота 1 - Ввід",
        300,
        110,
        nullptr,
        nullptr,
        &outText
    ) == 1;
}
