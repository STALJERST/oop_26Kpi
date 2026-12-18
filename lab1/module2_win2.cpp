#include "utils.h"

#define ID_MOD2_BTN_BACK 2002
#define ID_MOD2_BTN_YES  2003

static LRESULT CALLBACK DlgProc2_Win2(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            AddButton(hWnd, ID_MOD2_BTN_BACK, L"< Назад", 20,  40, 80, 30);
            AddButton(hWnd, ID_MOD2_BTN_YES,  L"Так",     110, 40, 80, 30, true);
            AddButton(hWnd, IDCANCEL,         L"Відміна", 200, 40, 80, 30);
            return 0;

        case WM_COMMAND: {
            WORD btnId = LOWORD(wParam);
            if (btnId == ID_MOD2_BTN_BACK) {
                EndModalDialog(hWnd, 2);
                return 0;
            } else if (btnId == ID_MOD2_BTN_YES || btnId == IDOK) {
                EndModalDialog(hWnd, 3);
                return 0;
            } else if (btnId == IDCANCEL) {
                EndModalDialog(hWnd, 0);
                return 0;
            }
            break;
        }

        case WM_CLOSE:
            EndModalDialog(hWnd, 0);
            return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

int ShowModule2_Window2(HINSTANCE hInstance, HWND hParent, RECT* pPosRect, bool* pHasPos) {
    return RunModalDialog(
        hInstance,
        hParent,
        DlgProc2_Win2,
        L"Робота 2 - Вікно 2",
        300,
        110,
        pPosRect,
        pHasPos
    );
}
