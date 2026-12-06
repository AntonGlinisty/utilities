#include "ring_buffer.hpp"
#include "sequence.hpp"
#include <cstddef>

namespace consumer {

using ring_buffer::RingBuffer;
using sequence::AtomicSequence;

template <typename T, size_t Capacity, typename Barrier, typename Handler>
class Consumer {
  public:
    Consumer(
        const ring_buffer::RingBuffer<T, Capacity>& data_provider,
        Barrier barrier,
        Handler handler
    ) : data_provider(data_provider), barrier(std::move(barrier)), 
        progress(-1),
        handler(std::move(handler)) {}

    void read() {
        const Sequence requested = progress.get() + 1;
        const Sequence avaliable = barrier.wait_for(requested);

        for (Sequence index = requested; index <= avaliable; ++index) {
            handler(data_provider.get(index));
        }

        progress.set(avaliable);
    }

  private:
    const RingBuffer<T, Capacity>& data_provider;
    Barrier barrier;
    AtomicSequence progress;
    Handler handler;
};
}
