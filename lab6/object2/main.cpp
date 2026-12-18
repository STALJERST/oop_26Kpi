#include <windows.h>
#include <algorithm>
#include <cwchar>
#include <iomanip>
#include <locale>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "../common/ipc.h"
#include "../common/grid_view.h"

namespace {
    enum class Object2State {
        Waiting,
        Completed
    };

    Object2State g_state = Object2State::Waiting;
    std::vector<double> g_values;
    Lab6IPC::Lab6Params g_params{};
    bool g_clipboardOk = false;

    void generateAndPublish(HWND hwnd, HWND hSender, const Lab6IPC::Lab6Params& params) {
        g_params = params;
        int n = std::max(0, params.n);
        double low = std::min(params.minVal, params.maxVal);
        double high = std::max(params.minVal, params.maxVal);

        g_values.clear();
        g_values.reserve(n);

        std::mt19937 rng(std::random_device{}());
        std::uniform_real_distribution<double> dist(low, high);
        for (int i = 0; i < n; i++) {
            g_values.push_back(dist(rng));
        }

        std::wostringstream oss;
        oss.imbue(std::locale::classic());
        oss << std::fixed << std::setprecision(6);
        for (int i = 0; i < n; i++) {
            if (i > 0) {
                oss << ((i % 8 == 0) ? L"\r\n" : L" ");
            }
            oss << g_values[i];
        }

        g_clipboardOk = Lab6IPC::writeClipboardText(hwnd, oss.str());
        g_state = Object2State::Completed;

        SCROLLINFO si{};
        si.cbSize = sizeof(si);
        si.fMask = SIF_POS;
        si.nPos = 0;
        SetScrollInfo(hwnd, SB_VERT, &si, TRUE);
        Lab6UI::updateVerticalScroll(hwnd, (int)g_values.size());

        InvalidateRect(hwnd, nullptr, TRUE);
        UpdateWindow(hwnd);

        if (hSender && IsWindow(hSender)) {
            PostMessageW(hSender, Lab6IPC::msgObj2Done(), reinterpret_cast<WPARAM>(hwnd), (LPARAM)g_clipboardOk);
        }
    }
}

LRESULT CALLBACK Object2WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_COPYDATA) {
        HWND hSender = reinterpret_cast<HWND>(wParam);
        auto* pCds = reinterpret_cast<COPYDATASTRUCT*>(lParam);
        if (pCds && pCds->dwData == Lab6IPC::COPYDATA_PARAMS && pCds->cbData == sizeof(Lab6IPC::Lab6Params)) {
            Lab6IPC::Lab6Params params{};
            memcpy(&params, pCds->lpData, sizeof(params));
            generateAndPublish(hwnd, hSender, params);
            return TRUE;
        }
        return FALSE;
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

        std::wstring header = L"Object2: очікування параметрів від Lab6";
        if (g_state == Object2State::Completed) {
            wchar_t buf[256];
            swprintf_s(
                buf,
                L"Object2: згенеровано n = %d чисел у [%.2f; %.2f] | Clipboard: %s",
                (int)g_values.size(),
                g_params.minVal,
                g_params.maxVal,
                g_clipboardOk ? L"OK" : L"Помилка"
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
    wc.lpfnWndProc   = Object2WndProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = Lab6IPC::OBJ2_CLASS;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0,
        Lab6IPC::OBJ2_CLASS,
        L"Object2 — Генератор вектора (Варіант 2)",
        WS_OVERLAPPEDWINDOW | WS_VSCROLL,
        100, 220, 520, 440,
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
