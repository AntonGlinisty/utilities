#pragma once

#include "shared_ptr.hpp"
#include <utility>

template <typename T>
class WeakPtr {
  private:
    typename SharedPtr<T>::ControlBlock* control = nullptr;

  public:
    WeakPtr() noexcept = default;

    WeakPtr(const SharedPtr<T>& other) : control(other.control) {
        if (control != nullptr) {
            ++control->weak_count;
        }
    }

    WeakPtr(const WeakPtr& other) noexcept : control(other.control) {
        if (control != nullptr) {
            ++control->weak_count;
        }
    }

    WeakPtr& operator=(const WeakPtr<T>& other) {
        WeakPtr copy(other);
        std::swap(control, copy.control);
        return *this;
    }

    ~WeakPtr() {
        if (control == nullptr) {
            return;
        }

        if (--control->weak_count == 0 && control->strong_count == 0) {
            // deallocate
        }

    }

    bool expired() const {
        return control == nullptr || control->strong_count == 0;
    }

    SharedPtr<T> lock() const {
        if (this->expired()) {
            return {};
        }
        
        ++control->strong_count;
        return SharedPtr<T>(control);
    }
};
