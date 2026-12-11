#include "separate_chaining_hash.hpp"
#include <algorithm>
#include <cmath>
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

    if (other.before_begin.next == nullptr) {
        return;
    }

    NodeBase* tail = &before_begin;
    for (const NodeBase* current = other.before_begin.next; current != nullptr; current = current->next) {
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
    if (buckets.empty()) {
        return nullptr;
    }

    const size_type target_bucket = bucket(key);

    const NodeBase* before = buckets[target_bucket];
    if (before == nullptr) {
        return nullptr;
    }

    for (const NodeBase* current = before->next; current != nullptr; current = current->next) {
        const auto* node = static_cast<const Node*>(current);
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
Value& SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::find_and_insert_impl(K&& key) {
    if (buckets.empty()) {
        rehash(1);
    }
    
    const size_type target_bucket = bucket(key);

    NodeBase* before = buckets[target_bucket];
    if (before != nullptr) {
        for (NodeBase* current = before->next; current != nullptr; current = current->next) {
            auto* node = static_cast<Node*>(current);
            if (bucket(node->entry.first) != target_bucket) {
                break;
            }

            if (this->key_equal_value(node->entry.first, key)) {
                return node->entry.second;
            }
        }
    }

    Node* node = allocator.allocate(1);
    std::construct_at(node, std::forward<K>(key));

    if (before != nullptr) {
        node->next = before->next;
        before->next = node;
    } else {
        NodeBase* old_head = before_begin.next;
        if (old_head != nullptr) {
            const auto* old_node = static_cast<const Node*>(old_head);
            buckets[bucket(old_node->entry.first)] = node;
        }

        node->next = old_head;
        before_begin.next = node;
        buckets[target_bucket] = &before_begin;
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
Value& SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::find_and_insert(const Key& key) {
    find_and_insert_impl(key);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
Value& SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::find_and_insert(Key&& key) {
    find_and_insert_impl(std::move(key));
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
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::Iterator::operator++() -> Iterator& {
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
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::Iterator::operator++(int) -> Iterator {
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
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::ConstIterator::operator++() -> ConstIterator& {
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
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::ConstIterator::operator++(int) -> ConstIterator {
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
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::SeparateChainingHash()
    : SeparateChainingHash(allocator_type{}) {}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::SeparateChainingHash(
    const allocator_type& alloc
) : Base(), allocator(alloc), buckets(10, nullptr, BucketAllocator(alloc)) {}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::~SeparateChainingHash() {
    clear();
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
) : Base(other), allocator(std::allocator_traits<NodeAllocator>::select_on_container_copy_construction(other.allocator)),
    buckets(BucketAllocator(allocator)) {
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
) : Base(other), allocator(other.allocator), buckets(other.buckets.get_allocator()) {
    const auto* head = static_cast<const Node*>(other.before_begin.next);
    const size_type head_bucket = head ? other.bucket(head->entry.first) : other.buckets.size();

    buckets.swap(other.buckets);
    before_begin.next = std::exchange(other.before_begin.next, nullptr);

    if (head != nullptr) {
        buckets[head_bucket] = &before_begin;
    }

    other.elements_count = 0;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::operator=(
    const SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>& other
) -> SeparateChainingHash& {
    if (this == &other) {
        return *this;
    }

    clear();

    if constexpr (std::allocator_traits<NodeAllocator>::propagate_on_container_copy_assignment::value) {
        const BucketVector empty_buckets(other.buckets.get_allocator());
        buckets = empty_buckets;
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
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::operator=(
    SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>&& other
) -> SeparateChainingHash& {
    if (this == &other) {
        return *this;
    }

    const auto* head = static_cast<const Node*>(other.before_begin.next);
    const size_type head_bucket = head ? other.bucket(head->entry.first) : other.buckets.size();
    clear();

    using Traits = std::allocator_traits<NodeAllocator>;
    const auto take_list = [&] {
        before_begin.next = std::exchange(other.before_begin.next, nullptr);
        if (head != nullptr) {
            buckets[head_bucket] = &before_begin;
        }
    };

    if constexpr (Traits::propagate_on_container_move_assignment::value) {
        allocator = std::move(other.allocator);
        buckets = std::move(other.buckets);
        take_list();
    } else if constexpr (Traits::is_always_equal::value) {
        buckets.swap(other.buckets);
        take_list();
    } else if (allocator == other.allocator) {
        buckets.swap(other.buckets);
        take_list();
    } else {
        buckets.assign(other.buckets.size(), nullptr);

        NodeBase* tail = &before_begin;
        NodeBase* current = other.before_begin.next;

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
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::get_allocator() const noexcept -> allocator_type {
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
    return Iterator(static_cast<Node*>(before_begin.next));
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::begin() const noexcept -> const_iterator {
    return ConstIterator(static_cast<const Node*>(before_begin.next));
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
    NodeBase* current = before_begin.next;

    while (current != nullptr) {
        NodeBase* next = current->next;
        auto* node = static_cast<Node*>(current);

        std::destroy_at(node);
        allocator.deallocate(node, 1);

        current = next;
    }

    before_begin.next = nullptr;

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
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::erase(const Key& key) -> size_type {
    if (buckets.empty()) {
        return 0;
    }
    
    const size_type index = bucket(key);
    NodeBase* before = buckets[index];
    if (before == nullptr) {
        return 0;
    }

    NodeBase* previous = before;
    while (previous->next != nullptr) {
        auto* node = static_cast<Node*>(previous->next);
        if (bucket(node->entry.first) != index) {
            break;
        }

        if (this->key_equal_value(node->entry.first, key)) {
            NodeBase* next = node->next;
            const size_type next_bucket = next == nullptr
                ? buckets.size()
                : bucket(static_cast<const Node*>(next)->entry.first);
            if (next_bucket != index) {
                if (previous == before) {
                    buckets[index] = nullptr;
                }
                if (next != nullptr) {
                    buckets[next_bucket] = previous;
                }
            }
            previous->next = next;
            std::destroy_at(node);
            allocator.deallocate(node, 1);
            --this->elements_count;
            return 1;
        }

        previous = node;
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
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::find(const Key& key) -> iterator {
    return Iterator(find_node(key));
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::find(const Key& key) const -> const_iterator {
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
    return find_node(key) != nullptr;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::bucket_count() const -> size_type {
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
    size_type n
) const -> size_type {
    if (n >= buckets.size()) {
        return 0;
    }

    const NodeBase* before = buckets[n];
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
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::bucket(const Key& key) const -> size_type {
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
    size_type count
) {
    const size_type minimum_buckets = std::max(static_cast<size_type>(
        std::ceil(this->elements_count / static_cast<double>(this->max_load_factor()))
    ), size_type{1});

    const size_type new_bucket_count = std::max(count, minimum_buckets);
    BucketVector new_buckets(new_bucket_count, nullptr, buckets.get_allocator());

    using RehashEntry = std::pair<NodeBase*, size_type>;
    using RehashAllocator =
        typename std::allocator_traits<Allocator>::template rebind_alloc<RehashEntry>;
    std::vector<RehashEntry, RehashAllocator> nodes{RehashAllocator(allocator)};
    nodes.reserve(this->elements_count);
    for (NodeBase* current = before_begin.next;
         current != nullptr;
         current = current->next) {
        const auto* node = static_cast<const Node*>(current);
        nodes.emplace_back(current, this->hash(node->entry.first) % new_bucket_count);
    }

    before_begin.next = nullptr;
    size_type head_bucket = new_bucket_count;
    for (const auto& [node, index] : nodes) {
        NodeBase* before = new_buckets[index];
        if (before == nullptr) {
            before = &before_begin;
            new_buckets[index] = before;
            if (head_bucket != new_bucket_count) {
                new_buckets[head_bucket] = node;
            }
            head_bucket = index;
        }
        node->next = before->next;
        before->next = node;
    }

    buckets.swap(new_buckets);
}
