#include <cstddef>
#include <memory>
#include <stdexcept>
#include <vector>

const size_t MAX_SIZE = 2 << 20;

template <
    typename Key,
    typename Value,
    typename Hash = std::hash<Key>,
    typename KeyEqual = std::equal_to<Key>,
    typename Allocator = std::allocator<std::pair<const Key, Value>>
>
class HashTable {
  public:
    Value& operator[](const Key& key);
    Value& operator[](Key&& key);

    Value& at(const Key& key);
    const Value& at(const Key& key) const;

    size_t count(const Key& key) const;

    bool contains(const Key& key) const;

    bool empty() {
        return elements_count == 0;
    }

    size_t size() {
        return elements_count;
    }

    size_t max_size() {
        return MAX_SIZE;
    }

  private:
    size_t elements_count;
};

template <
    typename Key,
    typename Value,
    typename Hash = std::hash<Key>,
    typename KeyEqual = std::equal_to<Key>,
    typename Allocator = std::allocator<std::pair<const Key, Value>>
>
class SeparateChainingHash: public HashTable<Key, Value> {
  public:
    Value& operator[](const Key& key) {
        size_t hash = Hash(key);
        size_t index = hash % storage.size();

        Node* curr_node = storage[index];        
        while (curr_node != nullptr) {
            if (KeyEqual(curr_node->key, key)) {
                return curr_node->value;
            }

            if (curr_node->next == nullptr) {
                Node* node = allocator.allocate(1);
                std::construct_at(node);
                curr_node->next = node;
                return node->value;
            }
        }

        Node* node = allocator.allocate(1);
        std::construct_at(node);
        storage[index] = node;
        return node->value;
    }

    Value& at(const Key& key) {
        size_t hash = Hash(key);
        size_t index = hash % storage.size();

        Node* curr_node = storage[index];        
        while (curr_node != nullptr) {
            if (KeyEqual(curr_node->key, key)) {
                return curr_node->value;
            }

            if (curr_node->next == nullptr) {
                throw std::out_of_range("");
            }
        }

        throw std::out_of_range("");
    }

  private:
    class Node {
        Key key;
        Value value;
        Node* next;
    };

    std::allocator<Node> allocator;
    std::vector<Node*> storage;
};

template <typename Key, typename Value, typename Hash, typename KeyEqual>
class OpenAddressingHash: public HashTable<Key, Value, Hash, KeyEqual> {
  private:
    class Node {
        Value value;
        Node* next;
    };

    std::vector<Value> storage;
};
