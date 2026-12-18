#include "myEditor.h"
#include "editor/shape/shapeFactory.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

MyEditor* MyEditor::instance = nullptr;

MyEditor::MyEditor() : shapeCount(0), selectedIndex(-1), shEditor(nullptr) {
    for (int i = 0; i < N; i++) {
        pcshape[i] = nullptr;
    }
}

MyEditor::~MyEditor() {
    for (int i = 0; i < shapeCount; i++) {
        delete pcshape[i];
        pcshape[i] = nullptr;
    }
    shapeCount = 0;
    selectedIndex = -1;
}

MyEditor& MyEditor::getInstance() {
    if (!instance) {
        instance = new MyEditor();
    }
    return *instance;
}

void MyEditor::destroyInstance() {
    delete instance;
    instance = nullptr;
}

void MyEditor::addObserver(IEditorObserver* observer) {
    if (!observer) return;
    if (std::find(observers.begin(), observers.end(), observer) == observers.end()) {
        observers.push_back(observer);
    }
}

void MyEditor::removeObserver(IEditorObserver* observer) {
    observers.erase(std::remove(observers.begin(), observers.end(), observer), observers.end());
}

void MyEditor::notifyObservers() {
    for (IEditorObserver* obs : observers) {
        if (obs) {
            obs->onShapesChanged();
        }
    }
}

void MyEditor::setEditor(std::unique_ptr<shapeEditor> newEditor) {
    shEditor = std::move(newEditor);
}

bool MyEditor::hasEditor() const {
    return shEditor != nullptr;
}

void MyEditor::OnLBdown(HWND hwnd) {
    if (shEditor) shEditor->OnLBdown(hwnd);
}

void MyEditor::OnLBup(HWND hwnd) {
    if (!shEditor) return;
    std::unique_ptr<shape> s = shEditor->OnLBup(hwnd);
    if (s && shapeCount < N) {
        pcshape[shapeCount++] = s.release();
        notifyObservers();
    }
}

void MyEditor::OnMouseMove(HWND hwnd, LPARAM lParam) {
    if (shEditor) shEditor->OnMouseMove(hwnd, lParam);
}

void MyEditor::OnPaint(HDC hdc) {
    for (int i = 0; i < shapeCount; i++) {
        if (pcshape[i]) {
            pcshape[i]->show(hdc, i == selectedIndex);
        }
    }
    if (shEditor) {
        shEditor->OnPaint(hdc);
    }
}

void MyEditor::clear() {
    for (int i = 0; i < shapeCount; i++) {
        delete pcshape[i];
        pcshape[i] = nullptr;
    }
    shapeCount = 0;
    selectedIndex = -1;
    notifyObservers();
}

int MyEditor::getShapeCount() const {
    return shapeCount;
}

const shape* MyEditor::getShape(int index) const {
    if (index < 0 || index >= shapeCount) return nullptr;
    return pcshape[index];
}

void MyEditor::setSelectedIndex(int index) {
    if (index < -1 || index >= shapeCount) {
        index = -1;
    }
    selectedIndex = index;
}

int MyEditor::getSelectedIndex() const {
    return selectedIndex;
}

bool MyEditor::removeAt(int index) {
    if (index < 0 || index >= shapeCount) return false;

    delete pcshape[index];
    for (int i = index; i < shapeCount - 1; i++) {
        pcshape[i] = pcshape[i + 1];
    }
    pcshape[shapeCount - 1] = nullptr;
    shapeCount--;

    if (selectedIndex == index) {
        selectedIndex = -1;
    } else if (selectedIndex > index) {
        selectedIndex--;
    }

    notifyObservers();
    return true;
}

bool MyEditor::saveToFile(const std::wstring& filePath) const {
    std::filesystem::path path(filePath);
    std::ofstream out(path, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }

    for (int i = 0; i < shapeCount; i++) {
        if (pcshape[i]) {
            pcshape[i]->save(out);
        }
    }
    return out.good();
}

bool MyEditor::loadFromFile(const std::wstring& filePath) {
    std::filesystem::path path(filePath);
    std::ifstream in(path, std::ios::in);
    if (!in.is_open()) {
        return false;
    }

    std::vector<std::unique_ptr<shape>> loaded;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string typeId;
        if (!(iss >> typeId)) continue;

        auto s = ShapeFactory::getInstance().create(typeId);
        if (!s || !s->load(iss)) {
            return false;
        }
        if ((int)loaded.size() < N) {
            loaded.push_back(std::move(s));
        }
    }

    for (int i = 0; i < shapeCount; i++) {
        delete pcshape[i];
        pcshape[i] = nullptr;
    }
    shapeCount = 0;
    selectedIndex = -1;

    for (auto& s : loaded) {
        if (shapeCount < N) {
            pcshape[shapeCount++] = s.release();
        }
    }

    notifyObservers();
    return true;
}
