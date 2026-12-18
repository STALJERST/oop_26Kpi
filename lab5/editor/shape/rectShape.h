#pragma once
#include "shape.h"
#include "shapeFactory.h"
#include <algorithm>

class RectShape : virtual public shape {
public:
    RectShape() = default;
    ~RectShape() override = default;

    const wchar_t* getName() const override { return L"Прямокутник"; }
    const char* getTypeId() const override { return "Rect"; }

    void setCorners(long x1, long y1, long x2, long y2) {
        long cx = (x1 + x2) / 2;
        long cy = (y1 + y2) / 2;
        set(cx, cy, x2, y2);
    }

    void show(HDC hdc, bool selected = false) override {
        long left   = 2 * mx1 - mx2;
        long top    = 2 * my1 - my2;
        long right  = mx2;
        long bottom = my2;

        int l = (int)std::min(left,  right);
        int t = (int)std::min(top,   bottom);
        int r = (int)std::max(left,  right);
        int b = (int)std::max(top,   bottom);

        HBRUSH hNullBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
        HBRUSH hOldBrush  = (HBRUSH)SelectObject(hdc, hNullBrush);
        HPEN   hPen       = createOutlinePen(selected);
        HPEN   hOldPen    = (HPEN)SelectObject(hdc, hPen);

        Rectangle(hdc, l, t, r, b);

        SelectObject(hdc, hOldPen);
        SelectObject(hdc, hOldBrush);
        DeleteObject(hPen);
    }
};

inline const bool g_regRectShape = ShapeFactory::getInstance().registerType(
    "Rect", []() { return std::make_unique<RectShape>(); }
);
