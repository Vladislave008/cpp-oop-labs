#include "criterion.h"

#include "warehouse_item.h"

#include <utility>

WarehouseCriterion::WarehouseCriterion(int max_weight, std::string warehouse_name)
        : _max_weight(max_weight),
        _warehouse_name(std::move(warehouse_name)) {
}

bool WarehouseCriterion::matches(const WarehouseItem& item) const {
    return item.weight() < _max_weight && item.warehouse_name() == _warehouse_name;
}

bool AllCriterion::matches(const WarehouseItem&) const {
    return true;
}
