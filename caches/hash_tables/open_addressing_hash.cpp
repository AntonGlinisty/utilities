#include "open_addressing_hash.hpp"
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::OpenAddressingHash() :
    OpenAddressingHash(allocator_type{}) {}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::OpenAddressingHash(
    const allocator_type& alloc
) : Base(), allocator(alloc), buckets(10, SlotAllocator(alloc)), first_element_index(10) {}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::~OpenAddressingHash() {
    clear();
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::OpenAddressingHash(
    const OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>& other
) : Base(other), allocator(std::allocator_traits<SlotAllocator>::select_on_container_copy_construction(other.allocator)),
    buckets(other.buckets, SlotAllocator(allocator)), first_element_index(other.first_element_index) {}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::OpenAddressingHash(
    OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>&& other
) : Base(other), allocator(other.allocator), buckets(std::move(other.buckets), allocator), first_element_index(other.first_element_index) {
    other.clear();
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::operator=(
    const OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>& other
) -> OpenAddressingHash& {
    if (this == &other) {
        return *this;
    }

    constexpr bool propagate_allocator = std::allocator_traits<SlotAllocator>::propagate_on_container_copy_assignment::value;
    BucketVector copied_buckets(
        other.buckets,
        propagate_allocator ? other.allocator : buckets.get_allocator()
    );

    if constexpr (propagate_allocator) {
        allocator = other.allocator;

        std::destroy_at(std::addressof(buckets));
        std::construct_at(std::addressof(buckets), std::move(copied_buckets));
    } else {
        buckets.swap(copied_buckets);
    }

    first_element_index = other.first_element_index;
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
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::operator=(
    OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>&& other
) -> OpenAddressingHash& {
    if (this == &other) {
        return *this;
    }

    constexpr bool propagate_allocator = std::allocator_traits<SlotAllocator>::propagate_on_container_move_assignment::value;
    if constexpr (propagate_allocator) {
        allocator = std::move(other.allocator);
        buckets = std::move(other.buckets);
    } else {
        BucketVector moved_buckets(std::move(other.buckets), buckets.get_allocator());

        std::destroy_at(std::addressof(buckets));
        std::construct_at(std::addressof(buckets), std::move(moved_buckets));
    }

    first_element_index = other.first_element_index;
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
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::get_allocator() const noexcept -> allocator_type {
    return static_cast<allocator_type>(allocator);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::begin() noexcept -> iterator {
    return Iterator(&buckets, first_element_index);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::begin() const noexcept -> const_iterator {
    return ConstIterator(&buckets, first_element_index);
}


template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::cbegin() const noexcept -> const_iterator {
    return ConstIterator(&buckets, first_element_index);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::end() noexcept -> iterator {
    return Iterator(&buckets, buckets.size());
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::end() const noexcept -> const_iterator {
    return ConstIterator(&buckets, buckets.size());
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::cend() const noexcept -> const_iterator {
    return ConstIterator(&buckets, buckets.size());
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
void OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::clear() noexcept {
    for (auto& slot : buckets) {
        slot.entry.reset();
        slot.state = Empty;
    }

    first_element_index = buckets.size();
    this->elements_count = 0;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::Iterator::operator->() const -> pointer {
    return &(*(*data)[index].entry);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::Iterator::operator*() const -> reference {
    return *(*data)[index].entry;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::Iterator::operator++() -> iterator& {
    do {
        ++index;
    } while (index < data->size() && (*data)[index].state != Occupied);

    return *this;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::Iterator::operator++(int) -> iterator {
    iterator copy = *this;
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
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::ConstIterator::operator->() const -> pointer {
    return &(*(*data)[index].entry);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::ConstIterator::operator*() const -> reference {
    return *(*data)[index].entry;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::ConstIterator::operator++() -> const_iterator& {
    do {
        ++index;
    } while (index < data->size() && (*data)[index].state != Occupied);

    return *this;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::ConstIterator::operator++(int) -> const_iterator {
    const_iterator copy = *this;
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
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::at(const Key &key) -> Value& {
    return const_cast<Value&>(std::as_const(*this).at(key));
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::at(const Key &key) const -> const Value& {
    const size_t index = find_node(key);
    if (index < buckets.size()) {
        return buckets[index].entry->second;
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
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::find(const Key& key) -> iterator {
    const size_t index = find_node(key);
    if (index < buckets.size()) {
        return Iterator(&buckets, index);
    }

    return end();
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::find(const Key& key) const -> const_iterator {
    const size_t index = find_node(key);
    if (index < buckets.size()) {
        return ConstIterator(&buckets, index);
    }

    return cend();
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
bool OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::contains(const Key &key) const {
    const size_t index = find_node(key);
    if (index < buckets.size()) {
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
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::bucket_count() const -> size_type {
    return buckets.size();
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::bucket_size(size_type n) const -> size_type {
    return n < buckets.size() && buckets[n].state == State::Occupied;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::bucket(const Key& key) const -> size_type {
    return find_node(key);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
void OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>::rehash(size_type count) {
    const size_type minimum_buckets = std::max(static_cast<size_type>(
        std::ceil(this->elements_count / static_cast<double>(this->max_load_factor()))
    ), size_type{1});

    const size_type new_bucket_count = std::max(count, minimum_buckets);
    BucketVector new_buckets(new_bucket_count, buckets.get_allocator());

    std::optional<size_type> new_first_element_index;
    for (auto& item: buckets) {
        if (item.state != State::Occupied) {
            continue;
        }

        const size_type new_index = find_free_slot(item.entry->first, new_buckets);
        if (new_index >= new_buckets.size()) {
            throw std::runtime_error("rehash: no free slot in probe sequence");
        }

        Slot& destination = new_buckets[new_index];

        destination.entry.emplace(*item.entry);
        destination.state = State::Occupied;

        if (!new_first_element_index.has_value() || new_index < new_first_element_index.value()) {
            new_first_element_index = new_index;
        }
    }

    buckets.swap(new_buckets);
    first_element_index = new_first_element_index.value_or(buckets.size());
}
