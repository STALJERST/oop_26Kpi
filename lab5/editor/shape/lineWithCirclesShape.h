#pragma once
#include "lineShape.h"
#include "ellipseShape.h"

class LineWithCirclesShape : public LineShape, public EllipseShape {
public:
    LineWithCirclesShape() = default;
    ~LineWithCirclesShape() override = default;

    const wchar_t* getName() const override { return L"Лінія з кружечками"; }
    const char* getTypeId() const override { return "LineWithCircles"; }

    void show(HDC hdc, bool selected = false) override {
        long x1 = mx1, y1 = my1;
        long x2 = mx2, y2 = my2;

        LineShape::set(x1, y1, x2, y2);
        LineShape::show(hdc, selected);

        const long r = 6;

        EllipseShape::set(x1 - r, y1 - r, x1 + r, y1 + r);
        EllipseShape::show(hdc, selected);

        EllipseShape::set(x2 - r, y2 - r, x2 + r, y2 + r);
        EllipseShape::show(hdc, selected);

        shape::set(x1, y1, x2, y2);
    }
};

inline const bool g_regLineWithCirclesShape = ShapeFactory::getInstance().registerType(
    "LineWithCircles", []() { return std::make_unique<LineWithCirclesShape>(); }
);
