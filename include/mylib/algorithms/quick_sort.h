#ifndef QUICK_SORT_H
#define QUICK_SORT_H

#include <concepts>
#include <cstddef>
#include <iterator>
#include <limits>
#include <ranges>
#include <utility>

#include "mylib/algorithms/insertion_sort.h"
#include "mylib/containers/stack.h"
#include "mylib/core/structs.h"
#include "mylib/random/distributions.h"

namespace mylib::algorithms
{

namespace detail
{

template<typename CONTAINER>
concept NESTED_CONTAINER = std::ranges::forward_range<CONTAINER> &&
                           std::ranges::forward_range<std::ranges::range_value_t<CONTAINER>>;

template<typename T>
struct ElementTypeHelper
{
    using type = T;
};

template<std::ranges::forward_range T>
struct ElementTypeHelper<T>
{
    using type = std::ranges::range_value_t<T>;
};

template<typename T>
using ElementType = typename ElementTypeHelper<T>::type;

template<typename T>
struct DefaultElementComparatorHelper
{
    using type = mylib::comparators::DefaultComparator<ElementType<T>>;
};

template<typename INNER_CONTAINER>
    requires requires(std::ranges::range_value_t<INNER_CONTAINER> a,
                      std::ranges::range_value_t<INNER_CONTAINER> b)
    {
        { INNER_CONTAINER::traits_type::lt(a, b) } -> std::convertible_to<bool>;
    }
struct DefaultElementComparatorHelper<INNER_CONTAINER>
{
    using CharT = std::ranges::range_value_t<INNER_CONTAINER>;
    using Traits = typename INNER_CONTAINER::traits_type;

    struct type
    {
        constexpr bool operator()(CharT lhs, CharT rhs) const noexcept
        {
            return Traits::lt(lhs, rhs);
        }
    };
};

template<typename INNER_CONTAINER>
using DefaultElementComparator = typename DefaultElementComparatorHelper<INNER_CONTAINER>::type;

/**
 * @brief Provides uniform element access and size calculation for forward ranges and scalars.
 *
 * This helper functor abstracts away differences between container types,
 * allowing algorithms to retrieve an iterator at a specific index and determine
 * the size of a range or container in O(1) time for sized/random-access ranges
 * and O(N) time for general forward ranges. For non-range scalar types,
 * treats the value as a single-element sequence of size 1.
 *
 * @tparam CONTAINER A range type or scalar element type.
 */
template<typename CONTAINER>
struct DefaultAccessor
{
    using ConstIterator = std::ranges::iterator_t<const CONTAINER>;

    /**
     * @brief Advances a constant iterator by a given offset.
     *
     * @param begin Iterator to the beginning of the range.
     * @param index Zero-based offset from `begin`.
     * @return ConstIterator Iterator pointing to the element at `index`.
     */
    ConstIterator operator()(ConstIterator begin, std::size_t index) const
    {
        return std::ranges::next(begin, index);
    }

    /**
     * @brief Retrieves a constant iterator to the element at the specified index.
     *
     * @param container The source container.
     * @param index Zero-based index of the target element.
     * @return ConstIterator Iterator pointing to the element at `index`.
     */
    ConstIterator operator()(const CONTAINER& container, std::size_t index) const
    {
        return (*this)(std::ranges::begin(container), index);
    }

    /**
     * @brief Calculates the number of elements between two iterators.
     *
     * @param begin Iterator to the beginning of the range (inclusive).
     * @param end Iterator to the end of the range (exclusive).
     * @return std::size_t The distance between `begin` and `end`.
     */
    std::size_t size(ConstIterator begin, ConstIterator end) const
    {
        return static_cast<std::size_t>(std::ranges::distance(begin, end));
    }

