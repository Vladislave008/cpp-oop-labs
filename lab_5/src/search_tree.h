#pragma once

#include <cstddef>
#include <memory>
#include "selection.h"

class WarehouseItem;
class Criterion;
class Selection;

class SearchTree {
private:
    struct Node;

    std::unique_ptr<Node> _root;
    std::size_t _size = 0;

    static std::size_t node_height(const Node* node) noexcept;
    static void collect_in_order(const Node* node, Selection& out);
    static void collect_reverse(const Node* node, Selection& out);
    static void collect_selected(const Node* node, const Criterion& criterion, Selection& out);

public:
    SearchTree() noexcept;

    SearchTree(const SearchTree&) = delete;
    SearchTree& operator=(const SearchTree&) = delete;

    SearchTree(SearchTree&& other) noexcept;
    SearchTree& operator=(SearchTree&& other) noexcept;

    ~SearchTree();

    bool insert(WarehouseItem item);
    std::weak_ptr<const WarehouseItem> find(const WarehouseItem& sample) const;
    bool erase(const WarehouseItem& sample) noexcept;

    std::size_t size() const noexcept;
    std::size_t height() const;

    Selection in_order() const;
    Selection reverse_order() const;

    Selection select(const Criterion& criterion) const;
};
