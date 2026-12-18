#include <windows.h>
#include <string>
#include "module1.h"
#include "module2.h"

#define IDM_WORK1 101
#define IDM_WORK2 102

static std::wstring g_enteredText;

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HMENU hMenu = CreateMenu();
            HMENU hSubMenu = CreatePopupMenu();
            AppendMenuW(hSubMenu, MF_STRING, IDM_WORK1, L"Робота1");
            AppendMenuW(hSubMenu, MF_STRING, IDM_WORK2, L"Робота2");
            AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hSubMenu, L"Варіанти");
            SetMenu(hwnd, hMenu);
            return 0;
        }

        case WM_COMMAND: {
            HINSTANCE hInst = (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE);
            if (LOWORD(wParam) == IDM_WORK1) {
                std::wstring text;
                if (StartModule1(hInst, hwnd, text)) {
                    g_enteredText = text;
                    InvalidateRect(hwnd, nullptr, TRUE);
                }
            } else if (LOWORD(wParam) == IDM_WORK2) {
                StartModule2(hInst, hwnd);
            }
            return 0;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            if (!g_enteredText.empty()) {
                HFONT hOldFont = (HFONT)SelectObject(hdc, GetStockObject(DEFAULT_GUI_FONT));
                SetBkMode(hdc, TRANSPARENT);
                RECT rc;
                GetClientRect(hwnd, &rc);
                rc.left += 20;
                rc.top += 20;
                rc.right -= 20;
                rc.bottom -= 20;
                DrawTextW(hdc, g_enteredText.c_str(), -1, &rc, DT_LEFT | DT_TOP | DT_WORDBREAK);
                SelectObject(hdc, hOldFont);
            }
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY: {
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    const wchar_t CLASS_NAME[] = L"Lab1MainWindow";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0, CLASS_NAME, L"Лабораторна 1 - Головне Вікно",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 800, 600,
        nullptr, nullptr, hInstance, nullptr
    );

    ShowWindow(hwnd, nCmdShow);

    MSG msg = {};
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return 0;
}