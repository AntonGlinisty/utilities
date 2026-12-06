#pragma once

#include "sequence.hpp"

#include <chrono>
#include <cstddef>
#include <limits>
#include <thread>
#include <vector>

namespace {

using sequence::AtomicSequence;

Sequence get_minimum_sequence(const std::vector<const AtomicSequence*>& dependencies) {
    if (dependencies.empty()) {
        return std::numeric_limits<Sequence>::max();
    }

    Sequence minimum_sequence = std::numeric_limits<Sequence>::max();
    for (const auto& item: dependencies) {
        Sequence value = item->get();
        if (value < minimum_sequence) {
            minimum_sequence = value;
        }
    }

    return minimum_sequence;
}
}

namespace waiting_strategy {
class WaitingStrategy {
    virtual Sequence wait_for(Sequence value, const std::vector<const AtomicSequence*>& dependencies) = 0;
};

class BusySpinWaitingStrategy: public WaitingStrategy {
  public:
    BusySpinWaitingStrategy() = default;

    Sequence wait_for(Sequence value, const std::vector<const AtomicSequence*>& dependencies) override {
        Sequence minimum_sequence;
        while ((minimum_sequence = get_minimum_sequence(dependencies)) < value) {};

        return minimum_sequence;
    }
};

class YieldingWaitingStrategy: public WaitingStrategy {
  public:
    YieldingWaitingStrategy() = default;

    Sequence wait_for(Sequence value, const std::vector<const AtomicSequence*>& dependencies) override {
        size_t counter = 100;

        Sequence minimum_sequence;
        while ((minimum_sequence = get_minimum_sequence(dependencies)) < value) {
            counter -= 1;

            if (counter == 0) {
                std::this_thread::yield();
                counter = 100;
            }
        };

        return minimum_sequence;
    }
};

class SleepingWaitingStrategy: public WaitingStrategy {
  public:
    SleepingWaitingStrategy() = default;

    Sequence wait_for(Sequence value, const std::vector<const AtomicSequence*>& dependencies) override {
        size_t counter = 100;

        Sequence minimum_sequence;
        while ((minimum_sequence = get_minimum_sequence(dependencies)) < value) {
            counter -= 1;

            if (counter == 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                counter = 100;
            }
        };

        return minimum_sequence;
    }
};
}
