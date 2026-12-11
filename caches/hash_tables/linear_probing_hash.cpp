#include "linear_probing_hash.hpp"
#include <optional>

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto LinearProbingHash<Key, Value, Hash, KeyEqual, Allocator>::erase(const Key &key) -> size_type {
    size_type buckets_size = this->buckets.size();
    if (buckets_size == 0) {
        return 0;
    }

    size_type start_index = this->hash(key) % buckets_size;
    
    size_type delta = 0;
    while (delta < buckets_size) {
        size_type index = (start_index + delta++) % buckets_size;
        Slot& slot = this->buckets[index];
        if (slot.state == State::Empty) {
            break;
        } else if (slot.state == State::Deleted) {
            continue;
        }

        if (this->key_equal_value(key, slot.entry->first)) {
            slot.entry = std::nullopt;
            slot.state = State::Deleted;

            --this->elements_count;

            if (index == this->first_element_index) {
                size_type next = index + 1;
                while (next < buckets_size && this->buckets[next].state != State::Occupied) {
                    ++next;
                }
                this->first_element_index = next;
            }

            return 1;
        }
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
auto LinearProbingHash<Key, Value, Hash, KeyEqual, Allocator>::find_node(const Key &key) const -> size_type {
    size_type buckets_size = this->buckets.size();
    if (buckets_size == 0) {
        return buckets_size;
    }

    size_type start_index = this->hash(key) % buckets_size;
    
    size_type delta = 0;
    while (delta < buckets_size) {
        size_type index = (start_index + delta++) % buckets_size;
        const Slot& slot = this->buckets[index];
        if (slot.state == State::Empty) {
            break;
        } else if (slot.state == State::Deleted) {
            continue;
        }

        if (this->key_equal_value(key, slot.entry->first)) {
            return index;
        }
    }

    return buckets_size;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
template <typename K>
Value& LinearProbingHash<Key, Value, Hash, KeyEqual, Allocator>::find_and_insert_impl(K&& key) {
    if (this->buckets.size() == 0) {
        this->rehash(1);
    }

    size_type buckets_size = this->buckets.size();
    size_type start_index = this->hash(key) % buckets_size;
    size_type delta = 0;

    std::optional<size_type> first_deleted_index;
    std::optional<size_type> first_empty_index;

    while (delta < buckets_size) {
        size_type index = (start_index + delta++) % buckets_size;
        Slot& slot = this->buckets[index];
        if (slot.state == State::Empty) {
            if (!first_empty_index.has_value()) {
                first_empty_index = index;
            }
            break;
        } else if (slot.state == State::Deleted) {
            if (!first_deleted_index.has_value()) {
                first_deleted_index = index;
            }
            continue;
        }

        if (this->key_equal_value(key, slot.entry->first)) {
            return slot.entry->second;
        }
    }

    if (!first_deleted_index.has_value() && !first_empty_index.has_value()) {
        this->rehash(2 * buckets_size);
        return find_and_insert_impl(std::forward<K>(key));
    }
    
    size_type index_to_insert = first_deleted_index.has_value() ? first_deleted_index.value() : first_empty_index.value();
    Slot& slot_to_insert = this->buckets[index_to_insert];

    slot_to_insert.entry.emplace(std::forward<K>(key), Value());
    slot_to_insert.state = State::Occupied;

    ++this->elements_count;
    if (index_to_insert < this->first_element_index) {
        this->first_element_index = index_to_insert;
    }

    return slot_to_insert.entry->second;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
Value& LinearProbingHash<Key, Value, Hash, KeyEqual, Allocator>::find_and_insert(const Key& key) {
    return find_and_insert_impl(key);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
Value& LinearProbingHash<Key, Value, Hash, KeyEqual, Allocator>::find_and_insert(Key&& key) {
    return find_and_insert_impl(std::move(key));
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto LinearProbingHash<Key, Value, Hash, KeyEqual, Allocator>::find_free_slot(const Key &key, const BucketVector& target) const -> size_type {
    size_type buckets_size = target.size();
    if (buckets_size == 0) {
        return buckets_size;
    }

    size_type start_index = this->hash(key) % buckets_size;
    
    size_type delta = 0;
    while (delta < buckets_size) {
        size_type index = (start_index + delta++) % buckets_size;
        const Slot& slot = target[index];
        if (slot.state == State::Empty) {
            return index;
        }
    }

    return buckets_size;
}
