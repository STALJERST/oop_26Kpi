#pragma once
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <memory>
#include <string>
#include <vector>

#include "resource.h"
#include "myEditor.h"
#include "my_table.h"
#include "toolbar.h"
#include "editor/pointEditor.h"
#include "editor/lineEditor.h"
#include "editor/rectEditor.h"
#include "editor/ellipseEditor.h"
#include "editor/lineWithCirclesEditor.h"
#include "editor/cubeEditor.h"

class MainWindow : public ITableListener, public IEditorObserver {
private:
    HWND m_hwnd = nullptr;
    HMENU m_hMenu = nullptr;
    Toolbar m_toolbar;
    MyTable m_table;
    int m_currentType = 0;

    void updateTitle() {
        const wchar_t* shapeName = L"Не обрано";
        switch (m_currentType) {
        case 1: shapeName = L"Крапка"; break;
        case 2: shapeName = L"Лінія"; break;
        case 3: shapeName = L"Прямокутник"; break;
        case 4: shapeName = L"Еліпс"; break;
        case 5: shapeName = L"Лінія з кружечками"; break;
        case 6: shapeName = L"Каркас куба"; break;
        }

        wchar_t title[256];
        wsprintfW(title, L"Лабораторна 5 (Ж=18, Singleton MyEditor) - Поточний об'єкт: %s", shapeName);
        SetWindowTextW(m_hwnd, title);
    }

    void updateTableMenuCheck() {
        if (!m_hMenu) return;
        UINT state = m_table.isOpen() ? MF_CHECKED : MF_UNCHECKED;
        CheckMenuItem(m_hMenu, IDM_TABLE_TOGGLE, MF_BYCOMMAND | state);
        DrawMenuBar(m_hwnd);
    }

    void syncTable() {
        if (!m_table.isOpen()) return;
        MyEditor& ed = MyEditor::getInstance();
        int count = ed.getShapeCount();
        std::vector<TableRow> rows;
        rows.reserve(count);
        for (int i = 0; i < count; i++) {
            const shape* s = ed.getShape(i);
            if (s) {
                rows.push_back({ s->getName(), s->getX1(), s->getY1(), s->getX2(), s->getY2() });
            }
        }
        m_table.setRows(rows, ed.getSelectedIndex());
    }

    void selectShapeType(int type) {
        MyEditor& ed = MyEditor::getInstance();
        m_currentType = type;
        switch (type) {
        case 1:
            ed.setEditor(std::make_unique<pointEditor>());
            m_toolbar.checkButton(IDM_CREATE_POINT);
            break;
        case 2:
            ed.setEditor(std::make_unique<lineEditor>());
            m_toolbar.checkButton(IDM_CREATE_LINE);
            break;
        case 3:
            ed.setEditor(std::make_unique<rectEditor>());
            m_toolbar.checkButton(IDM_CREATE_RECT);
            break;
        case 4:
            ed.setEditor(std::make_unique<ellipseEditor>());
            m_toolbar.checkButton(IDM_CREATE_ELLIPSE);
            break;
        case 5:
            ed.setEditor(std::make_unique<lineWithCirclesEditor>());
            m_toolbar.checkButton(IDM_CREATE_LINE_O_O);
            break;
        case 6:
            ed.setEditor(std::make_unique<cubeEditor>());
            m_toolbar.checkButton(IDM_CREATE_CUBE);
            break;
        }
        updateTitle();
    }

    void saveShapesDialog() {
        wchar_t filePath[MAX_PATH] = L"shapes.txt";
        OPENFILENAMEW ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = m_hwnd;
        ofn.lpstrFilter = L"Текстові файли (*.txt)\0*.txt\0Усі файли (*.*)\0*.*\0";
        ofn.lpstrFile = filePath;
        ofn.nMaxFile = MAX_PATH;
        ofn.lpstrDefExt = L"txt";
        ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;

        if (GetSaveFileNameW(&ofn)) {
            if (!MyEditor::getInstance().saveToFile(filePath)) {
                MessageBoxW(m_hwnd, L"Не вдалося зберегти файл об'єктів.", L"Помилка", MB_OK | MB_ICONERROR);
            }
        }
    }

