#pragma once
#include <windows.h>
#include <memory>
#include <string>
#include <vector>

#include "editor/shapeEditor.h"
#include "editor/shape/shape.h"

class IEditorObserver {
public:
    virtual ~IEditorObserver() = default;
    virtual void onShapesChanged() = 0;
};

class MyEditor {
public:
    static const int N = 120;

private:
    static MyEditor* instance;

    shape* pcshape[N];
    int shapeCount;
    int selectedIndex;
    std::unique_ptr<shapeEditor> shEditor;
    std::vector<IEditorObserver*> observers;

    MyEditor();
    ~MyEditor();
    MyEditor(const MyEditor&) = delete;
    MyEditor& operator=(const MyEditor&) = delete;

    void notifyObservers();

public:
    static MyEditor& getInstance();
    static void destroyInstance();

    void addObserver(IEditorObserver* observer);
    void removeObserver(IEditorObserver* observer);

    void setEditor(std::unique_ptr<shapeEditor> newEditor);
    bool hasEditor() const;

    void OnLBdown(HWND hwnd);
    void OnLBup(HWND hwnd);
    void OnMouseMove(HWND hwnd, LPARAM lParam);
    void OnPaint(HDC hdc);

    void clear();
    int getShapeCount() const;
    const shape* getShape(int index) const;

    void setSelectedIndex(int index);
    int getSelectedIndex() const;
    bool removeAt(int index);

    bool saveToFile(const std::wstring& filePath) const;
    bool loadFromFile(const std::wstring& filePath);
};
