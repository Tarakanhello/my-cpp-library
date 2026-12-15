#ifndef PERMUTATION_SORT_H
#define PERMUTATION_SORT_H

#include <cstddef>
#include <utility>

template <typename T>
void permutationSort(T* a, std::size_t* permutation, std::size_t n)
{
    for(std::size_t i{}; i < n; ++i)
    {
        if(permutation[i] != i)
        {
            T temp{ a[i] };
            std::size_t to{ i };
            do
            {
                a[to] = a[permutation[to]];
                std::swap(permutation[to], to);
            }
            while(permutation[to] != i);

            a[to] = temp;
            permutation[to] = to;
        }
    }
}

#endif // PERMUTATION_SORT_H
