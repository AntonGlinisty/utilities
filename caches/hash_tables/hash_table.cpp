#include "hash_table.hpp"

#include <cmath>

const size_t MAX_SIZE = 2 << 20;

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
HashTable<Key, Value, Hash, KeyEqual, Allocator>::HashTable() :
    hash(Hash()), key_equal_value(KeyEqual()), elements_count(0), max_load_factor_value(1) {}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto HashTable<Key, Value, Hash, KeyEqual, Allocator>::operator[](const Key &key) -> Value& {
    return find_and_insert(key);
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
auto HashTable<Key, Value, Hash, KeyEqual, Allocator>::operator[](Key&& key) -> Value& {
    return find_and_insert(std::move(key));
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
HashTable<Key, Value, Hash, KeyEqual, Allocator>::size_type
    HashTable<Key, Value, Hash, KeyEqual, Allocator>::count(const Key& key) const {
    return contains(key) ? 1 : 0;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
bool HashTable<Key, Value, Hash, KeyEqual, Allocator>::empty() {
    return elements_count == 0;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
size_t HashTable<Key, Value, Hash, KeyEqual, Allocator>::size() {
    return elements_count;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
size_t HashTable<Key, Value, Hash, KeyEqual, Allocator>::max_size() {
    return MAX_SIZE;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
float HashTable<Key, Value, Hash, KeyEqual, Allocator>::load_factor() const {
    const auto count = bucket_count();
    return count == 0 ? 0.0f : static_cast<float>(elements_count) / count;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
float HashTable<Key, Value, Hash, KeyEqual, Allocator>::max_load_factor() const {
    return max_load_factor_value;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
void HashTable<Key, Value, Hash, KeyEqual, Allocator>::max_load_factor(float ml) {
    if (!std::isfinite(ml) || ml <= 0.0f) {
        throw std::invalid_argument("max_load_factor must be finite and positive");
    }

    max_load_factor_value = ml;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator    
>
void HashTable<Key, Value, Hash, KeyEqual, Allocator>::reserve(
    HashTable<Key, Value, Hash, KeyEqual, Allocator>::size_type count
) {
    rehash(std::ceil(count / static_cast<double>(this->max_load_factor())));
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
HashTable<Key, Value, Hash, KeyEqual, Allocator>::hasher
    HashTable<Key, Value, Hash, KeyEqual, Allocator>::hash_function() const {
    return hash;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
HashTable<Key, Value, Hash, KeyEqual, Allocator>::key_equal
    HashTable<Key, Value, Hash, KeyEqual, Allocator>::key_eq() const {
    return key_equal_value;
}

template <
    typename Key,
    typename Value,
    typename Hash,
    typename KeyEqual,
    typename Allocator
>
HashTable<Key, Value, Hash, KeyEqual, Allocator>::size_type
    HashTable<Key, Value, Hash, KeyEqual, Allocator>::max_bucket_count() const {
    return MAX_SIZE;
}
