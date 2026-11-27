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

} // end namespace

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

    mergeSortHelper(begin, end, storage.begin(), storage.end(), comp);
}



template<std::ranges::range Container,
         typename COMPARATOR = mylib::comparators::DefaultComparator<std::ranges::range_value_t<Container>>>
void mergeSort(Container& vec, const COMPARATOR& comp = COMPARATOR())
{
    mergeSort(vec.begin(), vec.end(), comp);
}


} // end namespace mylib::algorithms


#endif // MERGE_SORT_H
