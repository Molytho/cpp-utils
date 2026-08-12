#ifndef MOLYTHO_CPP_UTILS_FLAT_SET_H
#define MOLYTHO_CPP_UTILS_FLAT_SET_H

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <ranges>
#include <type_traits>
#include <vector>

namespace molytho::container {
    struct sorted_unique_t {
        explicit sorted_unique_t() = default;
    };

    constexpr inline sorted_unique_t sorted_unique {};

    struct sorted_equivalent_t {
        explicit sorted_equivalent_t() = default;
    };

    constexpr inline sorted_equivalent_t sorted_equivalent {};

    struct from_range_t {
        explicit from_range_t() = default;
    };

    constexpr inline from_range_t from_range {};

    namespace detail {
        template<class R, class T>
        concept container_compatible_range
            = std::ranges::input_range<R> && std::convertible_to<std::ranges::range_reference_t<R>, T>;

        template<class T>
        concept comparator_is_transparent = requires {
            typename T::is_transparent;
            std::is_object_v<typename T::is_transparent>;
        };

        template<class T, class Alloc>
        struct value_destructor {
            Alloc &m_alloc;
            T &m_value;

            ~value_destructor() {
                std::allocator_traits<Alloc>::destroy(m_alloc, std::addressof(m_value));
            }
        };

        template<class Derived, class SortedTag, class Key, class Compare, class KeyContainer>
        class flat_sets_base {
        public:
            using container_type         = KeyContainer;
            using key_type               = Key;
            using value_type             = Key;
            using key_compare            = Compare;
            using value_compare          = Compare;
            using reference              = value_type &;
            using const_reference        = const value_type &;
            using size_type              = typename KeyContainer::size_type;
            using difference_type        = typename KeyContainer::difference_type;
            using iterator               = typename KeyContainer::const_iterator;
            using const_iterator         = typename KeyContainer::const_iterator;
            using reverse_iterator       = std::reverse_iterator<iterator>;
            using const_reverse_iterator = std::reverse_iterator<const_iterator>;

            flat_sets_base() : flat_sets_base(key_compare()) { }

            template<class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            flat_sets_base(const flat_sets_base &other, const Allocator &alloc) :
                    m_comparator(other.m_comparator),
                    m_container(std::make_obj_using_allocator<container_type>(alloc, other.m_container)) { }

            template<class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            flat_sets_base(flat_sets_base &&other, const Allocator &alloc) :
                    m_comparator(std::move(other.m_comparator)),
                    m_container(std::make_obj_using_allocator<container_type>(alloc, std::move(other.m_container))) {
            }

            explicit flat_sets_base(container_type cont, const key_compare &comp = key_compare()) :
                    m_comparator(comp), m_container(std::move(cont)) {
                std::sort(m_container.begin(), m_container.end(), m_comparator);
            }

            template<class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            flat_sets_base(const container_type &cont, const Allocator &alloc) :
                    flat_sets_base(std::make_obj_using_allocator<container_type>(alloc, cont)) { }

            template<class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            flat_sets_base(const container_type &cont, const key_compare &comp, const Allocator &alloc) :
                    flat_sets_base(std::make_obj_using_allocator<container_type>(alloc, cont), comp) { }

            flat_sets_base(SortedTag, container_type cont, const key_compare &comp = key_compare()) :
                    m_comparator(comp), m_container(std::move(cont)) { }

            template<class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            flat_sets_base(SortedTag tag, const container_type &cont, const Allocator &alloc) :
                    flat_sets_base(tag, std::make_obj_using_allocator<container_type>(alloc, cont)) { }

            template<class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            flat_sets_base(SortedTag tag, const container_type &cont, const key_compare &comp,
                const Allocator &alloc) :
                    flat_sets_base(tag, std::make_obj_using_allocator<container_type>(alloc, cont), comp) { }

            explicit flat_sets_base(const key_compare &comp) : m_comparator(comp), m_container() { }

