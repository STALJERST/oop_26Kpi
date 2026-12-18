#pragma once
#include "shapeEditor.h"
#include "shape/pointShape.h"
#include <memory>

class pointEditor : public shapeEditor {
public:
    void OnLBdown(HWND hwnd) override {
        SetCapture(hwnd);
        GetCursorPos(&ptStart);
        ScreenToClient(hwnd, &ptStart);
        ptCurrent = ptStart;
        isPainting = true;
    }

    std::unique_ptr<shape> OnLBup(HWND hwnd) override {
        if (!isPainting) return nullptr;
        isPainting = false;
        ReleaseCapture();

        POINT pt;
        GetCursorPos(&pt);
        ScreenToClient(hwnd, &pt);

        auto s = std::make_unique<PointShape>();
        s->set(pt.x, pt.y, pt.x, pt.y);
        return s;
    }

    void OnMouseMove(HWND, LPARAM lParam) override {
        if (!isPainting) return;
        ptCurrent.x = (short)LOWORD(lParam);
        ptCurrent.y = (short)HIWORD(lParam);
    }

    void OnPaint(HDC) override {}
};
