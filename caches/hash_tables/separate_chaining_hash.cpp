#include "separate_chaining_hash.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
void SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::copy_nodes(
    const SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>& other
) {
    buckets.assign(other.buckets.size(), nullptr);

    if (other.before_begin == nullptr || other.before_begin->next == nullptr) {
        return;
    }

    if (before_begin == nullptr) {
        before_begin = new NodeBase{};
    }

    NodeBase* tail = before_begin;
    for (const NodeBase* current = other.before_begin->next; current != nullptr; current = current->next) {
        const auto* source = static_cast<const Node*>(current);
        const size_type index = other.bucket(source->entry.first);

        Node* node = allocator.allocate(1);
        std::construct_at(node, source->entry);

        if (buckets[index] == nullptr) {
            buckets[index] = tail;
        }

        tail->next = node;
        tail = node;
    }
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::find_node(const Key& key) -> node_type* {
    return const_cast<Node*>(std::as_const(*this).find_node(key));
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::find_node(const Key& key) const -> const node_type* {
    size_type target_bucket = bucket(key);

    const NodeBase* before = buckets[target_bucket];
    if (before == nullptr) {
        return nullptr;
    }

    for (const NodeBase* current = before->next; current != nullptr; current = current->next) {
        const Node* node = static_cast<const Node*>(current);
        if (bucket(node->entry.first) != target_bucket) {
            break;
        }

        if (this->key_equal_value(node->entry.first, key)) {
            return node;
        }
    }

    return nullptr;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
template <typename K>
Value& SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::find_and_insert(K&& key) {
    const size_type target_bucket = bucket(key);

    NodeBase* before = buckets[target_bucket];
    if (before != nullptr) {
        for (NodeBase* current = before->next; current != nullptr; current = current->next) {
            Node* node = static_cast<Node*>(current);
            if (bucket(node->entry.first) != target_bucket) {
                break;
            }

            if (this->key_equal_value(node->entry.first, key)) {
                return node->entry.second;
            }
        }
    }

    if (before_begin == nullptr) {
        before_begin = new NodeBase{};
    }

    Node* node = allocator.allocate(1);
    std::construct_at(node, std::forward<K>(key));

    if (before != nullptr) {
        node->next = before->next;
        before->next = node;
    } else {
        NodeBase* old_head = before_begin->next;
        if (old_head != nullptr) {
            const auto* old_node = static_cast<const Node*>(old_head);
            buckets[bucket(old_node->entry.first)] = node;
        }

        node->next = old_head;
        before_begin->next = node;
        buckets[target_bucket] = before_begin;
    }

    ++this->elements_count;
    if (this->load_factor() > this->max_load_factor()) {
        this->reserve(this->elements_count * 2);
    }

    return node->entry.second;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::Iterator::operator->() const -> pointer {
    return &node->entry;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::Iterator::operator*() const -> reference {
    return node->entry;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::Iterator&
    SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::Iterator::operator++() {
    if (node != nullptr) {
        node = static_cast<Node*>(node->next);
    }

    return *this;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::Iterator
    SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::Iterator::operator++(int) {
    Iterator copy = *this;
    ++(*this);
    return copy;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::ConstIterator::operator->() const -> pointer {
    return &node->entry;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::ConstIterator::operator*() const -> reference {
    return node->entry;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::ConstIterator&
    SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::ConstIterator::operator++() {
    if (node != nullptr) {
        node = static_cast<const Node*>(node->next);
    }

    return *this;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::ConstIterator
    SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::ConstIterator::operator++(int) {
    ConstIterator copy = *this;
    ++(*this);
    return copy;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::SeparateChainingHash() : Base() {
    buckets.resize(10, nullptr);
    before_begin = static_cast<NodeBase*>(allocator.allocate(1));
    std::construct_at(before_begin);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::~SeparateChainingHash() {
    clear();
    delete before_begin;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::SeparateChainingHash(
    const SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>& other
) : Base(other), allocator(std::allocator_traits<NodeAllocator>::select_on_container_copy_construction(other.allocator)) {
    before_begin = static_cast<NodeBase*>(allocator.allocate(1));
    std::construct_at(before_begin);
    copy_nodes(other);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::SeparateChainingHash(
    SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>&& other
) : Base(other), allocator(std::move(other.allocator)) {
    buckets = std::exchange(other.buckets, std::vector<NodeBase*>(1, nullptr));
    before_begin = std::exchange(other.before_begin, nullptr);
    other.elements_count = 0;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>&
    SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::operator=(
    const SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>& other
) {
    if (this == &other) {
        return *this;
    }

    clear();

    if constexpr (std::allocator_traits<NodeAllocator>::propagate_on_container_copy_assignment::value) {
        allocator = other.allocator;
    }

    Base::operator=(other);
    copy_nodes(other);

    return *this;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>&
    SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::operator=(
    SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>&& other
) {
    if (this == &other) {
        return *this;
    }

    clear();

    using Traits = std::allocator_traits<NodeAllocator>;
    bool can_take_nodes = true;

    if constexpr (Traits::propagate_on_container_move_assignment::value) {
        allocator = std::move(other.allocator);
    } else if constexpr (!Traits::is_always_equal::value) {
        can_take_nodes = allocator == other.allocator;
    }

    if (can_take_nodes) {
        buckets.swap(other.buckets);
        std::swap(before_begin, other.before_begin);
    } else {
        buckets.assign(other.buckets.size(), nullptr);

        if (before_begin == nullptr) {
            before_begin = new NodeBase{};
        }

        NodeBase* tail = before_begin;
        NodeBase* current = other.before_begin ? other.before_begin->next : nullptr;

        for (; current != nullptr; current = current->next) {
            auto* source = static_cast<Node*>(current);
            const size_type index = other.bucket(source->entry.first);

            Node* node = allocator.allocate(1);
            std::construct_at(node, source->entry.first, std::move(source->entry.second));

            if (buckets[index] == nullptr) {
                buckets[index] = tail;
            }

            tail->next = node;
            tail = node;
        }
    }

    Base::operator=(other);
    other.clear();

    return *this;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::allocator_type
    SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::get_allocator() const noexcept {
    return static_cast<allocator_type>(allocator);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::begin() noexcept -> iterator {
    return Iterator(before_begin == nullptr ? nullptr : static_cast<Node*>(before_begin->next));
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::begin() const noexcept -> const_iterator {
    return ConstIterator(before_begin == nullptr ? nullptr : static_cast<const Node*>(before_begin->next));
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::cbegin() const noexcept -> const_iterator {
    return begin();
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::end() noexcept -> iterator {
    return Iterator(nullptr);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::end() const noexcept -> const_iterator {
    return ConstIterator(nullptr);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::cend() const noexcept -> const_iterator {
    return end();
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
void SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::clear() noexcept {
    NodeBase* current = before_begin ? before_begin->next : nullptr;

    while (current != nullptr) {
        NodeBase* next = current->next;
        Node* node = static_cast<Node*>(current);

        std::destroy_at(node);
        allocator.deallocate(node, 1);

        current = next;
    }

    if (before_begin != nullptr) {
        before_begin->next = nullptr;
    }

    std::fill(buckets.begin(), buckets.end(), nullptr);
    this->elements_count = 0;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::size_type
    SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::erase(const Key& key) {
    size_t index = this->hash(key) % buckets.size();

    Node* curr_node = buckets[index];
    Node* prev_node = nullptr;

    while (curr_node != nullptr) {
        if (this->key_equal_value(curr_node->key, key)) {
            if (prev_node == nullptr) {
                buckets[index] = curr_node->next;
            } else {
                prev_node->next = curr_node->next;
            }

            std::destroy_at(curr_node);
            allocator.deallocate(curr_node, 1);

            this->elements_count -= 1;

            return 1;
        }

        prev_node = curr_node;
        curr_node = curr_node->next;
    }

    return 0;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
Value& SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::at(const Key& key) {
    return const_cast<Value&>(std::as_const(*this).at(key));
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
const Value& SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::at(const Key& key) const {
    const Node* node = find_node(key);
    if (node != nullptr) {
        return node->entry.second;
    }

    throw std::out_of_range("");
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
Value& SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::operator[](const Key& key) {
    return find_and_insert(key);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
Value& SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::operator[](Key&& key) {
    return find_and_insert(std::move(key));
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::find(const Key &key) -> iterator {
    return Iterator(find_node(key));
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::find(const Key &key) const -> const_iterator {
    return ConstIterator(find_node(key));
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
bool SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::contains(const Key& key) const {
    return find_node(key) == nullptr ? false : true;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::size_type
    SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::bucket_count() const {
    return buckets.size();
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::bucket_size(
    SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::size_type n
) const -> size_type {
    if (n >= buckets.size()) {
        return 0;
    }

    NodeBase* before = buckets[n];
    if (before == nullptr) {
        return 0;
    }

    size_type count = 0;
    for (const NodeBase* current = before->next; current != nullptr; current = current->next) {
        const auto* node = static_cast<const Node*>(current);
        if (bucket(node->entry.first) != n) {
            break;
        }
        ++count;
    }

    return count;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::size_type
    SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::bucket(const Key& key) const {
    return this->hash(key) % buckets.size();
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
void SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::rehash(
    SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::size_type count
) {
    size_type mininum_buckets = std::max(static_cast<size_type>(
        std::ceil(this->elements_count / static_cast<double>(this->max_load_factor()))
    ), size_type{1});
    size_type new_bucket_count = std::max(count, mininum_buckets);

    std::vector<node_type*> new_buckets;
    new_buckets.resize(new_bucket_count, nullptr);

    for (Node* node : buckets) {
        while (node != nullptr) {
            Node* next_node = node->next;

            size_type new_index = this->hash(node->key) % new_bucket_count;
            node->next = new_buckets[new_index];

            new_buckets[new_index] = node;
            node = next_node;
        }
    }

    buckets = std::move(new_buckets);
}
