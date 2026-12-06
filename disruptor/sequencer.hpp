#pragma once

#include "barrier.hpp"
#include "sequence.hpp"

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace sequencer {

using barrier::ProcessingBarrier;
using sequence::AtomicSequence;

template <size_t Capacity, typename WaitingStrategy>
class Sequencer {
    static_assert(std::in_range<Sequence>(Capacity));
  public:
    Sequencer(size_t max_consumers_count) :
        cursor(-1), next_value(0), cached_value(-1) {
        gating_sequences.reserve(max_consumers_count);
    };

    void add_gating_sequence(const AtomicSequence& gating_sequence) {
        gating_sequences.push_back(&gating_sequence);
    }

    bool remove_gating_sequence(const AtomicSequence& gating_sequence) {
        return std::erase(gating_sequences, &gating_sequence) != 0;
    }

    AtomicSequence& get_cursor() {
        return cursor;
    }

    virtual std::pair<Sequence, Sequence> next(size_t value) = 0;
    virtual void publish(Sequence value) = 0;
    virtual void drain() = 0;

  protected:
    AtomicSequence cursor;
    AtomicSequence next_value;
    AtomicSequence cached_value;
    std::vector<const AtomicSequence*> gating_sequences;
    WaitingStrategy waiting_strategy;
};

template <size_t Capacity, typename WaitingStrategy>
class SingleProducerSequencer : public Sequencer<Capacity, WaitingStrategy> {
  public:
    SingleProducerSequencer(size_t max_consumers_count) :
        Sequencer<Capacity, WaitingStrategy>(max_consumers_count) {};

    ProcessingBarrier<WaitingStrategy> create_sequence_barrier() {
        return ProcessingBarrier<WaitingStrategy>(this->gating_sequences, this->waiting_strategy);
    }

    std::pair<Sequence, Sequence> next(size_t n) override {
        if (n == 0 || n > Capacity) {
            throw std::length_error("batch size must be between 1 and capacity");
        }

        const Sequence start = this->next_value.get();
        const auto count = static_cast<Sequence>(n);
        if (start > std::numeric_limits<Sequence>::max() - count) {
            throw std::overflow_error("sequence exhausted");
        }

        const Sequence end = start + count - 1;
        const Sequence wrap_point = end - static_cast<Sequence>(Capacity);
        if (!this->gating_sequences.empty() && wrap_point > this->cached_value.get()) {
            this->cached_value.set(
                this->waiting_strategy.wait_for(wrap_point, this->gating_sequences)
            );
        }

        this->next_value.set(end + 1);

        return std::make_pair(start, end);
    }

    void publish(Sequence new_cursor) override {
        this->cursor.set(new_cursor);
    }

    void drain() override {
        Sequence current = this->next_value.get() - 1;
        this->waiting_strategy.wait_for(current, this->gating_sequences);
    }
};

template <size_t Capacity, typename WaitingStrategy>
class MultiProducerSequencer : public Sequencer<Capacity, WaitingStrategy> {
  public:
    MultiProducerSequencer(size_t max_consumers_count) :
        Sequencer<Capacity, WaitingStrategy>(max_consumers_count) {};

    ProcessingBarrier<WaitingStrategy> create_sequence_barrier();

    std::pair<Sequence, Sequence> next(size_t value) override;
    void publish(Sequence value) override;
    void drain() override;
};
}
