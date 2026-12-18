#pragma once
#include <windows.h>
#include <string>

namespace Lab6IPC {
    inline constexpr const wchar_t* LAB6_CLASS = L"Lab6ManagerWindowClass";
    inline constexpr const wchar_t* OBJ2_CLASS = L"Lab6Object2WindowClass";
    inline constexpr const wchar_t* OBJ3_CLASS = L"Lab6Object3WindowClass";

    inline constexpr const wchar_t* OBJ2_EXE   = L"Object2.exe";
    inline constexpr const wchar_t* OBJ3_EXE   = L"Object3.exe";

    inline constexpr ULONG_PTR COPYDATA_PARAMS = 1001;

    struct Lab6Params {
        int n;
        double minVal;
        double maxVal;
    };

    inline UINT msgObj2Done() {
        static UINT msg = RegisterWindowMessageW(L"WM_LAB6_OBJ2_DONE");
        return msg;
    }

    inline UINT msgExecObj3() {
        static UINT msg = RegisterWindowMessageW(L"WM_LAB6_EXEC_OBJ3");
        return msg;
    }

    inline UINT msgObj3Done() {
        static UINT msg = RegisterWindowMessageW(L"WM_LAB6_OBJ3_DONE");
        return msg;
    }

    inline bool writeClipboardText(HWND owner, const std::wstring& text) {
        for (int attempt = 0; attempt < 15; attempt++) {
            if (OpenClipboard(owner)) {
                EmptyClipboard();
                SIZE_T bytes = (text.size() + 1) * sizeof(wchar_t);
                HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
                if (hMem) {
                    void* ptr = GlobalLock(hMem);
                    if (ptr) {
                        memcpy(ptr, text.c_str(), bytes);
                        GlobalUnlock(hMem);
                        SetClipboardData(CF_UNICODETEXT, hMem);
                        CloseClipboard();
                        return true;
                    }
                    GlobalFree(hMem);
                }
                CloseClipboard();
                return false;
            }
            Sleep(15);
        }
        return false;
    }

    inline bool readClipboardText(HWND owner, std::wstring& outText) {
        outText.clear();
        for (int attempt = 0; attempt < 15; attempt++) {
            if (OpenClipboard(owner)) {
                HANDLE hData = GetClipboardData(CF_UNICODETEXT);
                if (hData) {
                    const wchar_t* ptr = static_cast<const wchar_t*>(GlobalLock(hData));
                    if (ptr) {
                        outText = ptr;
                        GlobalUnlock(hData);
                        CloseClipboard();
                        return true;
                    }
                }
                CloseClipboard();
                return false;
            }
            Sleep(15);
        }
        return false;
    }
}
