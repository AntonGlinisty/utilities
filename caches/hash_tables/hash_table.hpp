#include <cstddef>
#include <memory>

template <
    typename Key,
    typename Value,
    typename Hash = std::hash<Key>,
    typename KeyEqual = std::equal_to<Key>,
    typename Allocator = std::allocator<std::pair<const Key, Value>>
>
class HashTable {
  public:
    using key_type = Key;
    using mapped_type = Value;
    using value_type = std::pair<const Key, Value>;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;
    using hasher = Hash;
    using key_equal = KeyEqual;
    using allocator_type = Allocator;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = std::allocator_traits<Allocator>::pointer;
    using const_pointer = std::allocator_traits<Allocator>::const_pointer;

    // --------Member functions--------

    HashTable();
    HashTable(const HashTable& other) = default;

    virtual ~HashTable() = default;

    HashTable& operator=(const HashTable& other) = default;

    virtual allocator_type get_allocator() const noexcept = 0;

    // --------Capacity--------

    bool empty();
    size_type size();
    size_type max_size();

    // --------Modifiers--------

    virtual void clear() noexcept = 0;
    virtual size_type erase(const Key& key) = 0;

    // --------Lookup--------

    virtual Value& at(const Key& key) = 0;
    virtual const Value& at(const Key& key) const = 0;

    virtual Value& operator[](const Key& key) = 0;
    virtual Value& operator[](Key&& key) = 0;

    size_type count(const Key& key) const;
    virtual bool contains(const Key& key) const = 0;

    // --------Bucket interface--------

    virtual size_type bucket_count() const = 0;
    size_type max_bucket_count() const;

    virtual size_type bucket_size(size_type n) const = 0;
    virtual size_type bucket(const Key& key) const = 0;

    // --------Hash policy--------

    virtual float load_factor() const = 0;

    float max_load_factor() const;
    void max_load_factor(float ml);

    virtual void rehash(size_type count) = 0;
    virtual void reserve(size_type count) = 0;

    // --------Observers--------

    hasher hash_function() const;
    key_equal key_eq() const;

  protected:
    Hash hash;
    KeyEqual key_equal_value;
    size_type elements_count;
    float max_load_factor_value;
};
