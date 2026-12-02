#include "warehouse_item.h"

#include <ostream>
#include <stdexcept>
#include <utility>

WarehouseItem::WarehouseItem(std::string article, std::string warehouse_name, int weight)
        : _article(std::move(article)),
        _warehouse_name(std::move(warehouse_name)),
        _weight(weight) {
    if (weight < 0) {
        throw std::invalid_argument("Weight must be non-negative");
    }
    ++_counter;
}

WarehouseItem::WarehouseItem(const WarehouseItem& other) :
        _article(other._article),
        _warehouse_name(other._warehouse_name),
        _weight(other._weight) {
    ++_counter;
}

WarehouseItem::WarehouseItem(WarehouseItem&& other) noexcept
        : _article(std::move(other._article)),
        _warehouse_name(std::move(other._warehouse_name)),
        _weight(other._weight) {
    ++_counter;
}

WarehouseItem::~WarehouseItem() {
    --_counter;
}

const std::string& WarehouseItem::article() const noexcept {
    return _article;
}

const std::string& WarehouseItem::warehouse_name() const noexcept {
    return _warehouse_name;
}

int WarehouseItem::weight() const noexcept {
    return _weight;
}

int WarehouseItem::counter() noexcept {
    return _counter;
}

bool WarehouseItem::operator<(const WarehouseItem& other) const noexcept {
    return _weight < other._weight;
}

bool WarehouseItem::operator==(const WarehouseItem& other) const noexcept {
    return _weight == other._weight;
}

std::ostream& operator<<(std::ostream& os, const WarehouseItem& item) {
    return os << item.article() << '\t' << item.warehouse_name() << '\t' << item.weight();
}
