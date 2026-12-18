#ifndef OOP_26KPI_UTILS_H
#define OOP_26KPI_UTILS_H

#include <windows.h>
#include <string>

inline LRESULT CALLBACK BaseDlgDispatcher(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        auto realProc = reinterpret_cast<WNDPROC>(cs->lpCreateParams);
        SetWindowLongPtrW(hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(realProc));
        return CallWindowProcW(realProc, hWnd, msg, wParam, lParam);
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

inline HWND CreateSimpleDialog(
    HINSTANCE hInstance,
    HWND hwndParent,
    WNDPROC wndProc,
    const wchar_t* title,
    int clientW = 300,
    int clientH = 110
) {
    const wchar_t* DLG_CLASS = L"Lab1SimpleDialogClass";

    static bool isRegistered = false;
    if (!isRegistered) {
        WNDCLASSW wc = {};
        wc.lpfnWndProc = BaseDlgDispatcher;
        wc.hInstance = hInstance;
        wc.lpszClassName = DLG_CLASS;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        RegisterClassW(&wc);
        isRegistered = true;
    }

    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU;
    DWORD exStyle = WS_EX_DLGMODALFRAME;

    RECT rc = {0, 0, clientW, clientH};
    AdjustWindowRectEx(&rc, style, FALSE, exStyle);

    return CreateWindowExW(
        exStyle,
        DLG_CLASS,
        title,
        style,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rc.right - rc.left,
        rc.bottom - rc.top,
        hwndParent,
        NULL,
        hInstance,
        reinterpret_cast<LPVOID>(wndProc)
    );
}

struct ModalState {
    bool ended = false;
    int result = 0;
};

inline void EndModalDialog(HWND hDlg, int result) {
    auto* state = reinterpret_cast<ModalState*>(GetPropW(hDlg, L"Lab1ModalState"));
    if (state) {
        state->result = result;
        state->ended = true;
    }
    PostMessageW(hDlg, WM_NULL, 0, 0);
}

inline void CenterDialog(HWND hDlg, HWND hwndParent) {
    RECT rcDlg;
    GetWindowRect(hDlg, &rcDlg);
    int dlgW = rcDlg.right - rcDlg.left;
    int dlgH = rcDlg.bottom - rcDlg.top;

    int x = (GetSystemMetrics(SM_CXSCREEN) - dlgW) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - dlgH) / 2;

    if (hwndParent && IsWindow(hwndParent) && !IsIconic(hwndParent)) {
        RECT rcParent;
        GetWindowRect(hwndParent, &rcParent);
        x = rcParent.left + ((rcParent.right - rcParent.left) - dlgW) / 2;
        y = rcParent.top + ((rcParent.bottom - rcParent.top) - dlgH) / 2;
    }

    SetWindowPos(hDlg, NULL, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}

inline int RunModalDialog(
    HINSTANCE hInstance,
    HWND hwndParent,
    WNDPROC wndProc,
    const wchar_t* title,
    int clientW = 300,
    int clientH = 110,
    RECT* pPosRect = nullptr,
    bool* pHasPos = nullptr,
    void* userData = nullptr
) {
    BOOL wasParentEnabled = (hwndParent && IsWindowEnabled(hwndParent));
    if (wasParentEnabled) {
        EnableWindow(hwndParent, FALSE);
    }

    HWND hDlg = CreateSimpleDialog(hInstance, hwndParent, wndProc, title, clientW, clientH);
    if (!hDlg) {
        if (wasParentEnabled && IsWindow(hwndParent)) {
            EnableWindow(hwndParent, TRUE);
        }
        return 0;
    }

    ModalState state;
    SetPropW(hDlg, L"Lab1ModalState", reinterpret_cast<HANDLE>(&state));
    if (userData) {
        SetPropW(hDlg, L"Lab1UserData", reinterpret_cast<HANDLE>(userData));
    }

    if (pPosRect && pHasPos && *pHasPos) {
        SetWindowPos(hDlg, NULL, pPosRect->left, pPosRect->top, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    } else {
        CenterDialog(hDlg, hwndParent);
    }

    ShowWindow(hDlg, SW_SHOW);
    UpdateWindow(hDlg);

    MSG msg;
    while (!state.ended && IsWindow(hDlg)) {
        BOOL ret = GetMessageW(&msg, NULL, 0, 0);
        if (ret == 0) {
            PostQuitMessage(static_cast<int>(msg.wParam));
            break;
        }
        if (ret == -1) {
            break;
        }
        if (!IsDialogMessageW(hDlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (IsWindow(hDlg)) {
        if (pPosRect && pHasPos) {
            GetWindowRect(hDlg, pPosRect);
            *pHasPos = true;
        }
        RemovePropW(hDlg, L"Lab1ModalState");
        RemovePropW(hDlg, L"Lab1UserData");
    }

    if (wasParentEnabled && IsWindow(hwndParent)) {
        EnableWindow(hwndParent, TRUE);
    }

    if (IsWindow(hDlg)) {
        DestroyWindow(hDlg);
    }

    if (wasParentEnabled && IsWindow(hwndParent)) {
        SetActiveWindow(hwndParent);
    }

    return state.result;
}

inline void SetControlFont(HWND hCtrl) {
    SendMessageW(hCtrl, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
}

inline HWND AddButton(HWND hParent, int id, const wchar_t* text, int x, int y, int w = 80, int h = 30, bool isDefault = false) {
    HINSTANCE hInst = (HINSTANCE)GetWindowLongPtrW(hParent, GWLP_HINSTANCE);
    DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | (isDefault ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON);
    HWND hBtn = CreateWindowW(
        L"BUTTON", text,
        style,
        x, y, w, h,
        hParent, (HMENU)(INT_PTR)id, hInst, NULL
    );
    SetControlFont(hBtn);
    return hBtn;
}

inline HWND AddEdit(HWND hParent, int id, int x, int y, int w = 260, int h = 25, const wchar_t* defaultText = L"") {
    HINSTANCE hInst = (HINSTANCE)GetWindowLongPtrW(hParent, GWLP_HINSTANCE);
    HWND hEdit = CreateWindowW(
        L"EDIT", defaultText,
        WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL,
        x, y, w, h,
        hParent, (HMENU)(INT_PTR)id, hInst, NULL
    );
    SetControlFont(hEdit);
    return hEdit;
}

inline std::wstring GetItemText(HWND hDlg, int id) {
    int len = GetWindowTextLengthW(GetDlgItem(hDlg, id));
    if (len == 0) return L"";
    std::wstring text(len, L'\0');
    GetDlgItemTextW(hDlg, id, &text[0], len + 1);
    return text;
}

#endif //OOP_26KPI_UTILS_H