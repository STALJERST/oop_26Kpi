#include "my_table.h"
#include <commctrl.h>
#include <cwchar>

namespace {
    constexpr int IDC_TABLE_LIST   = 4001;
    constexpr int IDC_TABLE_DELETE = 4002;
    constexpr int IDC_TABLE_CLOSE  = 4003;

#pragma pack(push, 4)
    struct TableDlgTemplate {
        DLGTEMPLATE tmpl;
        WORD menu;
        WORD windowClass;
        wchar_t title[32];
    };
#pragma pack(pop)
}

MyTable::~MyTable() {
    close();
}

void MyTable::setListener(ITableListener* listener) {
    m_listener = listener;
}

bool MyTable::isOpen() const {
    return m_hwnd != nullptr && IsWindow(m_hwnd);
}

HWND MyTable::getHwnd() const {
    return m_hwnd;
}

bool MyTable::open(HWND hwndParent) {
    if (isOpen()) {
        SetForegroundWindow(m_hwnd);
        return true;
    }

    INITCOMMONCONTROLSEX icex{};
    icex.dwSize = sizeof(icex);
    icex.dwICC = ICC_LISTVIEW_CLASSES;
    InitCommonControlsEx(&icex);

    TableDlgTemplate dlg{};
    dlg.tmpl.style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME;
    dlg.tmpl.dwExtendedStyle = WS_EX_TOOLWINDOW;
    dlg.tmpl.cdit = 0;
    dlg.tmpl.x = 0;
    dlg.tmpl.y = 0;
    dlg.tmpl.cx = 260;
    dlg.tmpl.cy = 180;
    dlg.menu = 0;
    dlg.windowClass = 0;
    wcsncpy_s(dlg.title, L"Таблиця об'єктів", _TRUNCATE);

    HINSTANCE hInst = (HINSTANCE)GetWindowLongPtrW(hwndParent, GWLP_HINSTANCE);
    m_hwnd = CreateDialogIndirectParamW(
        hInst,
        &dlg.tmpl,
        hwndParent,
        DlgProc,
        reinterpret_cast<LPARAM>(this)
    );

    if (!m_hwnd) {
        return false;
    }

    if (hwndParent && IsWindow(hwndParent)) {
        RECT rcParent, rcDlg;
        GetWindowRect(hwndParent, &rcParent);
        GetWindowRect(m_hwnd, &rcDlg);
        int x = rcParent.right - (rcDlg.right - rcDlg.left) - 25;
        int y = rcParent.top + 80;
        SetWindowPos(m_hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }

    ShowWindow(m_hwnd, SW_SHOW);
    return true;
}

void MyTable::close() {
    if (m_hwnd && IsWindow(m_hwnd)) {
        DestroyWindow(m_hwnd);
    }
    m_hwnd = nullptr;
    m_hwndList = nullptr;
    m_hwndBtnDelete = nullptr;
    m_hwndBtnClose = nullptr;
    m_selectedIndex = -1;
}

void MyTable::setRows(const std::vector<TableRow>& rows, int selectedIndex) {
    if (!isOpen() || !m_hwndList) return;

    m_isUpdating = true;
    ListView_DeleteAllItems(m_hwndList);

    auto setCellText = [&](int row, int col, const wchar_t* text) {
        LVITEMW lvi{};
        lvi.iSubItem = col;
        lvi.pszText = const_cast<LPWSTR>(text);
        SendMessageW(m_hwndList, LVM_SETITEMTEXTW, (WPARAM)row, (LPARAM)&lvi);
    };

    for (int i = 0; i < (int)rows.size(); i++) {
        wchar_t buf[64];

        swprintf_s(buf, L"%d", i + 1);
        LVITEMW item{};
        item.mask = LVIF_TEXT;
        item.iItem = i;
        item.iSubItem = 0;
        item.pszText = buf;
        SendMessageW(m_hwndList, LVM_INSERTITEMW, 0, (LPARAM)&item);

        setCellText(i, 1, rows[i].name.c_str());

        swprintf_s(buf, L"%ld", rows[i].x1);
        setCellText(i, 2, buf);

        swprintf_s(buf, L"%ld", rows[i].y1);
        setCellText(i, 3, buf);

        swprintf_s(buf, L"%ld", rows[i].x2);
        setCellText(i, 4, buf);

        swprintf_s(buf, L"%ld", rows[i].y2);
        setCellText(i, 5, buf);
    }

    if (selectedIndex >= 0 && selectedIndex < (int)rows.size()) {
        ListView_SetItemState(m_hwndList, selectedIndex, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(m_hwndList, selectedIndex, FALSE);
        m_selectedIndex = selectedIndex;
    } else {
        m_selectedIndex = -1;
    }

    m_isUpdating = false;
    updateDeleteButtonState();
}

void MyTable::updateDeleteButtonState() {
    if (m_hwndBtnDelete) {
        EnableWindow(m_hwndBtnDelete, m_selectedIndex >= 0 ? TRUE : FALSE);
    }
}

void MyTable::onInitDialog(HWND hDlg) {
    m_hwnd = hDlg;
    HINSTANCE hInst = (HINSTANCE)GetWindowLongPtrW(hDlg, GWLP_HINSTANCE);
    HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

    m_hwndList = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        WC_LISTVIEWW,
        L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        0, 0, 100, 100,
        hDlg,
        (HMENU)(INT_PTR)IDC_TABLE_LIST,
        hInst,
        nullptr
    );
    ListView_SetUnicodeFormat(m_hwndList, TRUE);
    ListView_SetExtendedListViewStyle(m_hwndList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    SendMessageW(m_hwndList, WM_SETFONT, (WPARAM)hFont, TRUE);

    struct ColDef {
        const wchar_t* title;
        int width;
        int fmt;
    };
    const ColDef cols[] = {
        { L"№",     36,  LVCFMT_CENTER },
        { L"Назва", 150, LVCFMT_LEFT   },
        { L"x1",    55,  LVCFMT_RIGHT  },
        { L"y1",    55,  LVCFMT_RIGHT  },
        { L"x2",    55,  LVCFMT_RIGHT  },
        { L"y2",    55,  LVCFMT_RIGHT  },
    };
    for (int i = 0; i < 6; i++) {
        LVCOLUMNW lvc{};
        lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
        lvc.fmt = cols[i].fmt;
        lvc.cx = cols[i].width;
        lvc.pszText = const_cast<LPWSTR>(cols[i].title);
        SendMessageW(m_hwndList, LVM_INSERTCOLUMNW, (WPARAM)i, (LPARAM)&lvc);
    }

    m_hwndBtnDelete = CreateWindowW(
        L"BUTTON", L"Вилучити",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, 90, 28,
        hDlg,
        (HMENU)(INT_PTR)IDC_TABLE_DELETE,
        hInst,
        nullptr
    );
    SendMessageW(m_hwndBtnDelete, WM_SETFONT, (WPARAM)hFont, TRUE);

    m_hwndBtnClose = CreateWindowW(
        L"BUTTON", L"Закрити",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, 90, 28,
        hDlg,
        (HMENU)(INT_PTR)IDC_TABLE_CLOSE,
        hInst,
        nullptr
    );
    SendMessageW(m_hwndBtnClose, WM_SETFONT, (WPARAM)hFont, TRUE);

    RECT rc{};
    GetClientRect(hDlg, &rc);
    onSize(rc.right - rc.left, rc.bottom - rc.top);
    updateDeleteButtonState();
}

void MyTable::onSize(int width, int height) {
    const int pad = 8;
    const int btnW = 90;
    const int btnH = 28;
    int listH = height - pad * 3 - btnH;
    if (listH < 40) listH = 40;

    if (m_hwndList) {
        MoveWindow(m_hwndList, pad, pad, width - pad * 2, listH, TRUE);
    }
    int btnY = pad * 2 + listH;
    if (m_hwndBtnDelete) {
        MoveWindow(m_hwndBtnDelete, pad, btnY, btnW, btnH, TRUE);
    }
    if (m_hwndBtnClose) {
        MoveWindow(m_hwndBtnClose, width - pad - btnW, btnY, btnW, btnH, TRUE);
    }
}

void MyTable::onNotify(LPNMHDR pnm) {
    if (!pnm || pnm->hwndFrom != m_hwndList) return;

    if (pnm->code == LVN_ITEMCHANGED && !m_isUpdating) {
        auto* lpnmlv = reinterpret_cast<LPNMLISTVIEW>(pnm);
        if ((lpnmlv->uChanged & LVIF_STATE) != 0) {
            bool wasSelected = (lpnmlv->uOldState & LVIS_SELECTED) != 0;
            bool isSelected  = (lpnmlv->uNewState & LVIS_SELECTED) != 0;
            if (wasSelected != isSelected) {
                int sel = ListView_GetNextItem(m_hwndList, -1, LVNI_SELECTED);
                if (sel != m_selectedIndex) {
                    m_selectedIndex = sel;
                    updateDeleteButtonState();
                    if (m_listener) {
                        m_listener->onTableRowSelected(m_selectedIndex);
                    }
                }
            }
        }
    } else if (pnm->code == LVN_KEYDOWN) {
        auto* pKey = reinterpret_cast<LPNMLVKEYDOWN>(pnm);
        if (pKey->wVKey == VK_DELETE && m_selectedIndex >= 0) {
            int idxToDelete = m_selectedIndex;
            if (m_listener) {
                m_listener->onTableRowDeleted(idxToDelete);
            }
        }
    }
}

void MyTable::onCommand(int id) {
    if (id == IDC_TABLE_DELETE) {
        if (m_selectedIndex >= 0 && m_listener) {
            m_listener->onTableRowDeleted(m_selectedIndex);
        }
    } else if (id == IDC_TABLE_CLOSE || id == IDCANCEL) {
        DestroyWindow(m_hwnd);
    }
}

INT_PTR CALLBACK MyTable::DlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    MyTable* self = reinterpret_cast<MyTable*>(GetWindowLongPtrW(hDlg, DWLP_USER));

    switch (msg) {
    case WM_INITDIALOG:
        self = reinterpret_cast<MyTable*>(lParam);
        SetWindowLongPtrW(hDlg, DWLP_USER, reinterpret_cast<LONG_PTR>(self));
        if (self) {
            self->onInitDialog(hDlg);
        }
        return TRUE;

    case WM_SIZE:
        if (self) {
            self->onSize(LOWORD(lParam), HIWORD(lParam));
        }
        return TRUE;

    case WM_NOTIFY:
        if (self) {
            self->onNotify(reinterpret_cast<LPNMHDR>(lParam));
        }
        return TRUE;

    case WM_COMMAND:
        if (self) {
            self->onCommand(LOWORD(wParam));
        }
        return TRUE;

    case WM_CLOSE:
        DestroyWindow(hDlg);
        return TRUE;

    case WM_DESTROY:
        if (self) {
            ITableListener* listener = self->m_listener;
            self->m_hwnd = nullptr;
            self->m_hwndList = nullptr;
            self->m_hwndBtnDelete = nullptr;
            self->m_hwndBtnClose = nullptr;
            self->m_selectedIndex = -1;
            if (listener) {
                listener->onTableClosed();
            }
        }
        return TRUE;
    }

    return FALSE;
}
