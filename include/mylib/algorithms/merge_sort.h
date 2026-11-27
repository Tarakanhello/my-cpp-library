#ifndef MERGE_SORT_H
#define MERGE_SORT_H

#include <cstddef>
#include <iterator>
#include <ranges>
#include <utility>

#include "mylib/algorithms/insertion_sort.h"
#include "mylib/core/structs.h"
#include "mylib/containers/vector.h"



namespace mylib::algorithms
{

namespace detail
{

/**
 * @brief Merges two consecutive sorted subranges into a destination range.
 *
 * This function takes two adjacent sorted subranges `[begin, middle)` and `[middle, end)`
 * from a source buffer and merges them in sorted order into the destination range
 * starting at `vec` using move semantics.
 *
 * Stability is preserved: if elements in both subranges are equivalent, the element
 * from the left subrange `[begin, middle)` is moved first.
 *
 * @tparam ITv The iterator type of the destination range.
 * @tparam ITs The iterator type of the source subranges.
 * @tparam COMPARATOR The type of the comparison function object.
 *
 * @param vec Iterator to the beginning of the destination range.
 * @param begin Iterator to the beginning of the first sorted subrange (inclusive).
 * @param middle Iterator to the boundary between the two subranges (exclusive for left, inclusive for right).
 * @param end Iterator to the end of the second sorted subrange (exclusive).
 * @param comp The comparator used to determine order.
 *
 * @note Time complexity: O(N) comparisons and moves, where N = distance(begin, end).
 * @note Pre-condition: Both `[begin, middle)` and `[middle, end)` must be sorted according to `comp`.
 * @note Pre-condition: The destination range starting at `vec` must not overlap with `[begin, end)`
 *                      and must have capacity for at least `distance(begin, end)` elements.
 */
template<typename ITv, typename ITs, typename COMPARATOR>
void merge(ITv vec, ITs begin, ITs middle, ITs end, const COMPARATOR& comp)
{
    ITs stopMiddle{ middle };
    while(begin != stopMiddle || middle != end)
    {
        bool useRight{ (begin == stopMiddle) || ((middle != end) &&
                                            (comp(*middle, *begin))) };
        if(useRight)
        {
            *vec = std::move(*middle);
            ++middle;
        }
        else
        {
            *vec = std::move(*begin);
            ++begin;
        }
        ++vec;
    }
}



/**
 * @brief Recursive helper function implementing ping-pong hybrid Merge Sort.
 *
 * Divides the range recursively into halves until the subrange size falls below or equals
 * a threshold (16 elements), at which point it switches to Insertion Sort.
 * On each recursion level, the roles of the primary range and auxiliary storage buffer
 * are swapped to avoid redundant copy-back steps after merging.
 *
 * @tparam ITv The iterator type of the target range for the current recursion level.
 * @tparam ITs The iterator type of the source/auxiliary range for the current recursion level.
 * @tparam COMPARATOR The type of the comparison function object.
 *
 * @param vectorBegin Iterator to the beginning of the target range (inclusive).
 * @param vectorEnd Iterator to the end of the target range (exclusive).
 * @param storageBegin Iterator to the beginning of the auxiliary range (inclusive).
 * @param storageEnd Iterator to the end of the auxiliary range (exclusive).
 * @param comp The comparator used to determine order.
 *
 * @note Pre-condition: `[vectorBegin, vectorEnd)` and `[storageBegin, storageEnd)` must initially
 *                      contain identical elements and have the exact same length.
 */
template<typename ITv, typename ITs, typename COMPARATOR>
void mergeSortHelper(ITv vectorBegin, ITv vectorEnd, ITs storageBegin, ITs storageEnd, const COMPARATOR& comp)
{
    auto size{ std::distance(storageBegin, storageEnd) };
    if(size > 16)
    {
        ITs storageMiddle{ std::next(storageBegin, size / 2) };
        ITv vectorMiddle{ std::next(vectorBegin, size / 2) };
        mergeSortHelper(storageBegin, storageMiddle, vectorBegin, vectorMiddle, comp );
        mergeSortHelper(storageMiddle, storageEnd, vectorMiddle, vectorEnd, comp);
        merge(vectorBegin, storageBegin, storageMiddle, storageEnd, comp);
    }
    else
    {
        mylib::algorithms::insertSort(vectorBegin, vectorEnd, comp);
    }
}

} // end namespace detail


/**
 * @brief Sorts the elements in the range [begin, end) into ascending order using Merge Sort.
 *
 * This function implements a hybrid, stable Merge Sort algorithm. It allocates a single
 * auxiliary buffer upfront and alternates between the input range and the buffer during
 * recursion (ping-pong buffering) to minimize memory allocations and data movement.
 * Small partitions (<= 16 elements) are sorted using Insertion Sort.
 *
 * @tparam IT The bidirectional iterator type. Must satisfy `std::bidirectional_iterator`.
 * @tparam COMPARATOR The type of the comparison function object. Defaults to `DefaultComparator`.
 *
 * @param begin Iterator to the beginning of the range to sort (inclusive).
 * @param end Iterator to the end of the range to sort (exclusive).
 * @param comp Comparison function object which returns `true` if the first argument
 *             is ordered before the second.
 *
 * @note Time complexity: O(N log N) comparisons in worst, average, and best cases,
 *       where N = distance(begin, end).
 * @note Space complexity: O(N) auxiliary memory allocated once for the temporary buffer.
 * @note Stability: Preserves the relative order of equivalent elements (assuming `comp`
 *       defines a strict weak ordering).
 */
template<std::bidirectional_iterator IT,
         typename COMPARATOR = mylib::comparators::DefaultComparator<std::iter_value_t<IT>>>
void mergeSort(IT begin, IT end, const COMPARATOR& comp = COMPARATOR())
{
    IT it{ begin };

    if(it == end || ++it == end)
    {
        return;
    }

    mylib::Vector storage(begin, end);

    detail::mergeSortHelper(begin, end, storage.begin(), storage.end(), comp);
}




/**
 * @brief Sorts all elements in a given range/container using Merge Sort.
 *
 * Convenience overload that extracts `begin()` and `end()` from the container
 * and delegates sorting to the iterator-based `mergeSort`.
 *
 * @tparam Container The container or range type. Must satisfy `std::ranges::range`.
 * @tparam COMPARATOR The type of the comparison function object. Defaults to `DefaultComparator`.
 *
 * @param vec Reference to the container to be sorted in-place.
 * @param comp Comparison function object which returns `true` if the first argument
 *             is ordered before the second.
 *
 * @note Time complexity: O(N log N), where N is the number of elements in `vec`.
 * @note Space complexity: O(N) auxiliary memory.
 * @note Stability: Stable sort.
 */
template<std::ranges::range Container,
         typename COMPARATOR = mylib::comparators::DefaultComparator<std::ranges::range_value_t<Container>>>
void mergeSort(Container& vec, const COMPARATOR& comp = COMPARATOR())
{
    mergeSort(vec.begin(), vec.end(), comp);
}


} // end namespace mylib::algorithms


#endif // MERGE_SORT_H
