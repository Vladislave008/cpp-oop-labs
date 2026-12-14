#pragma once

#include <functional>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

template <typename Base, typename... Args>
class FactoryRegistry {
public:
    using Factory = std::function<std::unique_ptr<Base>(Args...)>;
    struct Entry {
        std::string label;
        std::string prompt;
        Factory create;
    };

    void add(std::string key, std::string label, std::string prompt, Factory factory) {
        if (key.empty() || !factory) {
            throw std::invalid_argument("Registry key and factory are required");
        }
        if (!_entries.emplace(std::move(key),
                              Entry{std::move(label), std::move(prompt), std::move(factory)}).second) {
            throw std::invalid_argument("Registry key already exists");
        }
    }

    std::unique_ptr<Base> create(const std::string& key, Args... args) const {
        const auto result = _entries.find(key);
        if (result == _entries.end()) {
            throw std::invalid_argument("Unknown registered type: " + key);
        }
        auto object = result->second.create(std::forward<Args>(args)...);
        if (!object) {
            throw std::invalid_argument("Factory returned a null object");
        }
        return object;
    }

    const std::map<std::string, Entry>& entries() const noexcept { return _entries; }

private:
    std::map<std::string, Entry> _entries;
};