    /**
     * @brief Returns the total number of elements in the container.
     *
     * Uses `std::ranges::size` in O(1) if `CONTAINER` models `std::ranges::sized_range`;
     * otherwise falls back to linear traversal via `std::ranges::distance`.
     *
     * @param container The container whose size is queried.
     * @return std::size_t The number of elements in `container`.
     */
    std::size_t size(const CONTAINER& container) const
    {
        if constexpr(std::ranges::sized_range<CONTAINER>)
        {
            return std::ranges::size(container);
        }
        else
        {
            return size(std::ranges::begin(container), std::ranges::end(container));
        }
    }
};


/**
 * @brief Partial specialization of DefaultAccessor for non-range scalar types.
 *
 * Treats a single scalar value as a sequence of length 1, returning its address
 * as a constant pointer iterator.
 *
 * @tparam T A non-range scalar type (e.g., `int`, `double`).
 */
template<typename T>
    requires (!std::ranges::forward_range<T>)
struct DefaultAccessor<T>
{
    using ConstIterator = const T*;

    ConstIterator operator()(const T& item, std::size_t /*index*/) const noexcept
    {
        return &item;
    }

    constexpr std::size_t size(const T& /*item*/) const noexcept
    {
        return 1;
    }
};

/**
 * @brief Compares two sequences (or scalar items) at a specific element position (depth).
 *
 * Designed for use in Multi-key Quicksort (Three-way Radix Quicksort).
 * Instead of comparing entire containers from index 0, this comparator examines
 * only the elements at the current `depth` index, safely handling sequences
 * that terminate earlier than `depth` (shorter sequences are ordered before longer ones).
 *
 * @tparam T The inner sequence type (e.g., `std::string`, `std::vector`) or scalar type.
 * @tparam COMPARATOR Binary predicate type used to compare individual elements at `depth`.
 * @tparam ACCESSOR Functor type providing indexed access and size queries for `T`.
 */
template<typename T,
         typename COMPARATOR = DefaultElementComparator<T>,
         typename ACCESSOR = DefaultAccessor<T>>
struct MultikeyQuicksortComparator
{
    using ConstIterator = typename ACCESSOR::ConstIterator;

    ACCESSOR accessor;
    COMPARATOR comp;
    std::size_t depth{ 0 };

    /**
     * @brief Constructs a depth-aware sequence comparator.
     *
     * @param theComparator Element-level comparator object.
     * @param theAccessor Accessor object used to fetch elements and sizes.
     */
    explicit MultikeyQuicksortComparator(const COMPARATOR& theComparator = {},
                                         const ACCESSOR& theAccessor = {})
        : accessor{ theAccessor }
        , comp{ theComparator }
        , depth{ 0 }
    {}

    /**
     * @brief Updates the zero-based character/element index used for comparisons.
     *
     * @param newDepth The new comparison depth.
     */
    void setDepth(std::size_t newDepth) noexcept { depth = newDepth; }

    /**
     * @brief Compares two items/sequences at the current `depth`.
     *
     * @param left The left-hand side sequence or item.
     * @param right The right-hand side sequence or item.
     * @return true If `left` is strictly less than `right` at `depth`, or if `left`
     *              has ended while `right` still has elements.
     * @return false Otherwise.
     */
    bool operator()(const T& left, const T& right) const
    {
        if(depth < accessor.size(left))
        {
            return (depth < accessor.size(right)) &&
                    comp(*accessor(left, depth), *accessor(right, depth));
        }

        return depth < accessor.size(right);
    }

