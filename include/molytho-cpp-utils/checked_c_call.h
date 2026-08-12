#ifndef MOLYTHO_CPP_UTILS_CHECKED_C_CALL
#define MOLYTHO_CPP_UTILS_CHECKED_C_CALL

#include <concepts>
#include <system_error>

namespace molytho::checked_c_call {
    template<class T, class U>
    concept result_checker = requires(const T &t, const U &u) {
        { t(u) } -> std::same_as<bool>;
    };

    template<class T, class U>
    concept errno_source = requires(const T &t, const U &u) {
        { t(u) } -> std::same_as<int>;
    };

    struct zero_checker {
        constexpr bool operator()(auto val) const noexcept { return val == 0; }
    };

    struct gt_zero_checker {
        constexpr bool operator()(auto val) const noexcept { return val > 0; }
    };

    struct ge_zero_checker {
        constexpr bool operator()(auto val) const noexcept { return val >= 0; }
    };

    struct lt_zero_checker {
        constexpr bool operator()(auto val) const noexcept { return val < 0; }
    };

    struct le_zero_checker {
        constexpr bool operator()(auto val) const noexcept { return val <= 0; }
    };

    struct errno_errno_source {
        int operator()(auto) const noexcept { return errno; }
    };

    template<class T>
    constexpr T check(T &&result, result_checker<T> auto checker,
        errno_source<T> auto errno_source = errno_errno_source {}) {
        if (!checker(result)) {
            throw std::system_error(errno_source(result), std::system_category());
        }
        return result;
    }

    template<class T, result_checker<T> C>
    constexpr T check(T &&result, C &&checker) {
        return check(std::forward<T>(result), std::forward<C>(checker), errno_errno_source {});
    }

    template<class T>
    T check_zero(T &&result) {
        return check(std::forward<T>(result), zero_checker {});
    }

    template<class T>
    T check_gt_zero(T &&result) {
        return check(std::forward<T>(result), gt_zero_checker {});
    }

    template<class T>
    T check_ge_zero(T &&result) {
        return check(std::forward<T>(result), ge_zero_checker {});
    }

    template<class T>
    T check_lt_zero(T &&result) {
        return check(std::forward<T>(result), lt_zero_checker {});
    }

    template<class T>
    T check_le_zero(T &&result) {
        return check(std::forward<T>(result), le_zero_checker {});
    }

    struct retval_errno_source {
        int operator()(int retval) const noexcept { return -retval; }
    };

    constexpr int check_retval(int result) {
        return check(result, ge_zero_checker {}, retval_errno_source {});
    }

} // namespace molytho::checked_c_call

#endif