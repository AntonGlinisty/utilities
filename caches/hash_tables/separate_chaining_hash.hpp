#include "hash_table.hpp"

#include <sys/types.h>
#include <vector>

template <
    typename Key,
    typename Value,
    typename Hash = std::hash<Key>,
    typename KeyEqual = std::equal_to<Key>,
    typename Allocator = std::allocator<std::pair<const Key, Value>>
>
class SeparateChainingHash: public HashTable<Key, Value, Hash, KeyEqual, Allocator> {
  private:
    struct Node {
        std::pair<const Key, Value> entry;
        Node* next;
    };

    using NodeAllocator =
        typename std::allocator_traits<Allocator>::template rebind_alloc<Node>;

    using Base = HashTable<Key, Value, Hash, KeyEqual, Allocator>;

    class Iterator;
    class ConstIterator;
    class LocalIterator;
    class ConstLocalIterator;

  public:
    using value_type = Base::value_type;
    using size_type = Base::size_type;
    using allocator_type = Base::allocator_type;
    using reference = Base::reference;
    using pointer = Base::pointer;
    using node_type = Node;
    using iterator = Iterator;
    using const_iterator = ConstIterator;
    using local_iterator = LocalIterator;
    using const_local_iterator = ConstLocalIterator;

  private:
    void copy_nodes(const SeparateChainingHash& other);

    std::pair<size_type, node_type*> find_node(const Key& key);
    std::pair<size_type, const node_type*> find_node(const Key& key) const;

    template <typename K>
    Value& find_and_insert(K&& key);

    size_type first_nonempty_bucket() const;

    class Iterator {
      public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = SeparateChainingHash::value_type;
        using difference_type = std::ptrdiff_t;
        using pointer = value_type*;
        using reference = SeparateChainingHash::reference;

        Iterator() : buffer(nullptr), bucket_count(0), index(0), node(nullptr) {};
        Iterator(Node* const* buffer_, size_type bucket_count_, size_type index_, Node* node_) :
            buffer(buffer_), bucket_count(bucket_count_), index(index_), node(node_) {};

        pointer operator->() const;
        reference operator*() const;

        Iterator& operator++();
        Iterator operator++(int);

        bool operator==(const Iterator& other) const = default;

      private:
        Node* const* buffer;
        size_type bucket_count;
        size_type index;
        Node* node;
    };

    class ConstIterator {
      public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = SeparateChainingHash::value_type;
        using difference_type = std::ptrdiff_t;
        using pointer = const value_type*;
        using reference = const value_type&;

        ConstIterator() : buffer(nullptr), bucket_count(0), index(0), node(nullptr) {};
        ConstIterator(const Node* const* buffer_, size_type bucket_count_, size_type index_, const Node* node_) :
            buffer(buffer_), bucket_count(bucket_count_), index(index_), node(node_) {};

        pointer operator->() const;
        reference operator*() const;

        ConstIterator& operator++();
        ConstIterator operator++(int);

        bool operator==(const ConstIterator& other) const = default;

      private:
        const Node* const* buffer;
        size_type bucket_count;
        size_type index;
        const Node* node;
    };

    class LocalIterator {

    };

    class ConstLocalIterator {

    };

  public:
    // --------Member functions--------

    SeparateChainingHash();
    ~SeparateChainingHash() override;

    SeparateChainingHash(const SeparateChainingHash& other);
    SeparateChainingHash(SeparateChainingHash&& other);

    SeparateChainingHash& operator=(const SeparateChainingHash& other);
    SeparateChainingHash& operator=(SeparateChainingHash&& other);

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
    size_type erase(const Key& key) override;

    // --------Lookup--------

    Value& at(const Key& key) override;
    const Value& at(const Key& key) const override;

    Value& operator[](const Key& key) override;
    Value& operator[](Key&& key) override;

    iterator find(const Key& key);
    const_iterator find(const Key& key) const;

    bool contains(const Key& key) const;

    // --------Bucket interface--------

    size_type bucket_count() const override;
    size_type bucket_size(size_type n) const override;
    size_type bucket(const Key& key) const override;

    // --------Hash policy--------

    float load_factor() const;

    void rehash(size_type count) override;
    void reserve(size_type count) override;

  private:
    NodeAllocator allocator;
    std::vector<node_type*> storage;
};
