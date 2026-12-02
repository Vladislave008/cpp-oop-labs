#include <gtest/gtest.h>
#include <sstream>
#include <stdexcept>
#include <utility>
#include "warehouse_item.h"

TEST(WarehouseItem, FieldsValidationAndComparison) {
    const WarehouseItem a("A", "Store", 100), b("B", "Other", 100), c("C", "Store", 200);
    EXPECT_EQ(a.article(), "A");
    EXPECT_EQ(a.warehouse_name(), "Store");
    EXPECT_EQ(a.weight(), 100);
    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a < b);
    EXPECT_FALSE(b < a);
    EXPECT_TRUE(a < c);
    EXPECT_FALSE(c < a);
    EXPECT_FALSE(a == c);
    EXPECT_EQ(WarehouseItem().weight(), 0);
    EXPECT_THROW(WarehouseItem("", "", -1), std::invalid_argument);
    std::ostringstream out;
    out << a;
    EXPECT_EQ(out.str(), "A\tStore\t100");
}

TEST(WarehouseItem, SpecialMembersMaintainCounter) {
    ASSERT_EQ(WarehouseItem::counter(), 0);
    {
        WarehouseItem a("A", "Store", 100);
        WarehouseItem b(a);
        WarehouseItem c(std::move(a));
        EXPECT_EQ(WarehouseItem::counter(), 3);
        EXPECT_EQ(b.article(), "A");
        EXPECT_EQ(c.article(), "A");
        a = b;
        b = std::move(c);
        EXPECT_EQ(WarehouseItem::counter(), 3);
        EXPECT_EQ(b.weight(), 100);
        EXPECT_THROW(WarehouseItem("", "", -1), std::invalid_argument);
        EXPECT_EQ(WarehouseItem::counter(), 3);
    }
    EXPECT_EQ(WarehouseItem::counter(), 0);
}
