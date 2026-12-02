#pragma once

#include <cstddef>
#include <memory>

class WarehouseItem;

class Selection {
private:
    std::unique_ptr<std::weak_ptr<const WarehouseItem>[]> _data;
    std::size_t _size = 0;
    std::size_t _capacity = 0;

public:
    Selection() noexcept;

    Selection(const Selection& other);

    Selection(Selection&& other) noexcept;

    Selection& operator=(const Selection& other);

    Selection& operator=(Selection&& other) noexcept;

    ~Selection();

    void push_back(std::weak_ptr<const WarehouseItem> item);

    std::size_t size() const noexcept;
    std::size_t capacity() const noexcept;
    bool empty() const noexcept;

    std::weak_ptr<const WarehouseItem>& operator[](std::size_t index);
    const std::weak_ptr<const WarehouseItem>& operator[](std::size_t index) const;
};
