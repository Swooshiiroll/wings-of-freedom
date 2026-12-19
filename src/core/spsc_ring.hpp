#pragma once

#include <array>
#include <atomic>
#include <cstddef>

namespace wof {

// A fixed-size queue between exactly two threads, one that only pushes and one that only pops
// (single producer, single consumer), with no lock and no allocation: how the game hands work to
// SDL's audio thread and takes it back (game/audio, design/sound.md). Each side owns its own index
// and only reads the other's, so neither ever waits.
//
// `N` items, a power of two (one more push than N fails until something is popped). The items are
// copied in and out, so keep them small and plain.
template <typename T, std::size_t N> class SpscRing {
    static_assert(N >= 2 && (N & (N - 1)) == 0, "SpscRing's size is a power of two");

  public:
    // The producer's side: false (and nothing changes) if it's full.
    bool push(const T& item) noexcept {
        const std::size_t tail = tail_.load(std::memory_order_relaxed);
        if (tail - head_.load(std::memory_order_acquire) == N) {
            return false;
        }
        items_[tail & (N - 1)] = item;
        tail_.store(tail + 1, std::memory_order_release);
        return true;
    }

    // The consumer's side: false if it's empty.
    bool pop(T& out) noexcept {
        const std::size_t head = head_.load(std::memory_order_relaxed);
        if (head == tail_.load(std::memory_order_acquire)) {
            return false;
        }
        out = items_[head & (N - 1)];
        head_.store(head + 1, std::memory_order_release);
        return true;
    }

    // How many are waiting: exact on either side when the other is still, otherwise a moment old.
    [[nodiscard]] std::size_t size() const noexcept {
        return tail_.load(std::memory_order_acquire) - head_.load(std::memory_order_acquire);
    }
    [[nodiscard]] bool empty() const noexcept { return size() == 0; }
    [[nodiscard]] static constexpr std::size_t capacity() noexcept { return N; }

  private:
    std::array<T, N> items_{};
    std::atomic<std::size_t> head_{0}; // the next to pop (the consumer moves it)
    std::atomic<std::size_t> tail_{0}; // the next to push (the producer moves it)
};

} // namespace wof
