#pragma once
#include "shape.h"
#include "shapeFactory.h"

class PointShape : virtual public shape {
public:
    PointShape() = default;
    ~PointShape() override = default;

    const wchar_t* getName() const override { return L"Крапка"; }
    const char* getTypeId() const override { return "Point"; }

    void show(HDC hdc, bool selected = false) override {
        if (selected) {
            HPEN hPen = CreatePen(PS_SOLID, 2, RGB(255, 0, 0));
            HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
            HBRUSH hBr = CreateSolidBrush(RGB(255, 0, 0));
            HBRUSH hOldBr = (HBRUSH)SelectObject(hdc, hBr);
            Rectangle(hdc, (int)mx1 - 4, (int)my1 - 4, (int)mx1 + 4, (int)my1 + 4);
            SelectObject(hdc, hOldBr);
            SelectObject(hdc, hOldPen);
            DeleteObject(hBr);
            DeleteObject(hPen);
        } else {
            HBRUSH hBr  = CreateSolidBrush(RGB(0, 0, 0));
            HBRUSH hOld = (HBRUSH)SelectObject(hdc, hBr);
            Rectangle(hdc, (int)mx1 - 2, (int)my1 - 2, (int)mx1 + 2, (int)my1 + 2);
            SelectObject(hdc, hOld);
            DeleteObject(hBr);
        }
    }
};

inline const bool g_regPointShape = ShapeFactory::getInstance().registerType(
    "Point", []() { return std::make_unique<PointShape>(); }
);
