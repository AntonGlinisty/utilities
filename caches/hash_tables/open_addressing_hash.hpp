#include "hash_table.hpp"

#include <vector>

template <typename Key, typename Value, typename Hash, typename KeyEqual>
class OpenAddressingHash: public HashTable<Key, Value, Hash, KeyEqual> {
  private:
    class Node {
        Value value;
        Node* next;
    };

    std::vector<Value> storage;
};