            template<class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            flat_sets_base(const key_compare &comp, const Allocator &alloc) :
                    m_comparator(comp), m_container(std::make_obj_using_allocator<container_type>(alloc)) { }

            template<class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            explicit flat_sets_base(const Allocator &alloc) :
                    m_comparator(), m_container(std::make_obj_using_allocator<container_type>(alloc)) { }

            template<class InputIter>
            flat_sets_base(InputIter first, InputIter last, const key_compare &comp = key_compare()) :
                    m_comparator(comp), m_container() {
                derived()->insert(first, last);
            }

            template<class InputIter, class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            flat_sets_base(InputIter first, InputIter last, const key_compare &comp, const Allocator &alloc) :
                    m_comparator(comp), m_container(std::make_obj_using_allocator<container_type>(alloc)) {
                derived()->insert(first, last);
            }

            template<class InputIter, class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            flat_sets_base(InputIter first, InputIter last, const Allocator &alloc) :
                    m_comparator(), m_container(std::make_obj_using_allocator<container_type>(alloc)) {
                derived()->insert(first, last);
            }

            template<container_compatible_range<value_type> R>
            flat_sets_base(from_range_t, R &&rg, const key_compare &comp) : flat_sets_base(comp) {
                derived()->insert_range(std::forward<R>(rg));
            }

            template<container_compatible_range<value_type> R>
            flat_sets_base(from_range_t fr, R &&rg) :
                    flat_sets_base(fr, std::forward<R>(rg), key_compare()) { }

            template<container_compatible_range<value_type> R, class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            flat_sets_base(from_range_t, R &&rg, const Allocator &alloc) : flat_sets_base(alloc) {
                derived()->insert_range(std::forward<R>(rg));
            }

            template<container_compatible_range<value_type> R, class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            flat_sets_base(from_range_t, R &&rg, const key_compare &comp, const Allocator &alloc) :
                    flat_sets_base(comp, alloc) {
                derived()->insert_range(std::forward<R>(rg));
            }

            template<class InputIter>
            flat_sets_base(SortedTag, InputIter first, InputIter last, const key_compare &comp = key_compare()) :
                    m_comparator(comp), m_container(first, last) { }

            template<class InputIter, class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            flat_sets_base(SortedTag, InputIter first, InputIter last, const key_compare &comp,
                const Allocator &alloc) :
                    m_comparator(comp),
                    m_container(std::make_obj_using_allocator<container_type>(alloc, first, last)) { }

            template<class InputIter, class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            flat_sets_base(SortedTag, InputIter first, InputIter last, const Allocator &alloc) :
                    m_comparator(),
                    m_container(std::make_obj_using_allocator<container_type>(alloc, first, last)) { }

            flat_sets_base(std::initializer_list<value_type> init, const key_compare &comp = key_compare()) :
                    flat_sets_base(init.begin(), init.end(), comp) { }

            template<class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            flat_sets_base(std::initializer_list<value_type> init, const key_compare &comp,
                const Allocator &alloc) : flat_sets_base(init.begin(), init.end(), comp, alloc) { }

            template<class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            flat_sets_base(std::initializer_list<value_type> init, const Allocator &alloc) :
                    flat_sets_base(init.begin(), init.end(), alloc) { }

            flat_sets_base(SortedTag s, std::initializer_list<value_type> init,
                const key_compare &comp = key_compare()) :
                    flat_sets_base(s, init.begin(), init.end(), comp) { }

            template<class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            flat_sets_base(SortedTag s, std::initializer_list<value_type> init,
                const key_compare &comp, const Allocator &alloc) :
                    flat_sets_base(s, init.begin(), init.end(), comp, alloc) { }

            template<class Allocator>
                requires std::uses_allocator_v<container_type, Allocator>
            flat_sets_base(SortedTag s, std::initializer_list<value_type> init, const Allocator &alloc) :
                    flat_sets_base(s, init.begin(), init.end(), alloc) { }

