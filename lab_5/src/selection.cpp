#include "selection.h"

#include <stdexcept>
#include <utility>

Selection::Selection() noexcept = default;

Selection::Selection(const Selection& other)
        : _size(other._size),
        _capacity(other._size) {
    if (_size == 0) {
        return;
    }
    _data = std::make_unique<std::weak_ptr<const WarehouseItem>[]>(_size);
    for (std::size_t i = 0; i < _size; ++i) {
        _data[i] = other._data[i];
    }
}

Selection::Selection(Selection&& other) noexcept
        : _data(std::move(other._data)),
        _size(std::exchange(other._size, 0)),
        _capacity(std::exchange(other._capacity, 0)) {
}

Selection& Selection::operator=(const Selection& other) {
    if (this != &other) {
        Selection copy(other);
        std::swap(_data, copy._data);
        std::swap(_size, copy._size);
        std::swap(_capacity, copy._capacity);
    }
    return *this;
}

Selection& Selection::operator=(Selection&& other) noexcept {
    if (this != &other) {
        _data = std::move(other._data);
        _size = std::exchange(other._size, 0);
        _capacity = std::exchange(other._capacity, 0);
    }
    return *this;
}

Selection::~Selection() = default;

void Selection::push_back(std::weak_ptr<const WarehouseItem> item) {
    if (_size == _capacity) {
        const std::size_t new_capacity = _capacity == 0 ? 1 : _capacity * 2;
        auto grown = std::make_unique<std::weak_ptr<const WarehouseItem>[]>(new_capacity);
        for (std::size_t i = 0; i < _size; ++i) {
            grown[i] = std::move(_data[i]);
        }
        _data = std::move(grown);
        _capacity = new_capacity;
    }
    _data[_size] = std::move(item);
    ++_size;
}

std::size_t Selection::size() const noexcept {
    return _size;
}

std::size_t Selection::capacity() const noexcept {
    return _capacity;
}

bool Selection::empty() const noexcept {
    return _size == 0;
}

std::weak_ptr<const WarehouseItem>& Selection::operator[](std::size_t index) {
    if (index >= _size) {
        throw std::out_of_range("Selection index out of range");
    }
    return _data[index];
}

const std::weak_ptr<const WarehouseItem>& Selection::operator[](std::size_t index) const {
    if (index >= _size) {
        throw std::out_of_range("Selection index out of range");
    }
    return _data[index];
}
