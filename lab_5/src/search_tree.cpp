#include "search_tree.h"

#include "criterion.h"
#include "selection.h"
#include "warehouse_item.h"

#include <algorithm>
#include <utility>

struct SearchTree::Node {
    std::shared_ptr<WarehouseItem> data;
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;

    explicit Node(std::shared_ptr<WarehouseItem> value)
            : data(std::move(value)) {
    }
};

SearchTree::SearchTree() noexcept = default;

SearchTree::SearchTree(SearchTree&& other) noexcept
        : _root(std::move(other._root)),
        _size(std::exchange(other._size, 0)) {
}

SearchTree& SearchTree::operator=(SearchTree&& other) noexcept {
    if (this != &other) {
        _root = std::move(other._root);
        _size = std::exchange(other._size, 0);
    }
    return *this;
}

SearchTree::~SearchTree() = default;

bool SearchTree::insert(WarehouseItem item) {
    auto value = std::make_shared<WarehouseItem>(std::move(item));
    Node* current = _root.get();
    Node* parent = nullptr;
    bool go_left = false;
    while (current) {
        if (*value < *current->data) {
            parent = current;
            current = current->left.get();
            go_left = true;
        } else if (*current->data < *value) {
            parent = current;
            current = current->right.get();
            go_left = false;
        } else {
            return false;
        }
    }
    auto node = std::make_unique<Node>(std::move(value));
    if (!parent) {
        _root = std::move(node);
    } else if (go_left) {
        parent->left = std::move(node);
    } else {
        parent->right = std::move(node);
    }
    ++_size;
    return true;
}

std::weak_ptr<const WarehouseItem> SearchTree::find(const WarehouseItem& sample) const {
    const Node* current = _root.get();
    while (current) {
        if (sample < *current->data) {
            current = current->left.get();
        } else if (*current->data < sample) {
            current = current->right.get();
        } else {
            return current->data;
        }
    }
    return {};
}

bool SearchTree::erase(const WarehouseItem& sample) noexcept {
    std::unique_ptr<Node>* link = &_root;
    while (*link) {
        Node& node = **link;
        if (sample < *(node.data)) {
            link = &node.left;
        } else if (*(node.data) < sample) {
            link = &node.right;
        } else {
            break;
        }
    }
    if (!*link) {
        return false;
    }

    Node& target = **link;
    if (!target.left && !target.right) {
        link->reset();
    } else if (!target.left) {
        auto removed = std::move(*link);
        *link = std::move(removed->right);
    } else if (!target.right) {
        auto removed = std::move(*link);
        *link = std::move(removed->left);
    } else {
        std::unique_ptr<Node>* successor_link = &target.right;
        while ((*successor_link)->left) {
            successor_link = &(*successor_link)->left;
        }
        std::unique_ptr<Node> successor = std::move(*successor_link);
        *successor_link = std::move(successor->right);
        target.data = std::move(successor->data);
    }
    --_size;
    return true;
}

std::size_t SearchTree::size() const noexcept {
    return _size;
}

std::size_t SearchTree::height() const {
    return node_height(_root.get());
}

std::size_t SearchTree::node_height(const Node* node) noexcept {
    if (!node) {
        return 0;
    }
    return 1 + std::max(node_height(node->left.get()), node_height(node->right.get()));
}

Selection SearchTree::in_order() const {
    Selection out;
    collect_in_order(_root.get(), out);
    return out;
}

Selection SearchTree::reverse_order() const {
    Selection out;
    collect_reverse(_root.get(), out);
    return out;
}

void SearchTree::collect_in_order(const Node* node, Selection& out) {
    if (!node) {
        return;
    }
    collect_in_order(node->left.get(), out);
    out.push_back(node->data);
    collect_in_order(node->right.get(), out);
}

void SearchTree::collect_reverse(const Node* node, Selection& out) {
    if (!node) {
        return;
    }
    collect_reverse(node->right.get(), out);
    out.push_back(node->data);
    collect_reverse(node->left.get(), out);
}

Selection SearchTree::select(const Criterion& criterion) const {
    Selection result;
    collect_selected(_root.get(), criterion, result);
    return result;
}

void SearchTree::collect_selected(const Node* node, const Criterion& criterion, Selection& out) {
    if (!node) {
        return;
    }
    collect_selected(node->left.get(), criterion, out);
    if (criterion.matches(*node->data)) {
        out.push_back(node->data);
    }
    collect_selected(node->right.get(), criterion, out);
}
