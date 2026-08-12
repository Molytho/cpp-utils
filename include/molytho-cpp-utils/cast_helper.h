#ifndef MOLYTHO_CPP_UTILS_CAST_HELPER_H
#define MOLYTHO_CPP_UTILS_CAST_HELPER_H

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <span>
#include <version>

namespace molytho::utils {

#ifdef __cpp_lib_start_lifetime_as
    // C++23 version
    template<class T>
        requires std::is_trivially_copyable_v<T> && std::is_implicit_lifetime_v<T>
    T &object_representation_cast(std::span<std::byte, sizeof(T)> buffer) noexcept {
        // verify the pointer is properly aligned to contain T underneath
        if (reinterpret_cast<std::uintptr_t>(buffer.data()) % alignof(T) != 0) {
            std::abort();
        }
        return *std::start_lifetime_as<T>(buffer.data());
    }

    namespace detail {
        template<class T>
        concept object_representation_cast_cpp_20_requirement
            = std::is_trivially_copyable_v<T> && !std::is_implicit_lifetime_v<T>;
    }

#else
    namespace detail {
        template<class T>
        concept object_representation_cast_cpp_20_requirement = std::is_trivially_copyable_v<T>;
    }
#endif

    // C++20 version
    template<class T>
        requires detail::object_representation_cast_cpp_20_requirement<T>
    T &object_representation_cast(std::span<std::byte, sizeof(T)> buffer) noexcept {
        // verify the pointer is properly aligned to contain T underneath
        if (reinterpret_cast<std::uintptr_t>(buffer.data()) % alignof(T) != 0) {
            std::abort();
        }

        std::byte buf[sizeof(T)]; // just a byte array, a temporary storage to
        // backup the original mem representation, since it can be distorted later
        std::memcpy(&buf[0], buffer.data(), buffer.size());

        // starting lifetime of T inside the data and perform non-vacuous
        // initialization https://timsong-cpp.github.io/cppwp/n4659/basic.life#1.2
        // that could change the underlying memory. Previous content is implicitly
        // destroyed https://timsong-cpp.github.io/cppwp/n4659/basic.life#5
        // Starting lifetime of T is mandatory because
        // https://timsong-cpp.github.io/cppwp/n4659/basic.life#4
        T *ptr = new (buffer.data()) T;

        // replacing byte representation
        std::memcpy(ptr, &buf[0], sizeof(T));

        // now *ptr is created in data memory buffer, it has its lifetime started
        // and it has a proper byte representation.
        // Since T is trivially copyable, it also has a trivial destructor, so
        // there's no special need to call a destructor to end its lifetime.
        return *ptr;
    }

    template<class T>
    T &object_representation_cast(std::span<char, sizeof(T)> buffer) noexcept {
        return object_representation_cast(std::as_writable_bytes(buffer));
    }

    template<class T>
    T &object_representation_cast(std::span<unsigned char, sizeof(T)> buffer) noexcept {
        return object_representation_cast(std::as_writable_bytes(buffer));
    }

} // namespace molytho::utils

#endif