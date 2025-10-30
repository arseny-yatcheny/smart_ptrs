#pragma once

#include <algorithm>
#include <type_traits>

template <typename T, char, bool = std::is_empty_v<T> && !std::is_final_v<T>>
struct SupportStruct {};

template <typename T, char struct_name>
struct SupportStruct<T, struct_name, true> : T {
    SupportStruct() {
        T();
    }

    SupportStruct(const T&) {
        T();
    }

    SupportStruct(T&&) {
        T();
    }

    T& Get() {
        return *this;
    }

    const T& Get() const {
        return *this;
    }
};

template <typename T, char struct_name>
struct SupportStruct<T, struct_name, false> {
    SupportStruct() {
        T();
    }

    SupportStruct(const T& field) : field(field) {
    }

    SupportStruct(T&& field) : field(std::move(field)) {
    }

    T& Get() {
        return field;
    }

    const T& Get() const {
        return field;
    }
    T field;
};

template <typename F, typename S>
class CompressedPair : SupportStruct<F, 'f'>, SupportStruct<S, 's'> {
public:
    CompressedPair(const F& first, const S& second)
        : SupportStruct<F, 'f'>(first), SupportStruct<S, 's'>(second) {
    }

    CompressedPair(F&& first, const S& second)
        : SupportStruct<F, 'f'>(std::move(first)), SupportStruct<S, 's'>(second) {
    }

    CompressedPair(const F& first, S&& second)
        : SupportStruct<F, 'f'>(first), SupportStruct<S, 's'>(std::move(second)) {
    }

    CompressedPair(F&& first, S&& second)
        : SupportStruct<F, 'f'>(std::move(first)), SupportStruct<S, 's'>(std::move(second)) {
    }

    CompressedPair() : SupportStruct<F, 'f'>(F()), SupportStruct<S, 's'>(S()) {
    }

    const F& GetFirst() const {
        return SupportStruct<F, 'f'>::Get();
    }

    F& GetFirst() {
        return SupportStruct<F, 'f'>::Get();
    }

    const S& GetSecond() const {
        return SupportStruct<S, 's'>::Get();
    }

    S& GetSecond() {
        return SupportStruct<S, 's'>::Get();
    }
};