#pragma once

#include "ring_buffer.hpp"
#include "sequencer.hpp"

#include <ranges>
#include <stdexcept>

namespace producer {

using ring_buffer::RingBuffer;
using sequencer::Sequencer;

template <typename T, size_t Capacity, typename WaitingStrategy>
class Producer {
  public:
    Producer(
        RingBuffer<T, Capacity>& data_provider,
        Sequencer<Capacity, WaitingStrategy>& sequencer
    ) : data_provider(data_provider), sequencer(sequencer) {}

    template <std::ranges::input_range R, typename F>
        requires std::ranges::sized_range<R>
    void write(R&& items, F&& f) {
        const auto count = std::ranges::size(items);
        if (count == 0) {
            return;
        }
        if (count > data_provider.get_capacity()) {
            throw std::length_error("batch exceeds ring buffer capacity");
        }

        const auto [start, end] = sequencer.next(count);

        auto sequence = start;
        for (const auto& item: items) {
            f(data_provider.get(sequence), sequence, item);
            ++sequence;
        }
        
        sequencer.publish(end);
    }

  private:
    RingBuffer<T, Capacity>& data_provider;
    Sequencer<Capacity, WaitingStrategy>& sequencer;
};
}