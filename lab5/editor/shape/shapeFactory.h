#pragma once
#include "shape.h"
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

class ShapeFactory {
public:
    using Creator = std::function<std::unique_ptr<shape>()>;

private:
    std::unordered_map<std::string, Creator> m_creators;

    ShapeFactory() = default;
    ShapeFactory(const ShapeFactory&) = delete;
    ShapeFactory& operator=(const ShapeFactory&) = delete;

public:
    static ShapeFactory& getInstance() {
        static ShapeFactory instance;
        return instance;
    }

    bool registerType(const std::string& typeId, Creator creator) {
        m_creators[typeId] = std::move(creator);
        return true;
    }

    std::unique_ptr<shape> create(const std::string& typeId) const {
        auto it = m_creators.find(typeId);
        if (it == m_creators.end()) {
            return nullptr;
        }
        return it->second();
    }
};
