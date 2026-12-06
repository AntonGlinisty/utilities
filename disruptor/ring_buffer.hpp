#pragma once

#include "sequence.hpp"

#include <array>
#include <bit>
#include <cstddef>

namespace ring_buffer {
template <typename T, size_t Capacity>
    requires (std::has_single_bit(Capacity))
class RingBuffer {
  public:
    RingBuffer() : mask(Capacity - 1) {};
    
    size_t get_capacity() const {
        return Capacity;
    }

    T get(Sequence sequence) const {
        size_t arr_index = static_cast<std::size_t>(sequence) & mask;
        return data[arr_index];
    }

    T& get(Sequence sequence) {
        size_t arr_index = static_cast<std::size_t>(sequence) & mask;
        return data[arr_index];
    }

  private:
    std::array<T, Capacity> data;
    size_t mask;
};
}