            Derived &operator=(std::initializer_list<key_type> ilist) {
                *derived() = Derived(ilist);
                return *derived();
            }

            const_iterator begin() const noexcept { return m_container.cbegin(); }

            const_iterator cbegin() const noexcept { return m_container.cbegin(); }

            const_iterator end() const noexcept { return m_container.cend(); }

            const_iterator cend() const noexcept { return m_container.cend(); }

            const_reverse_iterator rbegin() const noexcept { return m_container.crbegin(); }

            const_reverse_iterator crbegin() const noexcept { return m_container.crbegin(); }

            const_reverse_iterator rend() const noexcept { return m_container.crend(); }

            const_reverse_iterator crend() const noexcept { return m_container.crend(); }

            bool empty() const noexcept { return begin() == end(); }

            size_type size() const noexcept { return m_container.size(); }

            size_type max_size() const noexcept { return m_container.max_size(); }

            auto insert(const value_type &value) { return derived()->emplace(value); }

            auto insert(value_type &&value) { return derived()->emplace(std::move(value)); }

            iterator insert(const_iterator pos, const value_type &value) {
                return derived()->emplace_hint(pos, value);
            }

            iterator insert(const_iterator pos, value_type &&value) {
                return derived()->emplace_hint(pos, std::move(value));
            }

            template<class InputIt>
            void insert(InputIt first, InputIt last) {
                auto newly_added_it = m_container.insert(m_container.cend(), first, last);
                auto end            = m_container.end();
                std::sort(newly_added_it, end, m_comparator);
                std::inplace_merge(m_container.begin(), newly_added_it, end, m_comparator);
            }

            template<class InputIt>
            void insert(SortedTag, InputIt first, InputIt last) {
                derived()->insert(first, last);
            }

            void insert(std::initializer_list<key_type> ilist) {
                derived()->insert(ilist.begin(), ilist.end());
            }

            void insert(SortedTag s, std::initializer_list<key_type> ilist) {
                derived()->insert(s, ilist.begin(), ilist.end());
            }

            template<container_compatible_range<value_type> R>
            void insert_range(R &&rg) {
                derived()->insert(rg.begin(), rg.end());
            }

            container_type extract() && { return std::move(m_container); }

            void replace(container_type &&cont) { m_container = std::move(cont); }

            iterator erase(const_iterator pos) { return m_container.erase(pos); }

            iterator erase(const_iterator first, const_iterator last) {
                return m_container.erase(first, last);
            }

            size_type erase(const Key &x) { return derived()->erase_impl(x); }

            template<class K>
                requires(comparator_is_transparent<Compare>)
            size_type erase(K &&x) {
                return derived()->erase_impl(x);
            }

            void swap(Derived &other) noexcept {
                using std::swap;
                swap(m_container, other.m_container);
                swap(m_comparator, other.m_comparator);
            }

            void clear() noexcept { m_container.clear(); }

            const_iterator find(const Key &x) const { return find_impl(x); }

            template<class K>
                requires(comparator_is_transparent<Compare>)
            const_iterator find(const K &x) const {
                return find_impl(x);
            }

            size_type count(const Key &x) const { return count_impl(x); }

            template<class K>
                requires(comparator_is_transparent<Compare>)
            size_type count(const K &x) const {
                return count_impl(x);
            }

            bool contains(const Key &x) const { return contains_impl(x); }

            template<class K>
                requires(comparator_is_transparent<Compare>)
            bool contains(const K &x) const {
                return contains_impl(x);
            }

            const_iterator lower_bound(const Key &x) const { return lower_bound_impl(x); }

            template<class K>
                requires(comparator_is_transparent<Compare>)
            const_iterator lower_bound(const K &x) const {
                return lower_bound_impl(x);
            }

            const_iterator upper_bound(const Key &x) const { return upper_bound_impl(x); }

