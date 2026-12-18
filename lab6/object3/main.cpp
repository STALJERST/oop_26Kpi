#include <windows.h>
#include <algorithm>
#include <cwchar>
#include <locale>
#include <sstream>
#include <string>
#include <vector>

#include "../common/ipc.h"
#include "../common/grid_view.h"

namespace {
    enum class Object3State {
        Waiting,
        Completed
    };

    Object3State g_state = Object3State::Waiting;
    std::vector<double> g_values;
    bool g_clipboardOk = false;

    void readAndSort(HWND hwnd, HWND hSender) {
        std::wstring clipText;
        g_clipboardOk = Lab6IPC::readClipboardText(hwnd, clipText);

        g_values.clear();
        if (g_clipboardOk && !clipText.empty()) {
            std::wistringstream iss(clipText);
            iss.imbue(std::locale::classic());
            double val = 0.0;
            while (iss >> val) {
                g_values.push_back(val);
            }
            std::sort(g_values.begin(), g_values.end());
        }

        g_state = Object3State::Completed;

        SCROLLINFO si{};
        si.cbSize = sizeof(si);
        si.fMask = SIF_POS;
        si.nPos = 0;
        SetScrollInfo(hwnd, SB_VERT, &si, TRUE);
        Lab6UI::updateVerticalScroll(hwnd, (int)g_values.size());

        InvalidateRect(hwnd, nullptr, TRUE);
        UpdateWindow(hwnd);

        if (hSender && IsWindow(hSender)) {
            PostMessageW(hSender, Lab6IPC::msgObj3Done(), reinterpret_cast<WPARAM>(hwnd), (LPARAM)g_values.size());
        }
    }
}

LRESULT CALLBACK Object3WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == Lab6IPC::msgExecObj3()) {
        HWND hSender = reinterpret_cast<HWND>(wParam);
        readAndSort(hwnd, hSender);
        return 0;
    }

    switch (msg) {
    case WM_SIZE:
        Lab6UI::updateVerticalScroll(hwnd, (int)g_values.size());
        InvalidateRect(hwnd, nullptr, TRUE);
        return 0;

    case WM_VSCROLL:
        Lab6UI::handleVScroll(hwnd, wParam);
        return 0;

    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        SendMessageW(hwnd, WM_VSCROLL, delta > 0 ? SB_LINEUP : SB_LINEDOWN, 0);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        std::wstring header = L"Object3: очікування команди від Lab6";
        if (g_state == Object3State::Completed) {
            wchar_t buf[256];
            swprintf_s(
                buf,
                L"Object3: відсортовано за зростанням (%d елементів) | Clipboard: %s",
                (int)g_values.size(),
                g_clipboardOk ? L"OK" : L"Порожній/Помилка"
            );
            header = buf;
        }

        Lab6UI::paintDoubleGrid(hwnd, hdc, header, g_values);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSW wc{};
    wc.lpfnWndProc   = Object3WndProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = Lab6IPC::OBJ3_CLASS;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0,
        Lab6IPC::OBJ3_CLASS,
        L"Object3 — Сортування вектора (Варіант 2)",
        WS_OVERLAPPEDWINDOW | WS_VSCROLL,
        640, 220, 520, 440,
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
