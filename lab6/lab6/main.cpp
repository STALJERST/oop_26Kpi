#include <windows.h>
#include <cwchar>
#include <string>

#include "../common/ipc.h"
#include "param_dialog.h"

namespace {
    constexpr int IDM_RUN_TASK = 1001;
    constexpr int IDM_EXIT     = 1002;
    constexpr int IDM_ABOUT    = 1003;

    enum class ManagerState {
        Idle,
        WaitingObj2,
        WaitingObj3
    };

    ManagerState g_state = ManagerState::Idle;
    Lab6IPC::Lab6Params g_lastParams{ 24, -50.0, 50.0 };
    HWND g_hObj2 = nullptr;
    HWND g_hObj3 = nullptr;

    std::wstring getSiblingExePath(const wchar_t* exeName) {
        wchar_t buf[MAX_PATH]{};
        GetModuleFileNameW(nullptr, buf, MAX_PATH);
        std::wstring path(buf);
        size_t pos = path.find_last_of(L"\\/");
        if (pos != std::wstring::npos) {
            path = path.substr(0, pos + 1);
        } else {
            path.clear();
        }
        path += exeName;
        return path;
    }

    HWND findOrLaunchWindow(const wchar_t* className, const wchar_t* exeName) {
        HWND hTarget = FindWindowW(className, nullptr);
        if (hTarget && IsWindow(hTarget)) {
            return hTarget;
        }

        std::wstring exePath = getSiblingExePath(exeName);
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};

        std::wstring cmdLine = L"\"" + exePath + L"\"";
        if (!CreateProcessW(
                exePath.c_str(),
                &cmdLine[0],
                nullptr, nullptr, FALSE,
                0, nullptr, nullptr,
                &si, &pi)) {
            return nullptr;
        }

        WaitForInputIdle(pi.hProcess, 3000);
        for (int i = 0; i < 120; i++) {
            hTarget = FindWindowW(className, nullptr);
            if (hTarget && IsWindow(hTarget)) {
                break;
            }
            Sleep(25);
        }

        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return hTarget;
    }

    void arrangeAllWindows(HWND hLab6, HWND hObj2, HWND hObj3) {
        RECT wa{};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);

        int waW = wa.right - wa.left;
        int waH = wa.bottom - wa.top;
        int topH = 185;
        if (topH > waH / 3) topH = waH / 3;
        int bottomH = waH - topH;
        int halfW = waW / 2;

        if (hObj2 && IsWindow(hObj2)) {
            if (IsIconic(hObj2)) ShowWindow(hObj2, SW_RESTORE);
            ShowWindow(hObj2, SW_SHOWNOACTIVATE);
            SetWindowPos(hObj2, HWND_TOP, wa.left, wa.top + topH, halfW, bottomH, SWP_NOACTIVATE);
        }

        if (hObj3 && IsWindow(hObj3)) {
            if (IsIconic(hObj3)) ShowWindow(hObj3, SW_RESTORE);
            ShowWindow(hObj3, SW_SHOWNOACTIVATE);
            SetWindowPos(hObj3, HWND_TOP, wa.left + halfW, wa.top + topH, waW - halfW, bottomH, SWP_NOACTIVATE);
        }

        if (hLab6 && IsWindow(hLab6)) {
            if (IsIconic(hLab6)) ShowWindow(hLab6, SW_RESTORE);
            SetWindowPos(hLab6, HWND_TOP, wa.left, wa.top, waW, topH, 0);
            SetForegroundWindow(hLab6);
            SetActiveWindow(hLab6);
        }
    }

    void setStatus(HWND hwnd, const std::wstring& text) {
        InvalidateRect(hwnd, nullptr, TRUE);
        UpdateWindow(hwnd);
    }

    void startWorkflow(HWND hwnd) {
        g_state = ManagerState::WaitingObj2;
        setStatus(hwnd, L"Стан 1/2: Пошук або запуск Object2 і передача параметрів...");

        g_hObj2 = findOrLaunchWindow(Lab6IPC::OBJ2_CLASS, Lab6IPC::OBJ2_EXE);
        if (!g_hObj2 || !IsWindow(g_hObj2)) {
            g_state = ManagerState::Idle;
            setStatus(hwnd, L"Помилка: не вдалося запустити або знайти Object2.exe.");
            MessageBoxW(hwnd, L"Не вдалося знайти чи запустити Object2.exe.", L"Помилка", MB_OK | MB_ICONERROR);
            return;
        }

        COPYDATASTRUCT cds{};
        cds.dwData = Lab6IPC::COPYDATA_PARAMS;
        cds.cbData = sizeof(Lab6IPC::Lab6Params);
        cds.lpData = &g_lastParams;

        LRESULT res = SendMessageW(g_hObj2, WM_COPYDATA, reinterpret_cast<WPARAM>(hwnd), reinterpret_cast<LPARAM>(&cds));
        if (!res) {
            g_state = ManagerState::Idle;
            setStatus(hwnd, L"Помилка: Object2 не прийняв параметри.");
        }
    }

    void handleObj2Done(HWND hwnd) {
        if (g_state != ManagerState::WaitingObj2) return;

        g_state = ManagerState::WaitingObj3;
        setStatus(hwnd, L"Стан 2/2: Object2 записав дані в Clipboard. Запуск/виклик Object3...");

        g_hObj3 = findOrLaunchWindow(Lab6IPC::OBJ3_CLASS, Lab6IPC::OBJ3_EXE);
        if (!g_hObj3 || !IsWindow(g_hObj3)) {
            g_state = ManagerState::Idle;
            setStatus(hwnd, L"Помилка: не вдалося запустити або знайти Object3.exe.");
            MessageBoxW(hwnd, L"Не вдалося знайти чи запустити Object3.exe.", L"Помилка", MB_OK | MB_ICONERROR);
            return;
        }

        arrangeAllWindows(hwnd, g_hObj2, g_hObj3);
        PostMessageW(g_hObj3, Lab6IPC::msgExecObj3(), reinterpret_cast<WPARAM>(hwnd), 0);
    }

    void handleObj3Done(HWND hwnd, LPARAM sortedCount) {
        if (g_state != ManagerState::WaitingObj3) return;

        g_state = ManagerState::Idle;
        arrangeAllWindows(hwnd, g_hObj2, g_hObj3);

        wchar_t buf[256];
        swprintf_s(
            buf,
            L"Сеанс завершено успішно! Параметри: n = %d, Min = %.2f, Max = %.2f | Опрацьовано %d елементів.",
            g_lastParams.n,
            g_lastParams.minVal,
            g_lastParams.maxVal,
            (int)sortedCount
        );
        setStatus(hwnd, buf);
    }

    void closeChildProcesses() {
        if (HWND h2 = FindWindowW(Lab6IPC::OBJ2_CLASS, nullptr)) {
            PostMessageW(h2, WM_CLOSE, 0, 0);
        }
        if (HWND h3 = FindWindowW(Lab6IPC::OBJ3_CLASS, nullptr)) {
            PostMessageW(h3, WM_CLOSE, 0, 0);
        }
    }
}

