#include <gtest/gtest.h>
#include <initializer_list>
#include <stdexcept>
#include <utility>
#include "criterion.h"
#include "search_tree.h"
#include "selection.h"
#include "warehouse_item.h"

namespace {
WarehouseItem sample(int weight) { return WarehouseItem("", "", weight); }
SearchTree make_tree() {
    SearchTree tree;
    for (int weight : {40, 20, 60, 10, 30, 50, 70}) {
        tree.insert(WarehouseItem("A", weight == 20 ? "Other" : "Store", weight));
    }
    return tree;
}
void expect_keys(const Selection& selection, std::initializer_list<int> expected) {
    ASSERT_EQ(selection.size(), expected.size());
    std::size_t i = 0;
    for (int weight : expected) {
        const auto item = selection[i++].lock();
        ASSERT_NE(item, nullptr);
        EXPECT_EQ(item->weight(), weight);
    }
}
void expect_bst(const SearchTree& tree) {
    const auto items = tree.in_order();
    ASSERT_EQ(items.size(), tree.size());
    for (std::size_t i = 1; i < items.size(); ++i) {
        const auto previous = items[i - 1].lock(), current = items[i].lock();
        ASSERT_NE(previous, nullptr);
        ASSERT_NE(current, nullptr);
        EXPECT_LT(previous->weight(), current->weight());
    }
}
}

TEST(SearchTree, InsertRejectsDuplicateWithoutLeaking) {
    SearchTree tree;
    EXPECT_TRUE(tree.insert(WarehouseItem("A", "Store", 10)));
    EXPECT_FALSE(tree.insert(WarehouseItem("B", "Other", 10)));
    EXPECT_EQ(tree.size(), 1u);
    EXPECT_EQ(WarehouseItem::counter(), 1);
    expect_bst(tree);
}

TEST(SearchTree, FindUsesKeyAndMissingKeysExpire) {
    auto tree = make_tree();
    const auto found = tree.find(sample(20)).lock();
    ASSERT_NE(found, nullptr);
    EXPECT_EQ(found->article(), "A");
    EXPECT_EQ(found->warehouse_name(), "Other");
    EXPECT_TRUE(tree.find(sample(999)).expired());
    EXPECT_TRUE(tree.erase(sample(10)));
    EXPECT_TRUE(tree.find(sample(10)).expired());
}

TEST(SearchTree, EmptyTreeHeightAndTraversals) {
    SearchTree tree;
    EXPECT_EQ(tree.size(), 0u);
    EXPECT_EQ(tree.height(), 0u);
    EXPECT_TRUE(tree.in_order().empty());
    EXPECT_TRUE(tree.reverse_order().empty());
    EXPECT_TRUE(tree.select(AllCriterion()).empty());
    EXPECT_FALSE(tree.erase(sample(10)));
    tree.insert(sample(10));
    EXPECT_EQ(tree.height(), 1u);
    const auto full = make_tree();
    EXPECT_EQ(full.height(), 3u);
    expect_keys(full.in_order(), {10, 20, 30, 40, 50, 60, 70});
    expect_keys(full.reverse_order(), {70, 60, 50, 40, 30, 20, 10});
}

TEST(SearchTree, EraseLeafAndMissingKey) {
    auto tree = make_tree();
    EXPECT_TRUE(tree.erase(sample(10)));
    EXPECT_EQ(tree.size(), 6u);
    EXPECT_FALSE(tree.erase(sample(999)));
    EXPECT_EQ(tree.size(), 6u);
    expect_keys(tree.in_order(), {20, 30, 40, 50, 60, 70});
    expect_bst(tree);
    SearchTree leaf;
    leaf.insert(sample(1));
    EXPECT_TRUE(leaf.erase(sample(1)));
    EXPECT_EQ(leaf.size(), 0u);
    EXPECT_EQ(leaf.height(), 0u);
}

TEST(SearchTree, EraseNodeWithOneChild) {
    for (int child : {10, 30}) {
        SearchTree tree;
        tree.insert(sample(20));
        tree.insert(sample(child));
        EXPECT_TRUE(tree.erase(sample(20)));
        EXPECT_EQ(tree.size(), 1u);
        expect_keys(tree.in_order(), {child});
        expect_bst(tree);
    }
}

