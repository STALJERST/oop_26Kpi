#include "utils.h"

#define ID_MOD2_BTN_NEXT 2001

static LRESULT CALLBACK DlgProc2_Win1(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            AddButton(hWnd, ID_MOD2_BTN_NEXT, L"Далі >",  40,  40, 100, 30, true);
            AddButton(hWnd, IDCANCEL,         L"Відміна", 160, 40, 100, 30);
            return 0;

        case WM_COMMAND: {
            WORD btnId = LOWORD(wParam);
            if (btnId == ID_MOD2_BTN_NEXT || btnId == IDOK) {
                EndModalDialog(hWnd, 1);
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

int ShowModule2_Window1(HINSTANCE hInstance, HWND hParent, RECT* pPosRect, bool* pHasPos) {
    return RunModalDialog(
        hInstance,
        hParent,
        DlgProc2_Win1,
        L"Робота 2 - Вікно 1",
        300,
        110,
        pPosRect,
        pHasPos
    );
}
