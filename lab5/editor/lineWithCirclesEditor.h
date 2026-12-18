#pragma once
#include "shapeEditor.h"
#include "shape/lineWithCirclesShape.h"
#include <memory>

class lineWithCirclesEditor : public shapeEditor {
    POINT ptPrev{};
    bool  hasPrev = false;
public:
    void OnLBdown(HWND hwnd) override {
        SetCapture(hwnd);
        GetCursorPos(&ptStart);
        ScreenToClient(hwnd, &ptStart);
        ptCurrent = ptPrev = ptStart;
        hasPrev = false;
        isPainting = true;
    }

    std::unique_ptr<shape> OnLBup(HWND hwnd) override {
        if (!isPainting) return nullptr;
        isPainting = false;
        hasPrev = false;
        ReleaseCapture();

        POINT pt;
        GetCursorPos(&pt);
        ScreenToClient(hwnd, &pt);

        auto s = std::make_unique<LineWithCirclesShape>();
        s->set(ptStart.x, ptStart.y, pt.x, pt.y);
        return s;
    }

    void OnMouseMove(HWND hwnd, LPARAM lParam) override {
        if (!isPainting) return;
        ptCurrent = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
        HDC hdc = GetDC(hwnd);
        if (hasPrev) drawRubberLineWithCircles(hdc, ptStart.x, ptStart.y, ptPrev.x, ptPrev.y);
        drawRubberLineWithCircles(hdc, ptStart.x, ptStart.y, ptCurrent.x, ptCurrent.y);
        ReleaseDC(hwnd, hdc);
        ptPrev = ptCurrent;
        hasPrev = true;
    }

    void OnPaint(HDC hdc) override {
        if (isPainting)
            drawRubberLineWithCircles(hdc, ptStart.x, ptStart.y, ptCurrent.x, ptCurrent.y);
    }
};
