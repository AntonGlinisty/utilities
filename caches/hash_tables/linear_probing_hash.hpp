#pragma once

#include "open_addressing_hash.hpp"

#include <functional>
#include <memory>
#include <utility>

template <
    typename Key,
    typename Value,
    typename Hash = std::hash<Key>,
    typename KeyEqual = std::equal_to<Key>,
    typename Allocator = std::allocator<std::pair<const Key, Value>>
>
class LinearProbingHash : public OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator> {
  private:
    using Base = OpenAddressingHash<Key, Value, Hash, KeyEqual, Allocator>;
    using State = Base::State;
    using Slot = Base::Slot;
    using BucketVector = Base::BucketVector;
  public:
    using size_type = Base::size_type;

    // --------Modifiers--------

    size_type erase(const Key& key);

  protected:
    size_type find_node(const Key& key) const override;

    template <typename K>
    Value& find_and_insert_impl(K&& key);

    Value& find_and_insert(const Key& key) override;
    Value& find_and_insert(Key&& key) override;

    size_type find_free_slot(const Key& key, const BucketVector& target) const override;
};