    void openShapesDialog() {
        wchar_t filePath[MAX_PATH] = L"";
        OPENFILENAMEW ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = m_hwnd;
        ofn.lpstrFilter = L"Текстові файли (*.txt)\0*.txt\0Усі файли (*.*)\0*.*\0";
        ofn.lpstrFile = filePath;
        ofn.nMaxFile = MAX_PATH;
        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

        if (GetOpenFileNameW(&ofn)) {
            if (!MyEditor::getInstance().loadFromFile(filePath)) {
                MessageBoxW(m_hwnd, L"Не вдалося завантажити об'єкти з файлу.", L"Помилка", MB_OK | MB_ICONERROR);
            } else {
                InvalidateRect(m_hwnd, nullptr, TRUE);
            }
        }
    }

    void toggleTable() {
        if (m_table.isOpen()) {
            m_table.close();
            MyEditor::getInstance().setSelectedIndex(-1);
            InvalidateRect(m_hwnd, nullptr, TRUE);
        } else {
            m_table.open(m_hwnd);
            syncTable();
        }
        updateTableMenuCheck();
    }

public:
    MainWindow() = default;
    ~MainWindow() override = default;

    HWND getHwnd() const { return m_hwnd; }
    HWND getTableHwnd() const { return m_table.getHwnd(); }

    void onShapesChanged() override {
        syncTable();
        if (m_hwnd) {
            InvalidateRect(m_hwnd, nullptr, TRUE);
        }
    }

    void onTableRowSelected(int index) override {
        MyEditor::getInstance().setSelectedIndex(index);
        if (m_hwnd) {
            InvalidateRect(m_hwnd, nullptr, TRUE);
        }
    }

    void onTableRowDeleted(int index) override {
        MyEditor::getInstance().removeAt(index);
    }

    void onTableClosed() override {
        MyEditor::getInstance().setSelectedIndex(-1);
        updateTableMenuCheck();
        if (m_hwnd) {
            InvalidateRect(m_hwnd, nullptr, TRUE);
        }
    }

    LRESULT OnCreate(HWND hwnd) {
        m_hwnd = hwnd;
        MyEditor::getInstance().addObserver(this);
        m_table.setListener(this);

        m_hMenu = CreateMenu();
        HMENU hSubMenuFile    = CreatePopupMenu();
        HMENU hSubMenuObjects = CreatePopupMenu();
        HMENU hSubMenuTable   = CreatePopupMenu();
        HMENU hSubMenuHelp    = CreatePopupMenu();

        AppendMenuW(hSubMenuFile, MF_STRING, IDM_FILE_OPEN,  L"Відкрити...");
        AppendMenuW(hSubMenuFile, MF_STRING, IDM_FILE_SAVE,  L"Зберегти...");
        AppendMenuW(hSubMenuFile, MF_STRING, IDM_FILE_CLEAR, L"Очистити");
        AppendMenuW(hSubMenuFile, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hSubMenuFile, MF_STRING, IDM_FILE_EXIT,  L"Вихід");

        AppendMenuW(hSubMenuObjects, MF_STRING, IDM_CREATE_POINT,      L"Крапка");
        AppendMenuW(hSubMenuObjects, MF_STRING, IDM_CREATE_LINE,       L"Лінія");
        AppendMenuW(hSubMenuObjects, MF_STRING, IDM_CREATE_RECT,       L"Прямокутник");
        AppendMenuW(hSubMenuObjects, MF_STRING, IDM_CREATE_ELLIPSE,    L"Еліпс");
        AppendMenuW(hSubMenuObjects, MF_STRING, IDM_CREATE_LINE_O_O,   L"Лінія з кружечками");
        AppendMenuW(hSubMenuObjects, MF_STRING, IDM_CREATE_CUBE,       L"Каркас куба");

        AppendMenuW(hSubMenuTable, MF_STRING, IDM_TABLE_TOGGLE, L"Вікно таблиці");

        AppendMenuW(hSubMenuHelp, MF_STRING | MF_GRAYED, 0, L"Про програму");

        AppendMenuW(m_hMenu, MF_POPUP, (UINT_PTR)hSubMenuFile,    L"Файл");
        AppendMenuW(m_hMenu, MF_POPUP, (UINT_PTR)hSubMenuObjects, L"Об'єкти");
        AppendMenuW(m_hMenu, MF_POPUP, (UINT_PTR)hSubMenuTable,   L"Таблиця");
        AppendMenuW(m_hMenu, MF_POPUP, (UINT_PTR)hSubMenuHelp,    L"Довідка");
        SetMenu(hwnd, m_hMenu);

        m_toolbar.create(hwnd);
        updateTitle();
        updateTableMenuCheck();
        return 0;
    }