    /**
     * @brief Compares two sub-ranges defined by iterator pairs at the current `depth`.
     *
     * @param leftBegin Iterator to the beginning of the left sequence.
     * @param leftEnd Iterator to the end of the left sequence.
     * @param rightBegin Iterator to the beginning of the right sequence.
     * @param rightEnd Iterator to the end of the right sequence.
     * @return true If the left range is strictly less than the right range at `depth`.
     * @return false Otherwise.
     */
    bool operator()(ConstIterator leftBegin,
                    ConstIterator leftEnd,
                    ConstIterator rightBegin,
                    ConstIterator rightEnd) const
    {
        if(depth < accessor.size(leftBegin, leftEnd))
        {
            return (depth < accessor.size(rightBegin, rightEnd)) &&
                   comp(*accessor(leftBegin, depth), *accessor(rightBegin, depth));
        }

        return depth < accessor.size(rightBegin, rightEnd);
    }
};




/**
 * @brief Selects an iterator to a pivot element using the "Median of Three" strategy.
 *
 * This function chooses three random elements within the given range,
 * determines the median among them, and returns an iterator pointing to it.
 * This helps to avoid the O(N^2) worst-case time complexity of Quicksort
 * on already sorted arrays.
 *
 * @tparam IT The forward access iterator type.
 * @tparam COMPARATOR The type of the comparison function object.
 *
 * @param begin Iterator to the beginning of the range (inclusive).
 * @param end Iterator to the end of the range (exclusive).
 * @param comp The comparator used to determine order.
 *
 * @return IT An iterator pointing to the selected pivot element.
 * @note If `begin == end`, returns `begin`.
 */
template<std::forward_iterator IT, typename COMPARATOR = comparators::DefaultComparator<std::iter_value_t<IT>>>
IT pickPivot(IT begin, IT end, const COMPARATOR& comp = COMPARATOR())
{
    if(begin == end)
    {
        return begin;
    }

    auto distance{ std::distance(begin, end) };
    auto maxIdx{ distance - 1 };

    auto i { random::GlobalRNG().inRange( std::ptrdiff_t{ 0 }, maxIdx) };
    auto j { random::GlobalRNG().inRange( std::ptrdiff_t{ 0 }, maxIdx) };
    auto k { random::GlobalRNG().inRange( std::ptrdiff_t{ 0 }, maxIdx) };


    auto it_i{  std::next(begin, i) };
    auto it_j{  std::next(begin, j) };
    auto it_k{  std::next(begin, k) };

    if(comp(*it_j, *it_i))
    {
        std::swap(it_i , it_j);
    }

    if(comp(*it_j, *it_k))
    {
        return it_j;
    }
    else if (comp(*it_i, *it_k))
    {
        return it_k;
    }

    return it_i;
}




/**
 * @brief Reorders elements in the range [begin, end) based on a unary predicate.
 *
 * This function partitions the range into two groups: elements for which the
 * predicate returns `true` are placed before the elements for which it returns `false`.
 * The relative order of elements within each group is not preserved (the algorithm is unstable).
 *
 * The implementation automatically selects the most efficient strategy based on the
 * iterator category:
 * - For bidirectional (or stronger) iterators, it uses the Hoare partition scheme.
 * - For forward iterators, it uses a Lomuto-like partition scheme.
 *
 * @tparam IT The forward iterator type. Must satisfy std::forward_iterator.
 * @tparam PREDICATE The type of the unary predicate. It must accept the value type
 *                    of the iterator and return a boolean-convertible value.
 *
 * @param begin Iterator to the beginning of the range to partition (inclusive).
 * @param end Iterator to the end of the range to partition (exclusive).
 * @param pred Unary predicate that returns `true` if the element should be placed
 *             in the first group (left side of the partition).
 *
 * @return IT An iterator pointing to the first element that does NOT satisfy the predicate.
 *            If all elements satisfy the predicate, returns `end`.
 *
 * @note Time complexity: O(N) comparisons and O(N) swaps (where N = distance(begin, end)).
 * @note Post-condition: All elements in the range [begin, return_value) satisfy `pred`.
 * @note Post-condition: All elements in the range [return_value, end) do NOT satisfy `pred`.
 * @note The predicate must not modify the elements it receives.
 */
template<std::forward_iterator IT, typename PREDICATE>
IT partition(IT begin, IT end, const PREDICATE& pred)
{
    if(begin == end)
    {
        return begin;
    }

    // Branch 1: Bidirectional iterators (std::vector, std::list, std::deque)
    // Uses the Hoare partition scheme (two pointers moving towards each other)
    if constexpr(std::bidirectional_iterator<IT>)
    {
        while(true)
        {
            while(begin != end && pred(*begin))
            {
                ++begin;
            }

            if(begin == end)
            {
                break;
            }

            --end;

            while(begin != end && !pred(*end))
            {
                --end;
            }

            if(begin == end)
            {
                break;
            }

            std::swap(*begin, *end);

            ++begin;
        }
    }
    // Branch 2: Forward-only iterators (std::forward_list)
    // Uses a Lomuto-like scheme (a boundary flag and a scanner)
    else
    {
        // `flag` points to the first element that does NOT satisfy the predicate.
        // Initialized to `end` to act as a sentinel (meaning "no such element found yet").
        IT flag{ end };

        while(begin != end)
        {
            if(pred(*begin))
            {
                if(flag != end)
                {
                    std::swap(*flag, *begin);
                    ++flag;
                }
                ++begin;
            }
            else
            {
                // If we found an element that does NOT satisfy the predicate,
                // and the flag hasn't been set yet, this is our partition point.
                if(flag == end)
                {
                    flag = begin;
                }
                ++begin;
            }

        }

        begin = flag;
    }

    return begin;
}




/**
 * @brief Performs three-way partitioning of a range around a pivot element.
 *
 * This function reorders the range [begin, end) into three distinct zones:
 * - Elements strictly less than the pivot.
 * - Elements equivalent to the pivot.
 * - Elements strictly greater than the pivot.
 *
 * The pivot is selected automatically using pickPivot (Median of Three).
 * After the call, elements equal to the pivot are in their final sorted
 * position and should be excluded from further recursive sorting.
 *
 * Internally, it performs two consecutive two-way partitions:
 * 1. Split by `value < pivot` to isolate the "less" zone.
 * 2. Split the remaining range by `value <= pivot` to isolate the "equal" zone.
 *
 * This implementation is universal: it works with any forward iterator
 * (including std::forward_list), unlike a single-pass Hoare-based scheme.
 *
 * @tparam IT The forward iterator type.
 * @tparam COMPARATOR The type of the comparison function object.
 *
 * @param begin Iterator to the beginning of the range (inclusive).
 * @param end Iterator to the end of the range (exclusive).
 * @param comp The comparator used to determine order.
 *
 * @return std::pair<IT, IT> A pair of iterators (leftBound, rightBound) such that:
 *         - [begin, leftBound)      contains elements < pivot
 *         - [leftBound, rightBound) contains elements == pivot
 *         - [rightBound, end)       contains elements > pivot
 *         If the range is empty, returns {begin, begin}.
 *
 * @note Time complexity: O(N) comparisons, where N = distance(begin, end).
 * @note The algorithm is not stable: the relative order of equal elements is not preserved.
 * @note For efficiency, the caller should only recursively sort the ranges
 *       [begin, leftBound) and [rightBound, end), skipping the "equal" zone.
 */
template<std::forward_iterator IT, typename COMPARATOR = comparators::DefaultComparator<std::iter_value_t<IT>>>
std::pair<IT, IT> partition3(IT begin, IT end, const COMPARATOR& comp = COMPARATOR())
{
    if (begin == end)
    {
        return {begin, begin};
    }

    IT leftBound{};
    IT rightBound{};

    if constexpr(std::bidirectional_iterator<IT>)
    {
        std::iter_swap(begin, pickPivot(begin, end, comp));

        auto nextBegin = std::next(begin);
        leftBound = ::mylib::algorithms::detail::partition(nextBegin, end,
                                                   [&begin, &comp](const auto& value)
                                                   {
                                                       return comp(value, *begin);
                                                   });

        if(leftBound == nextBegin)
        {
            leftBound = begin;   // нет элементов < pivot
        }
        else
        {
            leftBound = std::prev(leftBound);
            std::iter_swap(begin, leftBound);
        }

        rightBound = ::mylib::algorithms::detail::partition(leftBound, end,
                                                    [&leftBound, &comp](const auto& value)
                                                    {
                                                        return !comp(*leftBound, value);
                                                    });
    }
    else
    {
        auto pivot{ *pickPivot(begin, end, comp) };

        // [begin, leftBound) — элементы < pivot
        leftBound = ::mylib::algorithms::detail::partition(begin, end,
                                                   [&pivot, &comp](const auto& value)
                                                   {
                                                       return comp(value, pivot);
                                                   });
        // [leftBound, rightBound) — элементы == pivot
        // [rightBound, end)       — элементы > pivot
        rightBound = ::mylib::algorithms::detail::partition(leftBound, end,
                                                    [&pivot, &comp](const auto& value)
                                                    {
                                                        return !comp(pivot, value);
                                                    });

    }

    return { leftBound, rightBound };
}




/**
 * @brief Performs single-pass three-way partitioning (Dijkstra's Dutch National Flag)
 *        around a pivot element.
 *
 * Ideal for Multi-key Quicksort where large runs of equal elements (common prefixes)
 * occur at each depth, avoiding a second pass over the equal partition.
 * Falls back to two-pass `partition3` for forward-only iterators.
 *
 * @tparam IT Forward iterator type.
 * @tparam COMPARATOR Strict weak ordering comparator.
 *
 * @param begin Iterator to the beginning of the range (inclusive).
 * @param end Iterator to the end of the range (exclusive).
 * @param comp Comparator used to determine order.
 *
 * @return std::pair<IT, IT> Pair `(leftBound, rightBound)` delimiting `[leftBound, rightBound)` == pivot.
 */
template<std::forward_iterator IT,
         typename COMPARATOR = comparators::DefaultComparator<std::iter_value_t<IT>>>
std::pair<IT, IT> partition3SinglePass(IT begin, IT end, const COMPARATOR& comp = COMPARATOR())
{
    if(begin == end)
    {
        return { begin, end };
    }

    if constexpr(std::bidirectional_iterator<IT>)
    {
        std::iter_swap(begin, pickPivot(begin, end, comp));

        IT lt{ begin };
        IT i{ std::next(begin) };
        IT gt{ end };

        while(i != gt)
        {
            if(comp(*i, *lt))
            {
                std::iter_swap(lt, i);
                ++lt;
                ++i;
            }
            else if(comp(*lt, *i))
            {
                --gt;
                std::iter_swap(i, gt);
            }
            else
            {
                ++i;
            }
        }

        return{ lt, gt };
    }
    else
    {
        return partition3(begin, end, comp);
    }
}


template <typename IT>
struct SortTask
{
    IT left{};
    IT right{};
    std::size_t depth{ 0 };

