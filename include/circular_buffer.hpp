#pragma once

#include <array>
#include <cstddef>
#include <stdexcept>

namespace layoutfix {

// Fixed-size ring buffer. Index updates take O(1) time.
template <typename T, std::size_t Capacity>
class CircularBuffer {
    static_assert(Capacity > 0, "CircularBuffer capacity must be greater than 0");

public:
    CircularBuffer() : head_(0), tail_(0), size_(0) {}

    void push_back(const T& item) {
        buffer_[tail_] = item;
        tail_ = (tail_ + 1) % Capacity;
        if (size_ == Capacity) {
            head_ = (head_ + 1) % Capacity;
        } else {
            ++size_;
        }
    }

    void push_back(T&& item) {
        buffer_[tail_] = std::move(item);
        tail_ = (tail_ + 1) % Capacity;
        if (size_ == Capacity) {
            head_ = (head_ + 1) % Capacity;
        } else {
            ++size_;
        }
    }

    bool pop_back(T& out) {
        if (empty()) return false;
        tail_ = (tail_ + Capacity - 1) % Capacity;
        out = std::move(buffer_[tail_]);
        --size_;
        return true;
    }

    bool pop_front(T& out) {
        if (empty()) return false;
        out = std::move(buffer_[head_]);
        head_ = (head_ + 1) % Capacity;
        --size_;
        return true;
    }

    const T& at(std::size_t logical_index) const {
        if (logical_index >= size_) {
            throw std::out_of_range("CircularBuffer index out of range");
        }
        return buffer_[(head_ + logical_index) % Capacity];
    }

    const T& back() const {
        if (empty()) {
            throw std::out_of_range("CircularBuffer is empty");
        }
        return buffer_[(tail_ + Capacity - 1) % Capacity];
    }

    void clear() noexcept {
        head_ = 0;
        tail_ = 0;
        size_ = 0;
    }

    std::size_t size() const noexcept { return size_; }
    constexpr std::size_t capacity() const noexcept { return Capacity; }
    bool empty() const noexcept { return size_ == 0; }
    bool full() const noexcept { return size_ == Capacity; }

private:
    std::array<T, Capacity> buffer_{};
    std::size_t head_;
    std::size_t tail_;
    std::size_t size_;
};

} // namespace layoutfix
