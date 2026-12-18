#pragma once
#include "rectShape.h"
#include "lineShape.h"
#include <algorithm>

class CubeShape : public RectShape, public LineShape {
public:
    CubeShape() = default;
    ~CubeShape() override = default;

    const wchar_t* getName() const override { return L"Каркас куба"; }
    const char* getTypeId() const override { return "Cube"; }

    void show(HDC hdc, bool selected = false) override {
        long x1 = mx1, y1 = my1;
        long x2 = mx2, y2 = my2;

        long left   = std::min(x1, x2);
        long top    = std::min(y1, y2);
        long right  = std::max(x1, x2);
        long bottom = std::max(y1, y2);

        long w = right - left;
        long h = bottom - top;
        long dx = w / 3;
        long dy = -h / 3;

        RectShape::setCorners(left, top, right, bottom);
        RectShape::show(hdc, selected);

        RectShape::setCorners(left + dx, top + dy, right + dx, bottom + dy);
        RectShape::show(hdc, selected);

        LineShape::set(left, top, left + dx, top + dy);
        LineShape::show(hdc, selected);

        LineShape::set(right, top, right + dx, top + dy);
        LineShape::show(hdc, selected);

        LineShape::set(right, bottom, right + dx, bottom + dy);
        LineShape::show(hdc, selected);

        LineShape::set(left, bottom, left + dx, bottom + dy);
        LineShape::show(hdc, selected);

        shape::set(x1, y1, x2, y2);
    }
};

inline const bool g_regCubeShape = ShapeFactory::getInstance().registerType(
    "Cube", []() { return std::make_unique<CubeShape>(); }
);
