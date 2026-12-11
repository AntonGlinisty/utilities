#pragma once

#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

template <typename T, typename Deleter = std::default_delete<T>>
class UniquePtr {
  public:
    using pointer = T*;
    using element_type = T;
    using deleter_type = Deleter;

    explicit UniquePtr(T* ptr, Deleter deleter = Deleter()) : ptr(ptr), deleter(std::move(deleter)) {}
    ~UniquePtr() {
        if (ptr != nullptr) {
            deleter(ptr);
        }
    }

    UniquePtr(const UniquePtr&) = delete;
    UniquePtr& operator=(const UniquePtr&) = delete;

    UniquePtr(UniquePtr&& other) noexcept : ptr(other.release()), deleter(std::move(other.deleter)) {}

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (this != &other) {
            reset(other.release());
            deleter = std::move(other.deleter);
        }
        return *this;
    }

    pointer release() noexcept {
        return std::exchange(ptr, nullptr);
    }

    void reset(pointer new_ptr = pointer()) noexcept {
        pointer old_ptr = std::exchange(ptr, new_ptr);
        if (old_ptr != nullptr) {
            deleter(old_ptr);
        }
    }

    void swap(UniquePtr& other) noexcept {
        std::swap(ptr, other.ptr);
        std::swap(deleter, other.deleter);
    }

    pointer get() const noexcept {
        return ptr;
    }

    Deleter& get_deleter() noexcept {
        return deleter;
    }

    const Deleter& get_deleter() const noexcept {
        return deleter;
    }

    explicit operator bool() const noexcept {
        return ptr != nullptr;
    }

    T& operator*() const {
        return *ptr;
    }

    T* operator->() const {
        return ptr;
    }

  private:
    T* ptr;
    Deleter deleter;
};

template <typename T, typename ...Args>
UniquePtr<T> make_unique(Args&&... args) {
    auto ptr = new T(std::forward<Args>(args)...);
    return UniquePtr<T>(ptr);
}
