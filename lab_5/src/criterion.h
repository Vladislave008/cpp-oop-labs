#pragma once

#include <string>

class WarehouseItem;

class Criterion {
public:
    Criterion() = default;
    Criterion(const Criterion&) = default;
    Criterion(Criterion&&) = default;
    Criterion& operator=(const Criterion&) = default;
    Criterion& operator=(Criterion&&) = default;
    virtual ~Criterion() = default;

    virtual bool matches(const WarehouseItem& item) const = 0;
};

class WarehouseCriterion : public Criterion {
private:
    int _max_weight;
    std::string _warehouse_name;

public:
    WarehouseCriterion(int max_weight, std::string warehouse_name);

    bool matches(const WarehouseItem& item) const override;
};

class AllCriterion : public Criterion {
public:
    bool matches(const WarehouseItem& item) const override;
};