TEST(SearchTree, EraseTwoChildrenPreservesSuccessorAndItsChild) {
    for (int right : {60, 80}) {
        SearchTree tree;
        for (int weight : {40, 20, right, 70}) tree.insert(sample(weight));
        if (right == 80) tree.insert(sample(60));
        const auto removed = tree.find(sample(40));
        const auto successor = tree.find(sample(60));
        const auto old_size = tree.size();
        EXPECT_TRUE(tree.erase(sample(40)));
        EXPECT_EQ(tree.size(), old_size - 1);
        EXPECT_TRUE(removed.expired());
        EXPECT_FALSE(successor.expired());
        EXPECT_FALSE(tree.find(sample(70)).expired());
        if (right == 60) expect_keys(tree.in_order(), {20, 60, 70});
        else expect_keys(tree.in_order(), {20, 60, 70, 80});
        expect_bst(tree);
    }
}

TEST(SearchTree, CriterionBoundaryAndTreeUnchanged) {
    const auto tree = make_tree();
    const auto height = tree.height();
    const auto selected = tree.select(WarehouseCriterion(50, "Store"));
    expect_keys(selected, {10, 30, 40});
    EXPECT_EQ(tree.select(AllCriterion()).size(), 7u);
    EXPECT_TRUE(tree.select(WarehouseCriterion(0, "Store")).empty());
    EXPECT_EQ(tree.size(), 7u);
    EXPECT_EQ(tree.height(), height);
    expect_keys(tree.in_order(), {10, 20, 30, 40, 50, 60, 70});
}

TEST(Selection, CopyConstructionAndAssignmentAreIndependent) {
    auto tree = make_tree();
    auto first = tree.select(AllCriterion());
    Selection second(first), third;
    third = first;
    second[0].reset();
    EXPECT_FALSE(first[0].expired());
    EXPECT_FALSE(third[0].expired());
    ASSERT_TRUE(tree.erase(sample(40)));
    for (const Selection* selection : {&first, &second, &third}) {
        EXPECT_EQ(selection->size(), 7u);
        EXPECT_TRUE((*selection)[3].expired());
        EXPECT_FALSE((*selection)[1].expired());
    }
}

TEST(Selection, MoveConstructionAndAssignmentEmptySource) {
    const auto tree = make_tree();
    auto source = tree.select(AllCriterion());
    Selection target(std::move(source));
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(source.capacity(), 0u);
    auto assigned = tree.select(WarehouseCriterion(30, "Store"));
    assigned = std::move(target);
    EXPECT_TRUE(target.empty());
    EXPECT_EQ(target.capacity(), 0u);
    expect_keys(assigned, {10, 20, 30, 40, 50, 60, 70});
    source.push_back(tree.find(sample(10)));
    expect_keys(source, {10});
}

TEST(Selection, ArrayGrowthAndIndexBounds) {
    const auto tree = make_tree();
    Selection selected;
    EXPECT_TRUE(selected.empty());
    EXPECT_THROW(selected[0], std::out_of_range);
    std::size_t previous = 0;
    for (int weight : {10, 20, 30, 40, 50, 60, 70}) {
        selected.push_back(tree.find(sample(weight)));
        if (selected.capacity() != previous) {
            EXPECT_EQ(selected.capacity(), previous == 0 ? 1u : previous * 2);
            previous = selected.capacity();
        }
    }
    expect_keys(selected, {10, 20, 30, 40, 50, 60, 70});
    const Selection& view = selected;
    EXPECT_THROW(view[7], std::out_of_range);
}

TEST(SearchTree, MoveConstructionAndAssignmentTransferOwnership) {
    auto source = make_tree();
    SearchTree target(std::move(source));
    EXPECT_EQ(source.size(), 0u);
    EXPECT_EQ(source.height(), 0u);
    SearchTree assigned;
    assigned.insert(sample(999));
    const auto replaced = assigned.find(sample(999));
    assigned = std::move(target);
    EXPECT_TRUE(replaced.expired());
    EXPECT_EQ(target.size(), 0u);
    EXPECT_EQ(target.height(), 0u);
    expect_keys(assigned.in_order(), {10, 20, 30, 40, 50, 60, 70});
    expect_bst(assigned);
}

TEST(SearchTree, DestructionAndEraseExpireLinksAndReleaseRecords) {
    ASSERT_EQ(WarehouseItem::counter(), 0);
    Selection selected;
    {
        auto tree = make_tree();
        selected = tree.select(AllCriterion());
        EXPECT_EQ(WarehouseItem::counter(), 7);
        tree.in_order();
        EXPECT_EQ(WarehouseItem::counter(), 7);
        EXPECT_TRUE(tree.erase(sample(40)));
        EXPECT_EQ(WarehouseItem::counter(), 6);
        EXPECT_EQ(selected.size(), 7u);
        EXPECT_TRUE(selected[3].expired());
    }
    EXPECT_EQ(WarehouseItem::counter(), 0);
    for (std::size_t i = 0; i < selected.size(); ++i) EXPECT_TRUE(selected[i].expired());
}