            template<class K>
                requires(comparator_is_transparent<Compare>)
            const_iterator upper_bound(const K &x) const {
                return upper_bound_impl(x);
            }

            std::pair<const_iterator, const_iterator> equal_range(const Key &x) const {
                return equal_range_impl(x);
            }

            template<class K>
                requires(comparator_is_transparent<Compare>)
            std::pair<const_iterator, const_iterator> equal_range(const K &x) const {
                return equal_range_impl(x);
            }

            key_compare key_comp() const { return m_comparator; }

            value_compare value_comp() const { return m_comparator; }

            friend void swap(Derived &lhs, Derived &rhs) noexcept { lhs.swap(rhs); }


        protected:
            template<class T, class U>
            bool is_equal(const T &a, const U &b) const {
                return !m_comparator(a, b) && !m_comparator(b, a);
            }

            [[no_unique_address]] Compare m_comparator;
            KeyContainer m_container;

        private:
            Derived *derived() noexcept { return static_cast<Derived *>(this); }

            const Derived *derived() const noexcept { return static_cast<Derived *>(this); }

            template<class K>
            const_iterator find_impl(const K &x) const {
                auto it = lower_bound(x);
                if (it != cend() && is_equal(*it, x)) {
                    return it;
                } else {
                    return cend();
                }
            }

            template<class K>
            size_type count_impl(const K &x) const {
                auto [lower_bound, upper_bound] = equal_range(x);
                return std::distance(lower_bound, upper_bound);
            }

            template<class K>
            bool contains_impl(const K &x) const {
                return std::binary_search(cbegin(), cend(), x, m_comparator);
            }

            template<class K>
            const_iterator lower_bound_impl(const K &x) const {
                return std::lower_bound(cbegin(), cend(), x, m_comparator);
            }

            template<class K>
            const_iterator upper_bound_impl(const K &x) const {
                return std::upper_bound(cbegin(), cend(), x, m_comparator);
            }

            template<class K>
            std::pair<const_iterator, const_iterator> equal_range_impl(const K &x) const {
                return std::equal_range(cbegin(), cend(), x, m_comparator);
            }
        };
    } // namespace detail

