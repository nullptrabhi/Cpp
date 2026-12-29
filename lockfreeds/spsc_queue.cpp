#include <array>
#include <atomic>
#include <cstddef>
#include <iostream>
#include <thread>

class SpscIntQueue {
public:
    // Exactly one thread may call try_push, and exactly one thread may call
    // try_pop. This simple design is not safe for multiple producers or consumers.
    // It is lock-free only on platforms where atomic<size_t> is lock-free.
    bool try_push(int value) {
        // Only the producer changes head_, so it needs no synchronization here.
        const std::size_t head = head_.load(std::memory_order_relaxed);

        // Pair with the consumer's release store: don't reuse a slot until the
        // consumer has finished reading it.
        const std::size_t tail = tail_.load(std::memory_order_acquire);

        // The queue is full when the producer is one full buffer ahead.
        if (head - tail == capacity) {
            return false;
        }

        // The counters keep increasing; modulo maps them onto the fixed-size ring.
        slots_[head % capacity] = value;

        // Publish the item; the consumer's acquire load makes this write visible.
        head_.store(head + 1, std::memory_order_release);
        return true;
    }

    bool try_pop(int& value) {
        // Only the consumer changes tail_, so it needs no synchronization here.
        const std::size_t tail = tail_.load(std::memory_order_relaxed);

        // Pair with the producer's release store so the item is visible before
        // the consumer reads its slot.
        const std::size_t head = head_.load(std::memory_order_acquire);

        // No item is available when the consumer has caught up with the producer.
        if (tail == head) {
            return false;
        }

        value = slots_[tail % capacity];

        // Tell the producer it may reuse this slot.
        tail_.store(tail + 1, std::memory_order_release);
        return true;
    }

private:
    static constexpr std::size_t capacity = 64;

    std::array<int, capacity> slots_{};

    // Only the producer changes head_; only the consumer changes tail_.
    std::atomic<std::size_t> head_{0};
    std::atomic<std::size_t> tail_{0};
};

int main() {
    constexpr int item_count = 100000;
    SpscIntQueue queue;
    bool values_are_in_order = true;

    std::thread producer([&queue, item_count] {
        for (int value = 0; value < item_count; ++value) {
            // A full queue makes try_push return immediately; retry until there
            // is room. yield() is only for this demo, not part of the queue.
            while (!queue.try_push(value)) {
                std::this_thread::yield();
            }
        }
    });

    std::thread consumer([&queue, &values_are_in_order, item_count] {
        for (int expected = 0; expected < item_count; ++expected) {
            int value = 0;

            // An empty queue makes try_pop return immediately; retry until an
            // item arrives. yield() is only for this demo, not part of the queue.
            while (!queue.try_pop(value)) {
                std::this_thread::yield();
            }

            if (value != expected) {
                values_are_in_order = false;
            }
        }
    });

    producer.join();
    consumer.join();

    std::cout << (values_are_in_order
                      ? "All values arrived in order.\n"
                      : "The values did not arrive in order.\n");
}
