#pragma once
#include "shape.h"
#include "shapeFactory.h"
#include <algorithm>

class EllipseShape : virtual public shape {
public:
    EllipseShape() = default;
    ~EllipseShape() override = default;

    const wchar_t* getName() const override { return L"Еліпс"; }
    const char* getTypeId() const override { return "Ellipse"; }

    void show(HDC hdc, bool selected = false) override {
        int l = (int)std::min(mx1, mx2);
        int t = (int)std::min(my1, my2);
        int r = (int)std::max(mx1, mx2);
        int b = (int)std::max(my1, my2);

        HBRUSH hBrush   = CreateSolidBrush(RGB(255, 255, 0)); // жовтий, як у лаб 4
        HBRUSH hOldBr   = (HBRUSH)SelectObject(hdc, hBrush);
        HPEN   hPen     = createOutlinePen(selected);
        HPEN   hOldPen  = (HPEN)SelectObject(hdc, hPen);

        Ellipse(hdc, l, t, r, b);

        SelectObject(hdc, hOldPen);
        SelectObject(hdc, hOldBr);
        DeleteObject(hPen);
        DeleteObject(hBrush);
    }
};

inline const bool g_regEllipseShape = ShapeFactory::getInstance().registerType(
    "Ellipse", []() { return std::make_unique<EllipseShape>(); }
);
