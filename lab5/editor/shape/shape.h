#pragma once
#include <windows.h>
#include <istream>
#include <ostream>

class shape {
protected:
    long mx1, my1, mx2, my2;

    HPEN createOutlinePen(bool selected) const {
        return CreatePen(PS_SOLID, selected ? 3 : 1, selected ? RGB(255, 0, 0) : RGB(0, 0, 0));
    }

public:
    shape() : mx1(0), my1(0), mx2(0), my2(0) {}
    virtual ~shape() = default;

    virtual void set(long x1, long y1, long x2, long y2) {
        mx1 = x1;
        my1 = y1;
        mx2 = x2;
        my2 = y2;
    }

    long getX1() const { return mx1; }
    long getY1() const { return my1; }
    long getX2() const { return mx2; }
    long getY2() const { return my2; }

    virtual const wchar_t* getName() const = 0;
    virtual const char* getTypeId() const = 0;

    virtual void show(HDC hdc, bool selected = false) = 0;

    virtual void save(std::ostream& os) const {
        os << getTypeId() << ' ' << mx1 << ' ' << my1 << ' ' << mx2 << ' ' << my2 << '\n';
    }

    virtual bool load(std::istream& is) {
        long x1 = 0, y1 = 0, x2 = 0, y2 = 0;
        if (!(is >> x1 >> y1 >> x2 >> y2)) {
            return false;
        }
        set(x1, y1, x2, y2);
        return true;
    }
};
