#pragma once

#include "hash_table.hpp"

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

template <
	typename Key,
	typename Value,
	typename Hash = std::hash<Key>,
	typename KeyEqual = std::equal_to<Key>,
	typename Allocator = std::allocator<std::pair<const Key, Value>>
>
class OpenAddressingHash: public HashTable<Key, Value, Hash, KeyEqual, Allocator> {
  protected:
    struct Slot;

	using SlotAllocator = 
		typename std::allocator_traits<Allocator>::template rebind_alloc<Slot>;
	using BucketVector = std::vector<Slot, SlotAllocator>;

	class Iterator;
    class ConstIterator;
    class LocalIterator;
    class ConstLocalIterator;

  private:
	using Base = HashTable<Key, Value, Hash, KeyEqual, Allocator>;

  public:
  	using value_type = Base::value_type;
    using size_type = Base::size_type;
    using allocator_type = Base::allocator_type;
    using reference = Base::reference;
    using pointer = Base::pointer;
	using node_type = Slot;
	using iterator = Iterator;
    using const_iterator = ConstIterator;
    using local_iterator = LocalIterator;
    using const_local_iterator = ConstLocalIterator;

	// --------Member functions--------

	OpenAddressingHash();
	explicit OpenAddressingHash(const allocator_type& alloc);
    ~OpenAddressingHash() override;

	OpenAddressingHash(const OpenAddressingHash& other);
    OpenAddressingHash(OpenAddressingHash&& other);

    OpenAddressingHash& operator=(const OpenAddressingHash& other);
    OpenAddressingHash& operator=(OpenAddressingHash&& other);

	allocator_type get_allocator() const noexcept override;

	// --------Iterators--------

    iterator begin() noexcept;
    const_iterator begin() const noexcept;
    const_iterator cbegin() const noexcept;

    iterator end() noexcept;
    const_iterator end() const noexcept;
    const_iterator cend() const noexcept;

	// --------Modifiers--------

    void clear() noexcept override;
    virtual size_type erase(const Key& key) override = 0;

	// --------Lookup--------

    Value& at(const Key& key);
    const Value& at(const Key& key) const;

    iterator find(const Key& key);
    const_iterator find(const Key& key) const;

    bool contains(const Key& key) const;

    // --------Bucket interface--------

    size_type bucket_count() const override;
	size_type bucket_size(size_type n) const override;
	size_type bucket(const Key& key) const override;

    // --------Hash policy--------

    void rehash(size_type count);

  protected:
    virtual size_type find_node(const Key& key) const = 0;

	virtual Value& find_and_insert(const Key& key) = 0;
    virtual Value& find_and_insert(Key&& key) = 0;

	virtual size_type find_free_slot(const Key& key, const BucketVector& target) const = 0;

  	enum State {
		Empty,
		Occupied,
		Deleted,
	};

	struct Slot {
        std::optional<std::pair<const Key, Value>> entry;
        State state;
    };

	class Iterator {
	  public:
	  	using iterator_category = std::forward_iterator_tag;
        using value_type = OpenAddressingHash::value_type;
        using difference_type = std::ptrdiff_t;
        using pointer = value_type*;
        using reference = OpenAddressingHash::reference;
	
		Iterator() : data(nullptr), index(0) {}
		Iterator(BucketVector* data, size_type index) : data(data), index(index) {}

		pointer operator->() const;
		reference operator*() const;

		Iterator& operator++();
        Iterator operator++(int);

		bool operator==(const Iterator& other) const = default;
	
	  private:
		BucketVector* data;
		size_type index;
	};

	class ConstIterator {
	  public:
	  	using iterator_category = std::forward_iterator_tag;
        using value_type = OpenAddressingHash::value_type;
        using difference_type = std::ptrdiff_t;
        using pointer = const value_type*;
        using reference = const value_type&;
	
		ConstIterator() : data(nullptr), index(0) {}
		ConstIterator(const BucketVector* data, size_type index) : data(data), index(index) {}

		pointer operator->() const;
		reference operator*() const;

		ConstIterator& operator++();
        ConstIterator operator++(int);

		bool operator==(const ConstIterator& other) const = default;
	
	  private:
		const BucketVector* data;
		size_type index;
	};

	SlotAllocator allocator;
    BucketVector buckets;
	size_type first_element_index;
};
