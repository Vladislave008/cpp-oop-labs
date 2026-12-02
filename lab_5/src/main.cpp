#include "criterion.h"
#include "search_tree.h"
#include "selection.h"
#include "warehouse_item.h"

#include <cstddef>
#include <iostream>

namespace {

void print_selection(const Selection& items, const char* title) {
    std::cout << title << " (" << items.size() << " references):\n";
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (const auto item = items[i].lock()) {
            std::cout << '\t' << *item << '\n';
        } else {
            std::cout << "\texpired\n";
        }
    }
}

}

int main() {
    SearchTree tree;
    tree.insert(WarehouseItem("A-101", "Warehouse-1", 1200));
    tree.insert(WarehouseItem("A-102", "Warehouse-2", 800));
    tree.insert(WarehouseItem("A-103", "Warehouse-1", 2500));
    tree.insert(WarehouseItem("A-104", "Warehouse-2", 450));
    tree.insert(WarehouseItem("A-105", "Warehouse-1", 1750));
    tree.insert(WarehouseItem("A-106", "Warehouse-1", 990));

    print_selection(tree.in_order(), "In-order traversal");

    const WarehouseCriterion criterion(2000, "Warehouse-1");
    Selection selected = tree.select(criterion);
    print_selection(selected, "Selection: weight < 2000 g and warehouse = Warehouse-1");

    tree.erase(WarehouseItem("", "", 1200));
    print_selection(selected, "Selection after removing the item weighing 1200 g");

    return 0;
}