LRESULT CALLBACK Lab6WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == Lab6IPC::msgObj2Done()) {
        handleObj2Done(hwnd);
        return 0;
    }
    if (msg == Lab6IPC::msgObj3Done()) {
        handleObj3Done(hwnd, lParam);
        return 0;
    }

    switch (msg) {
    case WM_CREATE: {
        HMENU hMenu = CreateMenu();
        HMENU hWorkMenu = CreatePopupMenu();
        HMENU hHelpMenu = CreatePopupMenu();

        AppendMenuW(hWorkMenu, MF_STRING, IDM_RUN_TASK, L"Виконати завдання...");
        AppendMenuW(hWorkMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hWorkMenu, MF_STRING, IDM_EXIT, L"Вихід");

        AppendMenuW(hHelpMenu, MF_STRING, IDM_ABOUT, L"Про програму");

        AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hWorkMenu, L"Робота");
        AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hHelpMenu, L"Довідка");
        SetMenu(hwnd, hMenu);
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == IDM_RUN_TASK) {
            if (g_state != ManagerState::Idle) {
                MessageBoxW(hwnd, L"Поточний сеанс ще виконується.", L"Зачекайте", MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            HINSTANCE hInst = (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE);
            if (ShowParamsDialog(hInst, hwnd, g_lastParams)) {
                startWorkflow(hwnd);
            }
        } else if (id == IDM_EXIT) {
            DestroyWindow(hwnd);
        } else if (id == IDM_ABOUT) {
            MessageBoxW(
                hwnd,
                L"Лабораторна робота №6\nЖурнал №18, Варіант 2 (18 mod 4 = 2)\nМенеджер: Lab6.exe\nКлієнти: Object2.exe, Object3.exe",
                L"Про програму",
                MB_OK | MB_ICONINFORMATION
            );
        }
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        RECT rc{};
        GetClientRect(hwnd, &rc);
        HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
        SetBkMode(hdc, TRANSPARENT);

        RECT rcTitle = { 20, 14, rc.right - 20, 40 };
        SetTextColor(hdc, RGB(20, 40, 90));
        DrawTextW(
            hdc,
            L"Менеджер взаємодії процесів Lab6 (Ж = 18, Варіант 2: генерація та сортування вектора)",
            -1, &rcTitle, DT_LEFT | DT_SINGLELINE
        );

        RECT rcStatus = { 20, 46, rc.right - 20, 82 };
        SetTextColor(hdc, RGB(0, 0, 0));


        wchar_t paramsBuf[256];
        swprintf_s(
            paramsBuf,
            L"Поточні параметри: n = %d | Min = %.2f | Max = %.2f\nСтан автомата: %s",
            g_lastParams.n,
            g_lastParams.minVal,
            g_lastParams.maxVal,
            (g_state == ManagerState::Idle) ? L"Idle (очікування команди)"
                : (g_state == ManagerState::WaitingObj2 ? L"WaitingObj2" : L"WaitingObj3")
        );
        RECT rcInfo = { 20, 86, rc.right - 20, rc.bottom - 12 };
        SetTextColor(hdc, RGB(70, 70, 70));
        DrawTextW(hdc, paramsBuf, -1, &rcInfo, DT_LEFT | DT_WORDBREAK);

        SelectObject(hdc, hOldFont);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        closeChildProcesses();
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSW wc{};
    wc.lpfnWndProc   = Lab6WndProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = Lab6IPC::LAB6_CLASS;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0,
        Lab6IPC::LAB6_CLASS,
        L"Lab6 — Менеджер (Ж=18, Варіант 2)",
        WS_OVERLAPPEDWINDOW,
        100, 30, 880, 195,
        nullptr, nullptr, hInstance, nullptr
    );

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
