#pragma once

#include <iosfwd>
#include <string>

class WarehouseItem {
private:
    std::string _article;
    std::string _warehouse_name;
    int _weight;
    inline static int _counter = 0;

public:
    WarehouseItem(std::string article = "", std::string warehouse_name = "", int weight = 0);

    WarehouseItem(const WarehouseItem& other);

    WarehouseItem(WarehouseItem&& other) noexcept;

    WarehouseItem& operator=(const WarehouseItem& other) = default;
    WarehouseItem& operator=(WarehouseItem&& other) noexcept = default;

    ~WarehouseItem();

    const std::string& article() const noexcept;
    const std::string& warehouse_name() const noexcept;
    int weight() const noexcept;
    static int counter() noexcept;

    bool operator<(const WarehouseItem& other) const noexcept;

    bool operator==(const WarehouseItem& other) const noexcept;
};

std::ostream& operator<<(std::ostream& os, const WarehouseItem& item);
