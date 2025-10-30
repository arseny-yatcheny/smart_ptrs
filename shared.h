#pragma once

#include "sw_fwd.h"  // Forward declaration

#include <assert.h>
#include <concepts>
#include <cstddef>  // std::nullptr_t
#include <type_traits>

class ESFTBase {};

template <typename T>
class EnableSharedFromThis;

// https://en.cppreference.com/w/cpp/memory/shared_ptr
template <typename T>
class SharedPtr {
public:
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructors
    SharedPtr() : ptr_(nullptr) {
    }
    SharedPtr(std::nullptr_t) : ptr_(nullptr) {
    }

    template <typename U>
    explicit SharedPtr(U* ptr) : ptr_(ptr), control_block(new ControlBlockPtr<U>(ptr)) {
        if constexpr (std::is_convertible_v<U*, ESFTBase*>) {
            InitWeakThis(ptr_);
        }
    }

    template <typename Y>
    void InitWeakThis(EnableSharedFromThis<Y>* e) {
        e->GetWeak() = *this;
    }

    SharedPtr(const SharedPtr& other) : ptr_(other.ptr_), control_block(other.control_block) {
        if (control_block) {
            control_block->Increment();
        }
    }

    SharedPtr(SharedPtr&& other) : ptr_(other.ptr_), control_block(other.control_block) {
        other.control_block = nullptr;
        other.ptr_ = nullptr;
    }

    SharedPtr(T* ptr, ControlBlock* cb) : ptr_(ptr), control_block(cb) {
        if constexpr (std::is_convertible_v<T*, ESFTBase*>) {
            InitWeakThis(ptr_);
        }
    }

    // Aliasing constructor
    // #8 from https://en.cppreference.com/w/cpp/memory/shared_ptr/shared_ptr
    template <typename Y>
    SharedPtr(const SharedPtr<Y>& other, T* ptr) noexcept
        : ptr_(ptr), control_block(other.GetBlock()) {
        if (control_block) {
            control_block->Increment();
        }
    }

    template <typename U>
    SharedPtr(const SharedPtr<U>& other) noexcept
        requires std::convertible_to<U*, T*>
        : ptr_(other.Get()), control_block(other.GetBlock()) {
        if (control_block) {
            control_block->Increment();
        }
    }

    template <typename U>
    SharedPtr(SharedPtr<U>&& other) noexcept
        requires std::convertible_to<U*, T*>
        : ptr_(other.Get()), control_block(other.GetBlock()) {
        other.control_block = nullptr;
        other.ptr_ = nullptr;
    }

    // Promote `WeakPtr`
    // #11 from https://en.cppreference.com/w/cpp/memory/shared_ptr/shared_ptr
    explicit SharedPtr(const WeakPtr<T>& other) {
        if (!other.control_block || !other.control_block->GetStrongCounter()) {
            throw BadWeakPtr();
        }
        ptr_ = other.ptr_;
        control_block = other.control_block;
        control_block->Increment();
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // `operator=`-s

    SharedPtr& operator=(const SharedPtr& other) {
        if (this != &other) {
            Reset();
            ptr_ = other.Get();
            control_block = other.GetBlock();
            if (control_block) {
                control_block->Increment();
            }
        }
        return *this;
    }
    SharedPtr& operator=(SharedPtr&& other) noexcept {
        if (this != &other) {
            Reset();
            ptr_ = other.Get();
            control_block = other.GetBlock();
            other.control_block = nullptr;
            other.ptr_ = nullptr;
        }
        return *this;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~SharedPtr() {
        Reset();
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    void Reset() {
        if (control_block) {
            control_block->Decrement();
            control_block = nullptr;
            ptr_ = nullptr;
        }
    }
    template <typename U>
    void Reset(U* ptr) {
        Reset();
        if (ptr) {
            control_block = new ControlBlockPtr<U>(ptr);
            ptr_ = ptr;
        }
    }
    void Swap(SharedPtr& other) {
        std::swap(control_block, other.control_block);
        std::swap(ptr_, other.ptr_);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Observers

    ControlBlock* GetBlock() const {
        return control_block;
    }
    T* Get() const {
        return ptr_;
    }
    T& operator*() const {
        return *ptr_;
    }
    T* operator->() const {
        return ptr_;
    }
    size_t UseCount() const {
        return control_block ? control_block->GetStrongCounter() : 0;
    }
    explicit operator bool() const {
        return ptr_ != nullptr;
    }

    T* ptr_ = nullptr;

    ControlBlock* control_block = nullptr;
};

template <typename T, typename U>
inline bool operator==(const SharedPtr<T>& left, const SharedPtr<U>& right) {
    return left.Get() == right.Get();
}

// Allocate memory only once
template <typename T, typename... Args>
SharedPtr<T> MakeShared(Args&&... args) {
    auto* cb = new ControlBlockCnt<T>(std::forward<Args>(args)...);
    return SharedPtr<T>(static_cast<T*>(cb->Get()), cb);
}

// Look for usage examples in tests
template <typename T>
class EnableSharedFromThis : public ESFTBase {
public:
    SharedPtr<T> SharedFromThis() {
        return weak_this_.Lock();
    }
    SharedPtr<const T> SharedFromThis() const {
        return weak_this_.Lock();
    }

    WeakPtr<T> WeakFromThis() noexcept {
        return weak_this_;
    }
    WeakPtr<const T> WeakFromThis() const noexcept {
        return weak_this_;
    }

    WeakPtr<T>& GetWeak() {
        return weak_this_;
    }

private:
    WeakPtr<T> weak_this_;
};
