#pragma once

#include <exception>

class ControlBlock {
public:
    virtual ~ControlBlock() = default;
    ControlBlock() = default;
    virtual void Destroy() = 0;

    virtual size_t GetStrongCounter() const = 0;

    virtual size_t GetWeakCounter() const = 0;

    virtual void* Get() = 0;

    virtual void Decrement() = 0;

    virtual void DecrementWeak() = 0;

    virtual void Increment() = 0;

    virtual void IncrementWeak() = 0;
};

template <typename T>
class ControlBlockPtr : public ControlBlock {
public:
    explicit ControlBlockPtr(T* ptr) : ptr_(ptr) {
    }

    void Destroy() override {
        if (ptr_) {
            delete ptr_;
            ptr_ = nullptr;
        }
        strong_counter_ = 0;
    }

    void Decrement() override {
        --strong_counter_;
        if (strong_counter_ == 0) {
            ++weak_counter_;
            Destroy();
            --weak_counter_;
            if (weak_counter_ == 0) {
                delete this;
            }
        }
    }

    void Increment() override {
        ++strong_counter_;
    }

    void IncrementWeak() override {
        ++weak_counter_;
    }

    void DecrementWeak() override {
        --weak_counter_;
        if (weak_counter_ == 0 && strong_counter_ == 0) {
            delete this;
        }
    }

    size_t GetStrongCounter() const override {
        return strong_counter_;
    }

    size_t GetWeakCounter() const override {
        return weak_counter_;
    }

    void* Get() override {
        return static_cast<void*>(ptr_);
    }

private:
    T* ptr_;
    size_t strong_counter_ = 1;
    size_t weak_counter_ = 0;
};

template <typename T>
class ControlBlockCnt : public ControlBlock {
public:
    template <typename... Args>
    explicit ControlBlockCnt(Args&&... args) {
        new (&buffer_) T(std::forward<Args>(args)...);
    }

    void Destroy() override {
        T* obj = reinterpret_cast<T*>(&buffer_);
        obj->~T();
        strong_counter_ = 0;
    }

    void Decrement() override {
        --strong_counter_;
        if (strong_counter_ == 0) {
            ++weak_counter_;
            Destroy();
            --weak_counter_;
            if (weak_counter_ == 0) {
                delete this;
            }
        }
    }

    void Increment() override {
        ++strong_counter_;
    }

    void IncrementWeak() override {
        ++weak_counter_;
    }

    void DecrementWeak() override {
        --weak_counter_;
        if (weak_counter_ == 0 && strong_counter_ == 0) {
            delete this;
        }
    }

    size_t GetStrongCounter() const override {
        return strong_counter_;
    }

    size_t GetWeakCounter() const override {
        return weak_counter_;
    }

    void* Get() override {
        return reinterpret_cast<void*>(buffer_);
    }

private:
    alignas(T) unsigned char buffer_[sizeof(T)];
    size_t strong_counter_ = 1;
    size_t weak_counter_ = 0;
};

class BadWeakPtr : public std::exception {};

template <typename T>
class SharedPtr;

template <typename T>
class WeakPtr;