    constexpr SortTask() noexcept = default;
    constexpr SortTask(IT l, IT r, std::size_t d) noexcept
        : left{ l }, right{ r }, depth{ d } {}
};
} // end namespace detail




/**
 * @brief Sorts a range in-place using the Quicksort algorithm with three-way partitioning.
 *
 * The implementation is optimized for different iterator categories:
 * - For random access iterators, it uses an iterative loop with tail-call elimination,
 *   switching to insertion sort for ranges smaller than 16 elements.
 * - For bidirectional iterators (e.g., std::list), it recursively partitions and
 *   recurses into the smaller side, guaranteeing O(log N) stack depth.
 *
 * The three-way detail::partition (see detail::partition3) ensures that elements equal to the pivot
 * are placed in their final position and excluded from further recursion. This
 * prevents O(N^2) degradation on inputs with many duplicate keys.
 *
 * @tparam IT The bidirectional iterator type.
 * @tparam COMPARATOR The type of the comparison function object.
 *
 * @param begin Iterator to the beginning of the range (inclusive).
 * @param end Iterator to the end of the range (exclusive).
 * @param comp The comparator used to determine order.
 *
 * @note Average time complexity: O(N log N).
 * @note Worst-case time complexity: O(N^2) (mitigated by random pivot selection).
 * @note The algorithm is not stable.
 * @note Stack depth is O(log N) thanks to tail-call elimination.
 */
template<std::bidirectional_iterator IT, typename COMPARATOR = comparators::DefaultComparator<std::iter_value_t<IT>>>
void quickSort(IT begin, IT end, const COMPARATOR& comp = COMPARATOR())
{
    if(begin == end)
    {
        return;
    }

    while(true)
    {
        if constexpr(std::random_access_iterator<IT>)
        {
            if(std::distance(begin, end) < 17)
            {
                break;
            }
        }
        else
        {
            if(begin == end)
            {
                break;
            }
        }

        auto [leftBorder, rightBorder] { detail::partition3(begin, end, comp) };

        auto leftSize { std::distance(begin, leftBorder) };
        auto rightSize{ std::distance(rightBorder, end ) };

        if(leftSize < rightSize)
        {
            quickSort(begin, leftBorder, comp);
            begin = rightBorder;
        }
        else
        {
            quickSort(rightBorder, end, comp);
            end = leftBorder;
        }
    }

    if constexpr(std::random_access_iterator<IT>)
    {
        insertSort(begin, end, comp);
    }
}




/**
 * @brief Sorts a range of sequences or scalar elements using iterative Multi-key Quicksort.
 *
 * Partitions elements into three groups (less than, equal to, and greater than the pivot)
 * based on the element at the current `depth`, advancing to `depth + 1` only for the equal
 * partition. Uses an explicit stack instead of recursion to avoid stack overflow on inputs
 * with long common prefixes. For flat bidirectional ranges of scalars, automatically
 * delegates to `quickSort`.
 *
 * @tparam IT A forward iterator type.
 * @tparam S Sentinel type compatible with `IT`.
 * @tparam InnerType Value type pointed to by `IT`.
 * @tparam ElemType Underlying element type (for sequences) or `InnerType` (for scalars).
 * @tparam COMPARATOR Strict weak ordering comparator for `ElemType`.
 *
 * @param begin Iterator to the beginning of the range (inclusive).
 * @param end Sentinel/iterator marking the end of the range (exclusive).
 * @param comp Comparator used to order individual elements.
 * @param maxDepth Maximum prefix depth to sort up to (defaults to unlimited).
 *
 * @note Average time complexity is O(N log^2 N) or O(N log N + LCP), avoiding repeated
 *       comparisons of shared prefixes. Not a stable sort.
 */
template<std::forward_iterator IT, std::sentinel_for<IT> S,
         typename InnerType = std::iter_value_t<IT>,
         typename ElemType = detail::ElementType<InnerType>,
         std::strict_weak_order<ElemType, ElemType> COMPARATOR = detail::DefaultElementComparator
            <InnerType>>
void multikeyQuicksort(IT begin, S end,
                       const COMPARATOR& comp = {},
                       std::size_t maxDepth = std::numeric_limits<std::size_t>::max())
{
    if(begin == end || std::next(begin) == end || maxDepth == 0)
    {
        return;
    }


    IT endIt{ [begin, end]() -> IT {
        if constexpr(std::same_as<IT, S>)
        {
            return end;
        }
        else
        {
            return std::ranges::next(begin, end);
        }
    }() };

    if constexpr(!std::ranges::forward_range<InnerType> && std::bidirectional_iterator<IT>)
    {
        quickSort(begin, endIt, comp);
        return;
    }

    detail::MultikeyQuicksortComparator<InnerType,
                COMPARATOR,
                detail::DefaultAccessor<InnerType>> comparator{ comp };

    mylib::Stack<detail::SortTask<IT>> stack;
    stack.push(begin, endIt, 0);
    while(stack)
    {
        auto [left, right, currentDepth]{ stack.top() };
        stack.pop();

        if(left != right &&
           std::next(left) != right && currentDepth < maxDepth)
        {
            comparator.setDepth(currentDepth);

            auto [leftBound, rightBound]{ detail::partition3SinglePass(left, right, comparator) };

            //left side
            if(left != leftBound && std::next(left) != leftBound)
            {
                stack.push(left, leftBound, currentDepth);
            }

            //right side
            if(rightBound != right && std::next(rightBound) != right)
            {
                stack.push(rightBound, right, currentDepth);
            }

            //middle part
            if(leftBound != rightBound &&
               std::next(leftBound) != rightBound &&
               currentDepth < comparator.accessor.size(*leftBound))
            {
                stack.push(leftBound, rightBound, currentDepth + 1);
            }
        }
    }
}




/**
 * @brief Sorts a sub-range of a container in-place using Multi-key Quicksort.
 *
 * @tparam CONTAINER A forward range of sequences (e.g., `std::vector<std::string>`) or scalars.
 * @tparam InnerType Value type of `CONTAINER`.
 * @tparam ElemType Underlying element type (for sequences) or `InnerType` (for scalars).
 * @tparam COMPARATOR Strict weak ordering comparator for `ElemType`.
 *
 * @param container The container to be partially sorted in-place.
 * @param left Zero-based starting index of the sub-range (inclusive).
 * @param right Zero-based ending index of the sub-range (inclusive).
 * @param comp Comparator used to order individual elements.
 * @param maxDepth Maximum prefix depth to sort up to (defaults to unlimited).
 *
 * @note Does nothing if `left >= right`. Indices are safely clamped to container bounds.
 */
template<std::ranges::forward_range CONTAINER,
         typename InnerType = std::ranges::range_value_t<CONTAINER>,
         typename ElemType = detail::ElementType<InnerType>,
         std::strict_weak_order<ElemType, ElemType> COMPARATOR =
            detail::DefaultElementComparator<InnerType>>
void multikeyQuicksort(CONTAINER& container,
                       std::size_t left,
                       std::size_t right,
                       const COMPARATOR& comp = {},
                       std::size_t maxDepth = std::numeric_limits<std::size_t>::max())
{
    if(left >= right)
    {
        return;
    }

    auto first{ std::ranges::begin(container) };
    auto last{ std::ranges::end(container) };

    auto begin{ std::ranges::next(first, left, last) };
    auto end  { std::ranges::next(begin, right - left + 1, last) };

    multikeyQuicksort(begin, end, comp, maxDepth);
}




/**
 * @brief Sorts an entire container in-place using Multi-key Quicksort.
 *
 * @tparam CONTAINER A forward range of sequences (e.g., `std::vector<std::string>`) or scalars.
 * @tparam InnerType Value type of `CONTAINER`.
 * @tparam ElemType Underlying element type (for sequences) or `InnerType` (for scalars).
 * @tparam COMPARATOR Strict weak ordering comparator for `ElemType`.
 *
 * @param container The container to sort.
 * @param comp Comparator used to order individual elements.
 * @param maxDepth Maximum prefix depth to sort up to (defaults to unlimited).
 */
template<std::ranges::forward_range CONTAINER,
         typename InnerType = std::ranges::range_value_t<CONTAINER>,
         typename ElemType = detail::ElementType<InnerType>,
         std::strict_weak_order<ElemType, ElemType> COMPARATOR =
            detail::DefaultElementComparator<InnerType>>
void multikeyQuicksort(CONTAINER& container,
                       const COMPARATOR& comp = {},
                       std::size_t maxDepth = std::numeric_limits<std::size_t>::max())
{
    multikeyQuicksort(std::ranges::begin(container), std::ranges::end(container), comp, maxDepth);
}

} // end namespace

#endif // QUICK_SORT_H
