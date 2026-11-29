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
    storage.resize(other.storage.size(), nullptr);
    for (size_t index = 0; index < storage.size(); index++) {
        Node* other_node = other.storage[index];
        Node* this_node = nullptr;
        while (other_node != nullptr) {
            Node* new_node = allocator.allocate(1);
            std::construct_at(new_node, other_node->key, other_node->value);

            if (this_node == nullptr) {
                storage[index] = new_node;
            } else {
                this_node->next = new_node;
            }

            this_node = new_node;
            other_node = other_node->next;
        }
    }
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::find_node(const Key& key) ->
    std::pair<size_type, node_type*> {
    auto result = std::as_const(*this).find_node(key);
    return std::make_pair(result.first, const_cast<Node*>(result.second));
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::find_node(const Key& key) const ->
    std::pair<size_type, const node_type*> {
    size_t index = this->hash(key) % storage.size();

    const Node* curr_node = storage[index];
    while (curr_node != nullptr) {
        if (this->key_equal_value(curr_node->entry.first, key)) {
            return std::make_pair(index, curr_node);
        }

        if (curr_node->next == nullptr) {
            break;
        }

        curr_node = curr_node->next;
    }

    return std::make_pair(storage.size(), nullptr);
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
    size_t index = this->hash(key) % storage.size();

    Node* curr_node = storage[index];
    while (curr_node != nullptr) {
        if (this->key_equal_value(curr_node->key, key)) {
            return curr_node->value;
        }

        if (curr_node->next == nullptr) {
            break;
        }

        curr_node = curr_node->next;
    }

    Node* node = allocator.allocate(1);
    std::construct_at(node, std::forward<K>(key));

    if (curr_node == nullptr) {
        storage[index] = node;
    } else {
        curr_node->next = node;
    }

    this->elements_count += 1;

    if (load_factor() > this->max_load_factor()) {
        reserve(this->elements_count * 2);
    }

    return node->value;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::first_nonempty_bucket() const -> size_type {
    for (size_type index = 0; index < storage.size(); index++) {
        if (storage[index] == nullptr) {
            continue;
        }
        return index;
    }

    return storage.size();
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
    if (node->next != nullptr) {
        node = node->next;
    } else if (index < bucket_count) {
        for (size_type i = index + 1; i < bucket_count; i++) {
            if (buffer[i] == nullptr) {
                continue;
            }
            
            index = i;
            node = buffer[i];

            return *this;
        }

        index = bucket_count;
        node = nullptr;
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
    if (node->next != nullptr) {
        node = node->next;
    } else if (index < bucket_count) {
        for (size_type i = index + 1; i < bucket_count; i++) {
            if (buffer[i] == nullptr) {
                continue;
            }
            
            index = i;
            node = buffer[i];

            return *this;
        }

        index = bucket_count;
        node = nullptr;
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
    storage.resize(10, nullptr);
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
    storage = std::move(other.storage);
    other.storage.assign(1, nullptr);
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

    copy_nodes(other);
    Base::operator=(other);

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

    if constexpr (std::allocator_traits<NodeAllocator>::propagate_on_container_move_assignment::value) {
        allocator = std::move(other.allocator);
        storage.swap(other.storage);
    } else if constexpr (std::allocator_traits<NodeAllocator>::is_always_equal::value) {
        storage.swap(other.storage);
    } else if (allocator == other.allocator) {
        storage.swap(other.storage);
    } else {
        storage.resize(other.storage.size(), nullptr);
        for (size_t index = 0; index < storage.size(); index++) {
            Node* other_node = other.storage[index];
            Node* this_node = nullptr;
            while (other_node != nullptr) {
                Node* new_node = allocator.allocate(1);
                std::construct_at(new_node, std::move(other_node->key), std::move(other_node->value));

                if (this_node == nullptr) {
                    storage[index] = new_node;
                } else {
                    this_node->next = new_node;
                }

                this_node = new_node;
                other_node = other_node->next;
            }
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
    if (this->elements_count == 0) {
        return Iterator(storage.data(), storage.size(), storage.size(), nullptr);
    }

    size_type index = first_nonempty_bucket();
    Node* node = index == storage.size() ? nullptr : storage[index];

    return Iterator(storage.data(), storage.size(), index, node);
}


template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::begin() const noexcept -> const_iterator {
    if (this->elements_count == 0) {
        return ConstIterator(storage.data(), storage.size(), storage.size(), nullptr);
    }

    size_type index = first_nonempty_bucket();
    Node* node = index == storage.size() ? nullptr : storage[index];

    return ConstIterator(storage.data(), storage.size(), index, node);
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
void SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::clear() noexcept {
    for (Node*& node : storage) {
        while (node != nullptr) {
            Node* next_node = node->next;

            std::destroy_at(node);
            allocator.deallocate(node, 1);

            node = next_node;
        }
    }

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
    size_t index = this->hash(key) % storage.size();

    Node* curr_node = storage[index];
    Node* prev_node = nullptr;

    while (curr_node != nullptr) {
        if (this->key_equal_value(curr_node->key, key)) {
            if (prev_node == nullptr) {
                storage[index] = curr_node->next;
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
    const auto& pair = find_node(key);
    if (pair.second != nullptr) {
        return pair.second->value;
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
    const auto& pair = find_node(key);
    return Iterator(storage.data(), storage.size(), pair.first, pair.second);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::find(const Key &key) const -> const_iterator {
    const auto& pair = find_node(key);
    return ConstIterator(storage.data(), storage.size(), pair.first, pair.second);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
bool SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::contains(const Key& key) const {
    const auto& pair = find_node(key);
    if (pair.second != nullptr) {
        return true;
    }

    return false;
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
    return storage.size();
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::size_type
    SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::bucket_size(
        SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::size_type n
    ) const {
    if (n >= storage.size()) {
        return 0;
    }

    Node* curr_node = storage[n];

    size_type count = 0;
    while (curr_node != nullptr) {
        count += 1;
        curr_node = curr_node->next;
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
    size_t index = this->hash(key) % storage.size();
    return index;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
float SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::load_factor() const {
    return static_cast<float>(this->elements_count) / storage.size();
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
    size_type mininum_backets = std::max(static_cast<size_type>(
        std::ceil(this->elements_count / static_cast<double>(this->max_load_factor()))
    ), size_type{1});
    size_type new_backet_count = std::max(count, mininum_backets);

    std::vector<node_type*> new_storage;
    new_storage.resize(new_backet_count, nullptr);

    for (Node* node : storage) {
        while (node != nullptr) {
            Node* next_node = node->next;

            size_type new_index = this->hash(node->key) % new_backet_count;
            node->next = new_storage[new_index];

            new_storage[new_index] = node;
            node = next_node;
        }
    }

    storage = std::move(new_storage);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator    
>
void SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::reserve(
    SeparateChainingHash<Key, Value, Hash, KeyEqual, Allocator>::size_type count
) {
    rehash(std::ceil(count / static_cast<double>(this->max_load_factor())));
}
