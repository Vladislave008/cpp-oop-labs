#pragma once

#include <algorithm>
#include <iterator>
#include <map>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

template <typename T>
class IRepository {
public:
    virtual ~IRepository() = default;
    virtual const T* find(int id) const = 0;
    virtual std::vector<const T*> all() const = 0;
    virtual void insert(int id, std::unique_ptr<T> record) = 0;
    virtual void replace(int id, std::unique_ptr<T> record) = 0;
    virtual bool erase(int id) = 0;
};

template <typename T>
class MapRepository final : public IRepository<T> {
public:
    const T* find(int id) const override {
        const auto it = _records.find(id);
        return it == _records.end() ? nullptr : it->second.get();
    }

    std::vector<const T*> all() const override {
        std::vector<const T*> result;
        result.reserve(_records.size());
        std::transform(_records.begin(), _records.end(), std::back_inserter(result),
                       [](const auto& entry) { return entry.second.get(); });
        return result;
    }

    void insert(int id, std::unique_ptr<T> record) override {
        if (!record) {
            throw std::invalid_argument("Record must not be null");
        }
        if (!_records.emplace(id, std::move(record)).second) {
            throw std::invalid_argument("This ID already exists");
        }
    }

    void replace(int id, std::unique_ptr<T> record) override {
        if (!record) {
            throw std::invalid_argument("Record must not be null");
        }
        const auto it = _records.find(id);
        if (it == _records.end()) {
            throw std::out_of_range("Record not found");
        }
        it->second = std::move(record);
    }

    bool erase(int id) override { return _records.erase(id) != 0; }

private:
    std::map<int, std::unique_ptr<T>> _records;
};
