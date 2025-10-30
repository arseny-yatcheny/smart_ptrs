#pragma once

#include "compressed_pair.h"

#include <cstddef>  // std::nullptr_t
#include <utility>
#include <type_traits>
#include <concepts>

struct Slug {
    template <typename T>
    void operator()(T* p) const {
        delete p;
    }
};

// Primary template
template <typename T, typename Deleter = Slug>
class UniquePtr {
public:
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructors

    template <typename U, typename E>
    UniquePtr(UniquePtr<U, E>&& other) noexcept
        : ptr_(other.ptr_.GetFirst(), std::move(other.ptr_.GetSecond())) {
        other.ptr_.GetFirst() = nullptr;
    }

    explicit UniquePtr(T* ptr = nullptr) : ptr_(ptr, Deleter()) {
    }
    UniquePtr(T* ptr, Deleter deleter) : ptr_(ptr, std::move(deleter)) {
    }

    UniquePtr(UniquePtr&& other) noexcept : ptr_(std::move(other.ptr_)) {
        other.ptr_.GetFirst() = nullptr;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // `operator=`-s

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (this != &other) {
            if (ptr_.GetFirst()) {
                ptr_.GetSecond()(ptr_.GetFirst());
            }
            ptr_ = std::move(other.ptr_);
            other.ptr_.GetFirst() = nullptr;
        }
        return *this;
    }
    UniquePtr& operator=(std::nullptr_t) {
        Reset();
        return *this;
    }

    UniquePtr& operator=(UniquePtr&) = delete;
    UniquePtr(UniquePtr&) = delete;

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~UniquePtr() {
        if (ptr_.GetFirst() != nullptr) {
            ptr_.GetSecond()(ptr_.GetFirst());
        }
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    T* Release() {
        auto tmp = ptr_.GetFirst();
        ptr_.GetFirst() = nullptr;
        return tmp;
    }
    void Reset(T* ptr = nullptr) {
        auto prev = ptr_.GetFirst();
        ptr_.GetFirst() = ptr;
        if (prev) {
            ptr_.GetSecond()(prev);
        }
    }
    void Swap(UniquePtr& other) {
        std::swap(ptr_, other.ptr_);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Observers

    T* Get() const {
        return ptr_.GetFirst();
    }
    Deleter& GetDeleter() {
        return ptr_.GetSecond();
    }
    const Deleter& GetDeleter() const {
        return ptr_.GetSecond();
    }
    explicit operator bool() const {
        return ptr_.GetFirst() != nullptr;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Single-object dereference operators

    template <typename U = T>
    std::enable_if_t<!std::is_void_v<U>, U&> operator*() const {
        return *ptr_.GetFirst();
    }
    T* operator->() const {
        return ptr_.GetFirst();
    }
    CompressedPair<T*, Deleter> ptr_;
};

// Specialization for arrays
template <typename T, typename Deleter>
class UniquePtr<T[], Deleter> {
public:
    explicit UniquePtr(T* ptr = nullptr) : ptr_(ptr, Deleter()) {
    }

    ~UniquePtr() {
        Reset();
    }

    T& operator[](size_t i) const {
        return ptr_.GetFirst()[i];
    }

    void Reset(T* ptr = nullptr) {
        if (ptr_.GetFirst()) {
            delete[] ptr_.GetFirst();
        }
        ptr_.GetFirst() = ptr;
    }

private:
    CompressedPair<T*, Deleter> ptr_;
};