    template<class Key, class Compare = std::less<Key>, class KeyContainer = std::vector<Key>>
    class flat_set :
            public detail::flat_sets_base<flat_set<Key, Compare, KeyContainer>, sorted_unique_t, Key, Compare, KeyContainer> {
        using Base
            = detail::flat_sets_base<flat_set<Key, Compare, KeyContainer>, sorted_unique_t, Key, Compare, KeyContainer>;

        using value_type     = Base::value_type;
        using container_type = Base::container_type;
        using key_compare    = Base::key_compare;
        using iterator       = Base::iterator;
        using const_iterator = Base::const_iterator;
        using size_type      = Base::size_type;

    public:
        using Base::Base;

        explicit flat_set(container_type cont, const key_compare &comp = key_compare()) :
                Base(std::move(cont), comp) {
            auto last = std::unique(Base::m_container.begin(),
                Base::m_container.end(),
                [&](const value_type &a, const value_type &b) { return this->is_equal(a, b); });
            Base::m_container.erase(last, Base::m_container.end());
        }

        template<class... Args>
            requires std::is_constructible_v<value_type, Args...>
        std::pair<iterator, bool> emplace(Args &&...args) {
            using Alloc = typename KeyContainer::allocator_type;
            std::aligned_storage_t<sizeof(value_type), alignof(value_type)> storage;
            auto alloc = Base::m_container.get_allocator();
            std::allocator_traits<Alloc>::construct(alloc,
                reinterpret_cast<value_type *>(&storage),
                std::forward<Args>(args)...);
            value_type &value = *std::launder(reinterpret_cast<value_type *>(&storage));
            detail::value_destructor destructor {alloc, value};

            auto it = Base::lower_bound(value);
            if (it == Base::cend() || *it != value) {
                auto result_it = Base::m_container.insert(it, std::move(value));
                return {result_it, true};
            } else {
                return {it, false};
            }
        }

        template<class... Args>
            requires std::is_constructible_v<value_type, Args...>
        iterator emplace_hint(const_iterator hint, Args &&...args) {
            using Alloc = typename KeyContainer::allocator_type;
            std::aligned_storage_t<sizeof(value_type), alignof(value_type)> storage;
            auto alloc = Base::m_container.get_allocator();
            std::allocator_traits<Alloc>::construct(alloc,
                reinterpret_cast<value_type *>(&storage),
                std::forward<Args>(args)...);
            value_type &value = *std::launder(reinterpret_cast<value_type *>(&storage));
            detail::value_destructor destructor {alloc, value};

            if (hint != Base::cend() && Base::is_equal(value, *hint)) {
                return hint;
            }

            bool current_is_bigger = hint == Base::cend() || Base::m_comparator(value, *hint);
            bool prev_is_smaller = hint == Base::cbegin() || Base::m_comparator(*(hint - 1), value);
            if (!current_is_bigger || !prev_is_smaller) {
                // Hint is wrong
                hint = Base::lower_bound(value);
                if (hint != Base::cend() && Base::is_equal(value, *hint)) {
                    return hint;
                }
            }
            return Base::m_container.insert(hint, std::move(value));
        }

        using Base::insert;

        template<class K>
            requires detail::comparator_is_transparent<Compare> && std::is_constructible_v<value_type, K>
        iterator insert(const_iterator pos, K &&x) {
            if (auto it = Base::find(x); it != Base::cend()) {
                return it;
            } else {
                return emplace_hint(pos, std::forward<K>(x));
            }
        }

        template<class InputIt>
        void insert(InputIt first, InputIt last) {
            Base::insert(first, last);
            auto erase_begin = std::unique(Base::m_container.begin(),
                Base::m_container.end(),
                [&](const value_type &a, const value_type &b) { return Base::is_equal(a, b); });
            Base::m_container.erase(erase_begin, Base::m_container.end());
        }

        template<class K>
        std::pair<iterator, bool> insert(K &&x) {
            if (auto it = Base::find(x); it != Base::cend()) {
                return std::make_pair(it, false);
            } else {
                return emplace(std::forward<K>(x));
            }
        }

    private:
        friend Base;

        template<class K>
        size_type erase_impl(K &&x) {
            auto it = Base::find(x);
            if (it != Base::cend()) {
                Base::erase(it);
                return 1;
            } else {
                return 0;
            }
        }
    };

    template<class InputIt>
    using iter_val_t = typename std::iterator_traits<InputIt>::value_type;

    template<class Allocator, class T>
    using alloc_rebind = typename std::allocator_traits<Allocator>::template rebind_alloc<T>;

    template<class KeyContainer, class Compare = std::less<typename KeyContainer::value_type>>
    flat_set(KeyContainer, Compare = Compare())
        -> flat_set<typename KeyContainer::value_type, Compare, KeyContainer>;

    template<class KeyContainer, class Allocator>
    flat_set(KeyContainer, Allocator)
        -> flat_set<typename KeyContainer::value_type, std::less<typename KeyContainer::value_type>, KeyContainer>;

    template<class KeyContainer, class Compare, class Allocator>
    flat_set(KeyContainer, Compare, Allocator)
        -> flat_set<typename KeyContainer::value_type, Compare, KeyContainer>;

    template<class KeyContainer, class Compare = std::less<typename KeyContainer::value_type>>
    flat_set(sorted_unique_t, KeyContainer, Compare = Compare())
        -> flat_set<typename KeyContainer::value_type, Compare, KeyContainer>;

    template<class KeyContainer, class Allocator>
    flat_set(sorted_unique_t, KeyContainer, Allocator)
        -> flat_set<typename KeyContainer::value_type, std::less<typename KeyContainer::value_type>, KeyContainer>;

