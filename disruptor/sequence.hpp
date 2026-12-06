#pragma once

#include <atomic>
#include <cstdint>
#include <stdint.h>

const int8_t CACHE_LINE_SIZE = 64;
const int8_t CACHE_LINE_PADDING = CACHE_LINE_SIZE - sizeof(std::atomic<std::int64_t>);

using Sequence = std::int64_t;

namespace sequence {
class AtomicSequence {
  public:
  	AtomicSequence() = default;
    AtomicSequence(Sequence initial_value) : value(initial_value) {};
    AtomicSequence(const AtomicSequence& other) : AtomicSequence(other.value) {};

    bool operator==(const AtomicSequence& other) const {
        return value == other.value;
    }

    Sequence get() const {
        return value.load(std::memory_order_acquire);
    }

    void set(Sequence new_value) {
        value.store(new_value, std::memory_order_release);
    }

    bool compare_and_set(Sequence expected, Sequence new_value) {
        return value.compare_exchange_strong(
            expected,
            new_value,
            std::memory_order_acq_rel,
            std::memory_order_relaxed
        );
    }

  private:
    std::atomic<Sequence> value;
    char padding[CACHE_LINE_PADDING];
};
}
