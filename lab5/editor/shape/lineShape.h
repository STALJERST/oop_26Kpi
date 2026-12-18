#pragma once
#include "shape.h"
#include "shapeFactory.h"

class LineShape : virtual public shape {
public:
    LineShape() = default;
    ~LineShape() override = default;

    const wchar_t* getName() const override { return L"Лінія"; }
    const char* getTypeId() const override { return "Line"; }

    void show(HDC hdc, bool selected = false) override {
        HPEN hPen = createOutlinePen(selected);
        HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);

        MoveToEx(hdc, (int)mx1, (int)my1, nullptr);
        LineTo  (hdc, (int)mx2, (int)my2);

        SelectObject(hdc, hOldPen);
        DeleteObject(hPen);
    }
};

inline const bool g_regLineShape = ShapeFactory::getInstance().registerType(
    "Line", []() { return std::make_unique<LineShape>(); }
);