    template<class KeyContainer, class Compare, class Allocator>
    flat_set(sorted_unique_t, KeyContainer, Compare, Allocator)
        -> flat_set<typename KeyContainer::value_type, Compare, KeyContainer>;

    template<class InputIt, class Compare = std::less<iter_val_t<InputIt>>>
    flat_set(InputIt, InputIt, Compare = Compare()) -> flat_set<iter_val_t<InputIt>, Compare>;

    template<class InputIt, class Compare = std::less<iter_val_t<InputIt>>>
    flat_set(sorted_unique_t, InputIt, InputIt, Compare = Compare())
        -> flat_set<iter_val_t<InputIt>, Compare>;

    template<std::ranges::input_range R, class Compare = std::less<std::ranges::range_value_t<R>>,
        class Allocator = std::allocator<std::ranges::range_value_t<R>>>
    flat_set(from_range_t, R &&, Compare = Compare(),
        Allocator = Allocator()) -> flat_set<std::ranges::range_value_t<R>, Compare,
        std::vector<std::ranges::range_value_t<R>, alloc_rebind<Allocator, std::ranges::range_value_t<R>>>>;

    template<std::ranges::input_range R, class Allocator>
    flat_set(from_range_t, R &&, Allocator)
        -> flat_set<std::ranges::range_value_t<R>, std::less<std::ranges::range_value_t<R>>,
            std::vector<std::ranges::range_value_t<R>, alloc_rebind<Allocator, std::ranges::range_value_t<R>>>>;

    template<class Key, class Compare = std::less<Key>>
    flat_set(std::initializer_list<Key>, Compare = Compare()) -> flat_set<Key, Compare>;

    template<class Key, class Compare = std::less<Key>>
    flat_set(sorted_unique_t, std::initializer_list<Key>, Compare = Compare()) -> flat_set<Key, Compare>;

    template<class Key, class Compare = std::less<Key>, class KeyContainer = std::vector<Key>>
    class flat_multiset :
            public detail::flat_sets_base<flat_multiset<Key, Compare, KeyContainer>, sorted_equivalent_t, Key, Compare, KeyContainer> {
        using Base
            = detail::flat_sets_base<flat_multiset<Key, Compare, KeyContainer>, sorted_equivalent_t, Key, Compare, KeyContainer>;

        using value_type     = Base::value_type;
        using container_type = Base::container_type;
        using key_compare    = Base::key_compare;
        using iterator       = Base::iterator;
        using const_iterator = Base::const_iterator;
        using size_type      = Base::size_type;

    public:
        using Base::Base;

        template<class... Args>
            requires std::is_constructible_v<value_type, Args...>
        iterator emplace(Args &&...args) {
            using Alloc = typename KeyContainer::allocator_type;
            std::aligned_storage_t<sizeof(value_type), alignof(value_type)> storage;
            auto alloc = Base::m_container.get_allocator();
            std::allocator_traits<Alloc>::construct(alloc,
                reinterpret_cast<value_type *>(&storage),
                std::forward<Args>(args)...);
            value_type &value = *std::launder(reinterpret_cast<value_type *>(&storage));
            detail::value_destructor destructor {alloc, value};

            auto it = Base::lower_bound(value);
            return Base::m_container.insert(it, std::move(value));
        }

        template<class... Args>
            requires std::is_constructible_v<value_type, Args...>
        iterator emplace_hint(const_iterator hint, Args &&...args) {
            using Alloc = typename KeyContainer::allocator_type;
            std::aligned_storage_t<sizeof(value_type), alignof(value_type)> storage;
            auto alloc = Base::m_container.get_allocator();
            std::allocator_traits<Alloc>::construct(alloc,
                reinterpret_cast<value_type *>(&storage),
                std::forward<Args>(args)...);
            value_type &value = *std::launder(reinterpret_cast<value_type *>(&storage));
            detail::value_destructor destructor {alloc, value};

            if (hint != Base::cend() && Base::is_equal(value, *hint)) {
                return Base::m_container.insert(hint, std::move(value));
            }

            bool current_is_bigger = hint == Base::cend() || Base::m_comparator(value, *hint);
            bool prev_is_smaller = hint == Base::cbegin() || Base::m_comparator(*(hint - 1), value);
            if (!current_is_bigger || !prev_is_smaller) {
                // Hint is wrong
                hint = Base::lower_bound(value);
            }
            return Base::m_container.insert(hint, std::move(value));
        }

    private:
        friend Base;

        template<class K>
        size_type erase_impl(K &&x) {
            auto [begin, end] = Base::equal_range(x);
            size_type count   = std::distance(begin, end);
            if (begin != end) {
                Base::erase(begin, end);
            }
            return count;
        }
    };

