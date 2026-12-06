#pragma once

#include "sequence.hpp"

#include <vector>

namespace barrier {

using sequence::AtomicSequence;

template <typename WaitingStrategy>
class Barrier {
  public:
    Barrier(
        const std::vector<const AtomicSequence*>& gating_sequences,
        const WaitingStrategy& waiting_strategy
    ) : gating_sequences(gating_sequences), waiting_strategy(waiting_strategy) {};

    virtual Sequence wait_for(Sequence value) = 0;

  protected:
    std::vector<const AtomicSequence*> gating_sequences;
    WaitingStrategy waiting_strategy;
};

template <typename WaitingStrategy>
class ProcessingBarrier : public Barrier<WaitingStrategy> {
  public:
    ProcessingBarrier(
        const std::vector<const AtomicSequence*>& gating_sequences,
        const WaitingStrategy& waiting_strategy
    ) : Barrier<WaitingStrategy>(gating_sequences, waiting_strategy) {};

    Sequence wait_for(Sequence value) override {
        return this->waiting_strategy.wait_for(value, this->gating_sequences);
    }
};
}
