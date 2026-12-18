#pragma once
#include <windows.h>
#include <string>
#include <vector>

struct TableRow {
    std::wstring name;
    long x1 = 0;
    long y1 = 0;
    long x2 = 0;
    long y2 = 0;
};

class ITableListener {
public:
    virtual ~ITableListener() = default;
    virtual void onTableRowSelected(int index) = 0;
    virtual void onTableRowDeleted(int index) = 0;
    virtual void onTableClosed() = 0;
};

class MyTable {
private:
    HWND m_hwnd = nullptr;
    HWND m_hwndList = nullptr;
    HWND m_hwndBtnDelete = nullptr;
    HWND m_hwndBtnClose = nullptr;
    ITableListener* m_listener = nullptr;
    bool m_isUpdating = false;
    int m_selectedIndex = -1;

    static INT_PTR CALLBACK DlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
    void onInitDialog(HWND hDlg);
    void onSize(int width, int height);
    void onNotify(LPNMHDR pnm);
    void onCommand(int id);
    void updateDeleteButtonState();

public:
    MyTable() = default;
    ~MyTable();

    MyTable(const MyTable&) = delete;
    MyTable& operator=(const MyTable&) = delete;

    void setListener(ITableListener* listener);
    bool open(HWND hwndParent);
    void close();
    bool isOpen() const;
    HWND getHwnd() const;

    void setRows(const std::vector<TableRow>& rows, int selectedIndex = -1);
};
