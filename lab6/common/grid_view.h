#pragma once
#include <windows.h>
#include <algorithm>
#include <cwchar>
#include <string>
#include <vector>

namespace Lab6UI {
    inline void updateVerticalScroll(HWND hwnd, int itemCount, int cellW = 100, int cellH = 24, int headerH = 42, int margin = 14) {
        RECT rc{};
        GetClientRect(hwnd, &rc);
        int width = rc.right - rc.left;
        int height = rc.bottom - rc.top;

        int cols = std::max(1, (width - 2 * margin) / cellW);
        int rows = (itemCount + cols - 1) / cols;
        int totalHeight = headerH + rows * cellH + margin;

        SCROLLINFO si{};
        si.cbSize = sizeof(si);
        si.fMask = SIF_RANGE | SIF_PAGE;
        si.nMin = 0;
        si.nMax = std::max(0, totalHeight - 1);
        si.nPage = (UINT)std::max(1, height);
        SetScrollInfo(hwnd, SB_VERT, &si, TRUE);
    }

    inline int handleVScroll(HWND hwnd, WPARAM wParam, int cellH = 24) {
        SCROLLINFO si{};
        si.cbSize = sizeof(si);
        si.fMask = SIF_ALL;
        GetScrollInfo(hwnd, SB_VERT, &si);

        int yPos = si.nPos;
        switch (LOWORD(wParam)) {
        case SB_TOP:        si.nPos = si.nMin; break;
        case SB_BOTTOM:     si.nPos = si.nMax; break;
        case SB_LINEUP:     si.nPos -= cellH; break;
        case SB_LINEDOWN:   si.nPos += cellH; break;
        case SB_PAGEUP:     si.nPos -= (int)si.nPage; break;
        case SB_PAGEDOWN:   si.nPos += (int)si.nPage; break;
        case SB_THUMBTRACK: si.nPos = si.nTrackPos; break;
        }

        si.fMask = SIF_POS;
        SetScrollInfo(hwnd, SB_VERT, &si, TRUE);
        GetScrollInfo(hwnd, SB_VERT, &si);

        if (si.nPos != yPos) {
            ScrollWindow(hwnd, 0, yPos - si.nPos, nullptr, nullptr);
            UpdateWindow(hwnd);
        }
        return si.nPos;
    }

    inline void paintDoubleGrid(
        HWND hwnd,
        HDC hdc,
        const std::wstring& headerText,
        const std::vector<double>& values,
        int cellW = 100,
        int cellH = 24,
        int headerH = 42,
        int margin = 14
    ) {
        RECT rc{};
        GetClientRect(hwnd, &rc);
        int width = rc.right - rc.left;

        SCROLLINFO si{};
        si.cbSize = sizeof(si);
        si.fMask = SIF_POS;
        GetScrollInfo(hwnd, SB_VERT, &si);
        int scrollY = si.nPos;

        HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
        SetBkMode(hdc, TRANSPARENT);

        RECT rcHeader = { margin, margin - scrollY, width - margin, headerH - scrollY };
        SetTextColor(hdc, RGB(20, 40, 90));
        DrawTextW(hdc, headerText.c_str(), -1, &rcHeader, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        if (values.empty()) {
            RECT rcEmpty = { margin, headerH + 8 - scrollY, width - margin, headerH + 36 - scrollY };
            SetTextColor(hdc, RGB(100, 100, 100));
            DrawTextW(hdc, L"Очікування даних від Lab6...", -1, &rcEmpty, DT_LEFT | DT_TOP | DT_SINGLELINE);
            SelectObject(hdc, hOldFont);
            return;
        }

        int cols = std::max(1, (width - 2 * margin) / cellW);
        HPEN hPen = CreatePen(PS_SOLID, 1, RGB(200, 205, 215));
        HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
        HBRUSH hBrushEven = CreateSolidBrush(RGB(247, 249, 252));
        HBRUSH hBrushOdd  = CreateSolidBrush(RGB(255, 255, 255));

        SetTextColor(hdc, RGB(0, 0, 0));

        for (int i = 0; i < (int)values.size(); i++) {
            int col = i % cols;
            int row = i / cols;

            int x = margin + col * cellW;
            int y = headerH + row * cellH - scrollY;

            if (y + cellH < 0 || y > rc.bottom) continue;

            RECT cellRc = { x, y, x + cellW, y + cellH };
            FillRect(hdc, &cellRc, (row % 2 == 0) ? hBrushEven : hBrushOdd);
            FrameRect(hdc, &cellRc, (HBRUSH)GetStockObject(LTGRAY_BRUSH));

            wchar_t buf[64];
            swprintf_s(buf, L"%.3f", values[i]);

            RECT textRc = { x + 4, y, x + cellW - 6, y + cellH };
            DrawTextW(hdc, buf, -1, &textRc, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        }

        DeleteObject(hBrushEven);
        DeleteObject(hBrushOdd);
        SelectObject(hdc, hOldPen);
        DeleteObject(hPen);
        SelectObject(hdc, hOldFont);
    }
}