    template<class KeyContainer, class Compare = std::less<typename KeyContainer::value_type>>
    flat_multiset(KeyContainer, Compare = Compare())
        -> flat_multiset<typename KeyContainer::value_type, Compare, KeyContainer>;

    template<class KeyContainer, class Allocator>
    flat_multiset(KeyContainer, Allocator)
        -> flat_multiset<typename KeyContainer::value_type, std::less<typename KeyContainer::value_type>, KeyContainer>;

    template<class KeyContainer, class Compare, class Allocator>
    flat_multiset(KeyContainer, Compare, Allocator)
        -> flat_multiset<typename KeyContainer::value_type, Compare, KeyContainer>;

    template<class KeyContainer, class Compare = std::less<typename KeyContainer::value_type>>
    flat_multiset(sorted_equivalent_t, KeyContainer, Compare = Compare())
        -> flat_multiset<typename KeyContainer::value_type, Compare, KeyContainer>;

    template<class KeyContainer, class Allocator>
    flat_multiset(sorted_equivalent_t, KeyContainer, Allocator)
        -> flat_multiset<typename KeyContainer::value_type, std::less<typename KeyContainer::value_type>, KeyContainer>;

    template<class KeyContainer, class Compare, class Allocator>
    flat_multiset(sorted_equivalent_t, KeyContainer, Compare, Allocator)
        -> flat_multiset<typename KeyContainer::value_type, Compare, KeyContainer>;

    template<class InputIt, class Compare = std::less<iter_val_t<InputIt>>>
    flat_multiset(InputIt, InputIt, Compare = Compare()) -> flat_multiset<iter_val_t<InputIt>, Compare>;

    template<class InputIt, class Compare = std::less<iter_val_t<InputIt>>>
    flat_multiset(sorted_equivalent_t, InputIt, InputIt, Compare = Compare())
        -> flat_multiset<iter_val_t<InputIt>, Compare>;

    template<std::ranges::input_range R, class Compare = std::less<std::ranges::range_value_t<R>>,
        class Allocator = std::allocator<std::ranges::range_value_t<R>>>
    flat_multiset(from_range_t, R &&, Compare = Compare(),
        Allocator = Allocator()) -> flat_multiset<std::ranges::range_value_t<R>, Compare,
        std::vector<std::ranges::range_value_t<R>, alloc_rebind<Allocator, std::ranges::range_value_t<R>>>>;

    template<std::ranges::input_range R, class Allocator>
    flat_multiset(from_range_t, R &&, Allocator)
        -> flat_multiset<std::ranges::range_value_t<R>, std::less<std::ranges::range_value_t<R>>,
            std::vector<std::ranges::range_value_t<R>, alloc_rebind<Allocator, std::ranges::range_value_t<R>>>>;

    template<class Key, class Compare = std::less<Key>>
    flat_multiset(std::initializer_list<Key>, Compare = Compare()) -> flat_multiset<Key, Compare>;

    template<class Key, class Compare = std::less<Key>>
    flat_multiset(sorted_equivalent_t, std::initializer_list<Key>, Compare = Compare())
        -> flat_multiset<Key, Compare>;
} // namespace molytho::container

#endif