    LRESULT OnCommand(HWND hwnd, WPARAM wParam, LPARAM) {
        int id = LOWORD(wParam);
        switch (id) {
        case IDM_CREATE_POINT:      selectShapeType(1); break;
        case IDM_CREATE_LINE:       selectShapeType(2); break;
        case IDM_CREATE_RECT:       selectShapeType(3); break;
        case IDM_CREATE_ELLIPSE:    selectShapeType(4); break;
        case IDM_CREATE_LINE_O_O:   selectShapeType(5); break;
        case IDM_CREATE_CUBE:       selectShapeType(6); break;

        case IDM_FILE_OPEN:
            openShapesDialog();
            break;
        case IDM_FILE_SAVE:
            saveShapesDialog();
            break;
        case IDM_FILE_CLEAR:
            MyEditor::getInstance().clear();
            break;
        case IDM_FILE_EXIT:
            DestroyWindow(hwnd);
            break;

        case IDM_TABLE_TOGGLE:
            toggleTable();
            break;
        }
        return 0;
    }

    LRESULT OnNotify(HWND, WPARAM, LPARAM lParam) {
        LPNMHDR lpnm = (LPNMHDR)lParam;

        if (lpnm->code == TTN_GETDISPINFOW) {
            LPNMTTDISPINFOW lpdi = (LPNMTTDISPINFOW)lParam;
            switch (lpdi->hdr.idFrom) {
            case IDM_CREATE_POINT:      lpdi->lpszText = (LPWSTR)L"Крапка"; break;
            case IDM_CREATE_LINE:       lpdi->lpszText = (LPWSTR)L"Лінія"; break;
            case IDM_CREATE_RECT:       lpdi->lpszText = (LPWSTR)L"Прямокутник"; break;
            case IDM_CREATE_ELLIPSE:    lpdi->lpszText = (LPWSTR)L"Еліпс"; break;
            case IDM_CREATE_LINE_O_O:   lpdi->lpszText = (LPWSTR)L"Лінія з кружечками"; break;
            case IDM_CREATE_CUBE:       lpdi->lpszText = (LPWSTR)L"Каркас куба"; break;
            }
            return 0;
        }

        if (lpnm->code == NM_CUSTOMDRAW && lpnm->hwndFrom == m_toolbar.getHwnd()) {
            LPNMTBCUSTOMDRAW lpNMCustomDraw = (LPNMTBCUSTOMDRAW)lParam;
            switch (lpNMCustomDraw->nmcd.dwDrawStage) {
            case CDDS_PREPAINT:
                return CDRF_NOTIFYITEMDRAW;
            case CDDS_ITEMPREPAINT:
                return CDRF_NOTIFYPOSTPAINT;
            case CDDS_ITEMPOSTPAINT: {
                int cmdId = (int)lpNMCustomDraw->nmcd.dwItemSpec;
                m_toolbar.drawButtonGlyph(lpNMCustomDraw->nmcd.hdc, cmdId, lpNMCustomDraw->nmcd.rc);
                return CDRF_DODEFAULT;
            }
            }
        }

        return 0;
    }

    LRESULT OnLButtonDown(HWND hwnd) {
        MyEditor::getInstance().OnLBdown(hwnd);
        return 0;
    }

    LRESULT OnMouseMove(HWND hwnd, LPARAM lParam) {
        MyEditor::getInstance().OnMouseMove(hwnd, lParam);
        return 0;
    }

    LRESULT OnLButtonUp(HWND hwnd) {
        MyEditor::getInstance().OnLBup(hwnd);
        InvalidateRect(hwnd, nullptr, TRUE);
        return 0;
    }

    LRESULT OnPaint(HWND hwnd) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        MyEditor::getInstance().OnPaint(hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    LRESULT OnSize(HWND, WPARAM, LPARAM) {
        m_toolbar.onResize();
        return 0;
    }

    LRESULT OnDestroy(HWND) {
        m_table.setListener(nullptr);
        m_table.close();
        MyEditor::getInstance().removeObserver(this);
        MyEditor::destroyInstance();
        PostQuitMessage(0);
        return 0;
    }
};
