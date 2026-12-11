#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

template <typename T>
class WeakPtr;

template <typename T>
class EnableSharedFromThis;

template <typename T>
class SharedPtr {
  private:
    struct ControlBlock {
        T* ptr;
        size_t strong_count;
        size_t weak_count;
    };

    ControlBlock* control = nullptr;

    friend class WeakPtr<T>;

    explicit SharedPtr(ControlBlock* other) : control(other) {};

  public:
    SharedPtr() noexcept = default;

    explicit SharedPtr(T* ptr) {
        if (ptr == nullptr) {
            return;
        }

        try {
            control = new ControlBlock(ptr, 1, 0);
        } catch (...) {
            delete ptr;
            throw;
        }

        if constexpr (std::is_convertible_v<T*, EnableSharedFromThis<T>*>) {
            auto* base = static_cast<EnableSharedFromThis<T>*>(ptr);
            if (base->weak_ptr.expired()) {
                base->weak_ptr = *this;
            }
        }
    }

    SharedPtr(const SharedPtr& other) noexcept : control(other.control) {
        if (control != nullptr) {
            ++control->strong_count;
        }
    }

    SharedPtr& operator=(const SharedPtr& other) noexcept {
        SharedPtr copy(other);
        std::swap(control, copy.control);
        return *this;
    }

    ~SharedPtr() {
        if (control == nullptr) {
            return;
        }
        
        if (--control->strong_count == 0) {
            delete control->ptr;

            if (control->weak_count == 0) {
                delete control;
            }
        }
    }
};

template <typename T, typename ...Args>
SharedPtr<T> make_shared(Args&&... args) {
    auto ptr = new T(std::forward<Args>(args)...);
    return SharedPtr<T>(ptr);
}
