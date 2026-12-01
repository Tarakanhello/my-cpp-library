#ifndef COUNTING_SORT_H
#define COUNTING_SORT_H

#include <concepts>
#include <cstddef>
#include <functional>
#include <iterator>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <utility>

#include "mylib/containers/vector.h"


namespace mylib::algorithms
{
    namespace detail
    {
        template<typename T>
        concept SortableIntegral = std::integral<T> && (!std::same_as<std::remove_cv_t<T>, bool>);

        template<typename Extractor, typename Item>
        concept KeyExtractorFor = std::invocable<const Extractor&, const Item&> &&
            SortableIntegral<std::invoke_result_t<const Extractor&, const Item&>>;
    } // end namespace detail

    /**
     * @brief Sorts a range of non-negative integers defined by an iterator and a sentinel.
     *
     * Performs in O(N + K) time and O(K) auxiliary space, where N is the number of elements
     * and K is the maximum value.
     *
     * @tparam IT Forward iterator type whose value type satisfies SortableIntegral.
     * @tparam S Sentinel type for @p IT.
     *
     * @param begin Iterator to the beginning of the range (inclusive).
     * @param end Sentinel marking the end of the range (exclusive).
     * @param maxValue Optional known upper bound for element values.
     *
     * @throws std::invalid_argument If any element is negative (when auto-detecting max).
     * @throws std::out_of_range If any element is negative or exceeds @p maxValue.
     */
    template<std::forward_iterator IT, std::sentinel_for<IT> S>
        requires detail::SortableIntegral<std::iter_value_t<IT>> && std::indirectly_writable<IT, std::iter_value_t<IT>>
    void countingSort(IT begin, S end, std::optional<std::size_t> maxValue = std::nullopt)
    {
        if (begin == end)
        {
            return;
        }

        std::size_t max{ 0 };

        if (maxValue.has_value())
        {
            max = *maxValue;
        }
        else
        {
            for (IT it{ begin }; it != end; ++it)
            {
                if constexpr (std::signed_integral<std::iter_value_t<IT>>)
                {
                    if (*it < 0)
                    {
                        throw std::invalid_argument("Value in sorted range must be non-negative");
                    }
                }
                if (max < static_cast<std::size_t>(*it))
                {
                    max = static_cast<std::size_t>(*it);
                }
            }
        }

        if (max == 0 && !maxValue.has_value())
        {
            return; // Все элементы в диапазоне равны 0, сортировать нечего
        }

        mylib::Vector<std::size_t> table(max + 1, 0);

        if (maxValue.has_value())
        {
            for (IT it{ begin }; it != end; ++it)
            {
                if constexpr (std::signed_integral<std::iter_value_t<IT>>)
                {
                    if (*it < 0)
                    {
                        throw std::out_of_range("Element value cannot be negative");
                    }
                }
                if (static_cast<std::size_t>(*it) > max)
                {
                    throw std::out_of_range("Element value exceeds specified maxValue");
                }
                ++table[static_cast<std::size_t>(*it)];
            }
        }
        else
        {
            // Быстрый путь: мы уже знаем, что все элементы валидны и <= max
            for (IT it{ begin }; it != end; ++it)
            {
                ++table[static_cast<std::size_t>(*it)];
            }
        }

        for (std::size_t i{ 0 }; i <= max; ++i)
        {
            while (table[i]-- > 0)
            {
                *begin = static_cast<std::iter_value_t<IT>>(i);
                ++begin;
            }
        }
    }




    /**
     * @brief Sorts elements in a range container using the counting sort algorithm.
     */
    template<std::ranges::forward_range Container>
        requires detail::SortableIntegral<std::ranges::range_value_t<Container>>
    void countingSort(Container& container, std::optional<std::size_t> maxValue = std::nullopt)
    {
        countingSort(std::ranges::begin(container), std::ranges::end(container), maxValue);
    }



    template<std::forward_iterator IT,
             std::sentinel_for<IT> S,
             typename KeyExtractor = std::identity>
        requires std::movable<std::iter_value_t<IT>> &&
                 detail::KeyExtractorFor<KeyExtractor, std::iter_value_t<IT>>
    void KSort(IT begin,
               S end,
               const KeyExtractor& keyExtractor = {},
               std::optional<std::size_t> maxKey = std::nullopt)
    {
        if(begin == end)
        {
            return;
        }

        using ValueType = std::iter_value_t<IT>;
        using KeyType = std::invoke_result_t<const keyExtractor&, const ValueType&>;

        std::size_t max{};
        std::size_t count{};

        if(maxKey.hasValue())
        {
            max = *maxKey;
            count = static_cast<std::size_t>(std::ranges::distance(begin, end));
        }
        else
        {
            for(IT it{ begin }; it != end; ++it)
            {
                const KeyType key{ std::invoke(keyExtractor, *it)};
                if constexpr(std::signed_integral<KeyType>)
                {
                    if(key < 0)
                    {
                        throw std::invalid_argument("Extracted key must be non-negative");
                    }
                }
                if(max < static_cast<std::size_t>(key))
                {
                    max = static_cast<std::size_t>(key)
                }
                ++count;
            }
        }

        if(count <= 1 || (max == 0 && !maxKey.has_value()))
        {
            return;
        }

        mylib::Vector<std::size_t> prec(max + 2, 0);

        if(maxKey.has_value())
        {
            for(IT it{ begin }; it !- end; ++it)
            {
                const KeyType key{ std::invoke(keyExtractor, *it)};
                if constexpr(std::signed_integral<KeyType>)
                {
                    if(key < 0)
                    {
                        throw std::out_of_range("Extracted key cannot be negative");
                    }
                }
                if(static_cast<std::size_t>(key) > max)
                {
                    throw std::out_of_range("Extracted key exceeds specified maxKey");
                }
                ++prec[static_cast<std::size_t>(key) + 1];
            }
        }
        else
        {
            for(IT it{ begin }; it != end; ++it)
            {
                const KeyType key{ std::invoke(keyExtractor, *it) };
                ++prec[static_cast<std::size_t>(key) + 1];
            }
        }

        for(std::size_t i{}; i <= max; ++i)
        {
            prec[i + 1] += prec[i];
        }

        // выделяем память
        std::allocator<ValueType> alloc;
        ValueType* temp{ alloc.allocate(count) };

        for(IT it{ begin }; it != end; ++it)
        {
            const std::size_t key{static_cast<std::size_t>(std::invoke(keyExtractor, *it))};
            std::construct_at(temp + prec[key]++, std::move(*it));
        }

        IT out{ begin };
        for(std::size_t i{}; i != count; ++i, ++out)
        {
            *out = std::move(temp[i]);
        }

        std::destroy_n(temp, count);
        alloc.deallocate(temp, count);
    }
} // end namespace mylib::algorithms




#endif // COUNTING_SORT_H
