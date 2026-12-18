#include "module2.h"

int ShowModule2_Window1(HINSTANCE hInstance, HWND hParent, RECT* pPosRect, bool* pHasPos);
int ShowModule2_Window2(HINSTANCE hInstance, HWND hParent, RECT* pPosRect, bool* pHasPos);

void StartModule2(HINSTANCE hInstance, HWND hParent) {
    BOOL wasParentEnabled = (hParent && IsWindowEnabled(hParent));
    if (wasParentEnabled) {
        EnableWindow(hParent, FALSE);
    }

    RECT posRect = {};
    bool hasPos = false;
    int step = 1;

    while (step != 0) {
        if (step == 1) {
            int res = ShowModule2_Window1(hInstance, hParent, &posRect, &hasPos);
            step = (res == 1) ? 2 : 0;
        } else if (step == 2) {
            int res = ShowModule2_Window2(hInstance, hParent, &posRect, &hasPos);
            step = (res == 2) ? 1 : 0;
        }
    }

    if (wasParentEnabled && IsWindow(hParent)) {
        EnableWindow(hParent, TRUE);
        SetActiveWindow(hParent);
    }
}
