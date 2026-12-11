#pragma once

#include "shared_ptr.hpp"
#include "weak_ptr.hpp"

template <typename T>
class EnableSharedFromThis {
  protected:
    EnableSharedFromThis() noexcept = default;

    EnableSharedFromThis(const EnableSharedFromThis&) noexcept {}

    EnableSharedFromThis& operator=(const EnableSharedFromThis&) noexcept {
        return *this;
    }

  public:
    SharedPtr<T> shared_from_this() const {
        return weak_ptr.lock();
    }

  private:
    WeakPtr<T> weak_ptr;

    friend class SharedPtr<T>;
};
