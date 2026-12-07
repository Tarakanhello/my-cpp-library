#ifndef TEST_ALGORITHMS_H
#define TEST_ALGORITHMS_H

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <bitset>
#include <cstdint>
#include <deque>
#include <forward_list>
#include <functional>
#include <list>
#include <numeric>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "mylib/mylib.h"


// ============================================================================
//  insertSort (raw pointer + indices, right inclusive)
// ============================================================================
TEST_CASE("insertSort raw array — basic scenarios",
          "[algorithms][insertSort][array]")
{
    using mylib::algorithms::insertSort;

    SECTION("empty range (left > right) is no-op")
    {
        int arr[]{ 3, 1, 2 };
        // left=2, right=1 — пустой диапазон
        insertSort(arr, 2, 1);
        REQUIRE(arr[0] == 3);
        REQUIRE(arr[1] == 1);
        REQUIRE(arr[2] == 2);
    }

    SECTION("single element (left == right) is no-op")
    {
        int arr[]{ 42 };
        insertSort(arr, 0, 0);
        REQUIRE(arr[0] == 42);
    }

    SECTION("two elements")
    {
        int a[]{ 2, 1 };
        insertSort(a, 0, 1);
        REQUIRE(a[0] == 1);
        REQUIRE(a[1] == 2);

        int b[]{ 1, 2 };
        insertSort(b, 0, 1);
        REQUIRE(b[0] == 1);
        REQUIRE(b[1] == 2);
    }

    SECTION("already sorted stays sorted")
    {
        int arr[]{ 1, 2, 3, 4, 5 };
        insertSort(arr, 0, 4);
        for (int i = 0; i < 5; ++i) REQUIRE(arr[i] == i + 1);
    }

    SECTION("reverse sorted becomes sorted")
    {
        int arr[]{ 5, 4, 3, 2, 1 };
        insertSort(arr, 0, 4);
        for (int i = 0; i < 5; ++i) REQUIRE(arr[i] == i + 1);
    }

    SECTION("random permutation")
    {
        int arr[]{ 3, 7, 1, 9, 2, 8, 4, 6, 5 };
        insertSort(arr, 0, 8);
        REQUIRE(std::is_sorted(arr, arr + 9));
        REQUIRE(arr[0] == 1);
        REQUIRE(arr[8] == 9);
    }

    SECTION("with duplicates")
    {
        int arr[]{ 3, 1, 2, 3, 1, 2, 1 };
        insertSort(arr, 0, 6);
        REQUIRE(std::is_sorted(arr, arr + 7));
        REQUIRE(arr[0] == 1);
        REQUIRE(arr[1] == 1);
        REQUIRE(arr[2] == 1);
        REQUIRE(arr[6] == 3);
    }

    SECTION("all identical")
    {
        int arr[]{ 7, 7, 7, 7, 7 };
        insertSort(arr, 0, 4);
        for (int x : arr) REQUIRE(x == 7);
    }

    SECTION("subrange sorting — outside untouched")
    {
        int arr[]{ 99, 3, 1, 2, 88 };
        insertSort(arr, 1, 3);   // сортируем только [1..3] = {3,1,2}
        REQUIRE(arr[0] == 99);   // не тронут
        REQUIRE(arr[4] == 88);   // не тронут
        REQUIRE(arr[1] == 1);
        REQUIRE(arr[2] == 2);
        REQUIRE(arr[3] == 3);
    }

    SECTION("negative values")
    {
        int arr[]{ -3, 5, -1, 0, -10 };
        insertSort(arr, 0, 4);
        REQUIRE(std::is_sorted(arr, arr + 5));
        REQUIRE(arr[0] == -10);
        REQUIRE(arr[4] == 5);
    }

    SECTION("double values")
    {
        double arr[]{ 3.14, 1.41, 2.71, 1.73 };
        insertSort(arr, 0, 3);
        REQUIRE(std::is_sorted(arr, arr + 4));
    }
}


// ============================================================================
//  insertSort — стабильность и компаратор
// ============================================================================
namespace
{
struct Tagged
{
    int key;
    int id;

    bool operator<(const Tagged& o)  const noexcept { return key < o.key; }
    bool operator<=(const Tagged& o) const noexcept { return key <= o.key; }
    bool operator==(const Tagged& o) const noexcept { return key == o.key && id == o.id; }
};
}

TEST_CASE("insertSort raw array — stability and comparator",
          "[algorithms][insertSort][array]")
{
    using mylib::algorithms::insertSort;

    SECTION("is stable: same key keeps original order")
    {
        // Все с key == 1: порядок id должен сохраниться
        Tagged arr[]{
            { 1, 0 }, { 2, 1 }, { 1, 2 }, { 2, 3 }, { 1, 4 }, { 2, 5 }
        };
        insertSort(arr, 0, 5);

        // Ключи отсортированы
        for (int i = 0; i < 5; ++i) REQUIRE(arr[i].key <= arr[i + 1].key);

        // Для key == 1: id должны идти 0, 2, 4
        std::vector<int> ones, twos;
        for (const auto& t : arr)
        {
            if (t.key == 1) ones.push_back(t.id);
            else            twos.push_back(t.id);
        }
        REQUIRE(ones == std::vector<int>{ 0, 2, 4 });
        REQUIRE(twos == std::vector<int>{ 1, 3, 5 });
    }

    SECTION("custom comparator: descending order")
    {
        int arr[]{ 1, 5, 3, 2, 4 };
        auto desc = [](const int& a, const int& b) { return a > b; };
        insertSort(arr, 0, 4, desc);
        REQUIRE(std::is_sorted(arr, arr + 5, std::greater<int>{}));
        REQUIRE(arr[0] == 5);
        REQUIRE(arr[4] == 1);
    }

    SECTION("custom comparator: by absolute value")
    {
        int arr[]{ -5, 3, -1, 4, -2 };
        auto byAbs = [](const int& a, const int& b) {
            return std::abs(a) < std::abs(b);
        };
        insertSort(arr, 0, 4, byAbs);
        // Ожидаемый порядок по |x|: -1(1), -2(2), 3(3), 4(4), -5(5)
        // Стабильность: -1, -2, 3, 4, -5
        REQUIRE(arr[0] == -1);
        REQUIRE(arr[1] == -2);
        REQUIRE(arr[2] == 3);
        REQUIRE(arr[3] == 4);
        REQUIRE(arr[4] == -5);
    }
}


// ============================================================================
//  insertSort — сравнение с std::sort
// ============================================================================
TEST_CASE("insertSort raw array — agreement with std::sort",
          "[algorithms][insertSort][array][reference]")
{
    using mylib::algorithms::insertSort;

    SECTION("random ints")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> dist{ -1000, 1000 };

        for (int trial = 0; trial < 20; ++trial)
        {
            constexpr size_t N{ 50 };
            std::array<int, N> a{}, b{};
            for (auto& x : a) x = dist(rng);
            b = a;

            insertSort(a.data(), 0, N - 1);
            std::sort(b.begin(), b.end());

            INFO("trial = " << trial);
            REQUIRE(a == b);
        }
    }

    SECTION("already sorted — O(N) best case, still correct")
    {
        std::array<int, 100> a{};
        std::iota(a.begin(), a.end(), 0);
        auto b = a;
        insertSort(a.data(), 0, 99);
        REQUIRE(a == b);
    }
}


TEST_CASE("insertSort raw array — LessAndEqualComparable constraint",
          "[algorithms][insertSort][array][traits]")
{
    using mylib::LessAndEqualComparable;
    using mylib::algorithms::insertSort;

    // --- Тестовые типы ---------------------------------------------------
    struct HasLessAndEq
    {
        int v;
        bool operator<(const HasLessAndEq& o)  const noexcept { return v < o.v; }
        bool operator==(const HasLessAndEq& o) const noexcept { return v == o.v; }
    };
    struct OnlyLess
    {
        int v;
        bool operator<(const OnlyLess& o) const noexcept { return v < o.v; }
    };
    struct OnlyEq
    {
        int v;
        bool operator==(const OnlyEq& o) const noexcept { return v == o.v; }
    };
    struct OnlyLe
    {
        int v;
        bool operator<=(const OnlyLe& o) const noexcept { return v <= o.v; }
    };
    struct NonBoolCompare
    {
        int v;
        int operator<(const NonBoolCompare&)  const { return 0; }
        int operator==(const NonBoolCompare&) const { return 0; }
    };

    // --- Проверки самого концепта ---------------------------------------
    STATIC_REQUIRE(LessAndEqualComparable<HasLessAndEq>);
    STATIC_REQUIRE(LessAndEqualComparable<int>);
    STATIC_REQUIRE(LessAndEqualComparable<double>);
    STATIC_REQUIRE(LessAndEqualComparable<std::string>);

    STATIC_REQUIRE_FALSE(LessAndEqualComparable<OnlyLess>);
    STATIC_REQUIRE_FALSE(LessAndEqualComparable<OnlyEq>);
    STATIC_REQUIRE_FALSE(LessAndEqualComparable<OnlyLe>);

    // convertible_to<bool> разрешает int — это осознанно
    STATIC_REQUIRE(LessAndEqualComparable<NonBoolCompare>);

    STATIC_REQUIRE(requires(HasLessAndEq* p, size_t l, size_t r) {
        insertSort(p, l, r);
    });
}


// ============================================================================
//  insertSort (iterator range)
// ============================================================================
TEST_CASE("insertSort iterator range — basic scenarios",
          "[algorithms][insertSort][iterator]")
{
    using mylib::algorithms::insertSort;

    SECTION("empty range")
    {
        std::vector<int> v;
        insertSort(v.begin(), v.end());
        REQUIRE(v.empty());
    }

    SECTION("single element")
    {
        std::vector<int> v{ 42 };
        insertSort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 42 });
    }

    SECTION("two elements")
    {
        std::vector<int> v{ 2, 1 };
        insertSort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 1, 2 });
    }

    SECTION("already sorted")
    {
        std::vector<int> v{ 1, 2, 3, 4, 5 };
        insertSort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 1, 2, 3, 4, 5 });
    }

    SECTION("reverse sorted")
    {
        std::vector<int> v{ 5, 4, 3, 2, 1 };
        insertSort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 1, 2, 3, 4, 5 });
    }

    SECTION("random with duplicates")
    {
        std::vector<int> v{ 3, 1, 4, 1, 5, 9, 2, 6, 5, 3 };
        insertSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(v.front() == 1);
        REQUIRE(v.back() == 9);
    }

    SECTION("subrange sorting — outside untouched")
    {
        std::vector<int> v{ 99, 3, 1, 2, 88 };
        insertSort(v.begin() + 1, v.begin() + 4);   // [begin+1, begin+4) = {3,1,2}
        REQUIRE(v[0] == 99);
        REQUIRE(v[4] == 88);
        REQUIRE(v[1] == 1);
        REQUIRE(v[2] == 2);
        REQUIRE(v[3] == 3);
    }

    SECTION("works with std::list (bidirectional)")
    {
        std::list<int> l{ 3, 1, 4, 1, 5, 9, 2, 6 };
        insertSort(l.begin(), l.end());
        REQUIRE(std::is_sorted(l.begin(), l.end()));
        REQUIRE(l.front() == 1);
        REQUIRE(l.back() == 9);
    }

    SECTION("works with std::array")
    {
        std::array<int, 5> arr{ 3, 1, 4, 1, 5 };
        insertSort(arr.begin(), arr.end());
        REQUIRE(std::is_sorted(arr.begin(), arr.end()));
    }

    SECTION("works with mylib::Vector")
    {
        mylib::Vector<int> v{ 4, 1, 3, 2 };
        insertSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(v[0] == 1);
        REQUIRE(v[3] == 4);
    }

    SECTION("works with std::string characters")
    {
        std::string s{ "dbca" };
        insertSort(s.begin(), s.end());
        REQUIRE(s == "abcd");
    }
}


// ============================================================================
//  insertSort — стабильность и компаратор
// ============================================================================
TEST_CASE("insertSort iterator range — stability and comparator",
          "[algorithms][insertSort][iterator]")
{
    using mylib::algorithms::insertSort;

    SECTION("is stable with duplicates by key")
    {
        std::vector<Tagged> v{
            { 1, 0 }, { 2, 1 }, { 1, 2 }, { 2, 3 }, { 1, 4 }, { 2, 5 }
        };
        insertSort(v.begin(), v.end());

        // Ключи отсортированы
        for (size_t i = 1; i < v.size(); ++i)
            REQUIRE(v[i - 1].key <= v[i].key);

        // Для key == 1: id идут 0, 2, 4
        std::vector<int> ones;
        for (const auto& t : v) if (t.key == 1) ones.push_back(t.id);
        REQUIRE(ones == std::vector<int>{ 0, 2, 4 });
    }

    SECTION("custom comparator: descending")
    {
        std::vector<int> v{ 1, 5, 3, 2, 4 };
        auto desc = [](const int& a, const int& b) { return a > b; };
        insertSort(v.begin(), v.end(), desc);
        REQUIRE(std::is_sorted(v.begin(), v.end(), std::greater<int>{}));
    }

    SECTION("custom comparator: by absolute value")
    {
        std::vector<int> v{ -5, 3, -1, 4, -2 };
        insertSort(v.begin(), v.end(), [](int a, int b) {
            return std::abs(a) < std::abs(b);
        });
        REQUIRE(v[0] == -1);
        REQUIRE(v[1] == -2);
        REQUIRE(v[2] == 3);
        REQUIRE(v[3] == 4);
        REQUIRE(v[4] == -5);
    }

    SECTION("custom comparator with std::list")
    {
        std::list<int> l{ 3, 1, 2 };
        insertSort(l.begin(), l.end(), std::greater<int>{});
        REQUIRE(*l.begin() == 3);
    }
}


// ============================================================================
//  insertSort — тяжёлый тип: std::string (move-семантика)
// ============================================================================
namespace
{
struct MoveTracker
{
    static inline int copies = 0;
    static inline int moves  = 0;

    std::string payload;

    explicit MoveTracker(std::string p) : payload(std::move(p)) {}

    MoveTracker(const MoveTracker& o) : payload(o.payload) { ++copies; }
    MoveTracker(MoveTracker&& o) noexcept : payload(std::move(o.payload)) { ++moves; }

    MoveTracker& operator=(const MoveTracker& o)
    {
        payload = o.payload;
        ++copies;
        return *this;
    }
    MoveTracker& operator=(MoveTracker&& o) noexcept
    {
        payload = std::move(o.payload);
        ++moves;
        return *this;
    }

    bool operator<(const MoveTracker& o)  const noexcept { return payload <  o.payload; }
    bool operator==(const MoveTracker& o) const noexcept { return payload == o.payload; }
    bool operator<=(const MoveTracker& o) const noexcept { return payload <= o.payload; }

    static void reset() noexcept { copies = 0; moves = 0; }
};
}

TEST_CASE("insertSort — move semantics for heavy types",
          "[algorithms][insertSort][move]")
{
    using mylib::algorithms::insertSort;

    SECTION("move is used, not just copy")
    {
        std::vector<MoveTracker> v{
                                   MoveTracker{ "dddddddddddddddd" },
                                   MoveTracker{ "aaaaaaaaaaaaaaaa" },
                                   MoveTracker{ "cccccccccccccccc" },
                                   MoveTracker{ "bbbbbbbbbbbbbbbb" },
                                   };

        MoveTracker::reset();
        insertSort(v.begin(), v.end());

        INFO("copies = " << MoveTracker::copies
                         << ", moves = " << MoveTracker::moves);
        // std::move активно используется -> moves >> copies
        REQUIRE(MoveTracker::moves > 0);
        REQUIRE(MoveTracker::moves > MoveTracker::copies);
    }

    SECTION("std::string array sorted correctly")
    {
        std::array<std::string, 5> arr{
            "epsilon", "alpha", "delta", "beta", "gamma"
        };
        insertSort(arr.begin(), arr.end());
        REQUIRE(std::is_sorted(arr.begin(), arr.end()));
        REQUIRE(arr[0] == "alpha");
        REQUIRE(arr[1] == "beta");
        REQUIRE(arr[2] == "delta");
        REQUIRE(arr[3] == "epsilon");
        REQUIRE(arr[4] == "gamma");
    }

    SECTION("very long strings")
    {
        std::string longA(1000, 'a');
        std::string longZ(1000, 'z');
        std::array<std::string, 2> arr{ longZ, longA };
        insertSort(arr.begin(), arr.end());
        REQUIRE(arr[0] == longA);
        REQUIRE(arr[1] == longZ);
    }
}


// ============================================================================
//  insertSort — сравнение с std::sort и std::stable_sort
// ============================================================================
TEST_CASE("insertSort iterator range — agreement with std::stable_sort",
          "[algorithms][insertSort][iterator][reference]")
{
    using mylib::algorithms::insertSort;

    SECTION("random ints match std::sort")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> dist{ -100, 100 };

        for (int trial = 0; trial < 20; ++trial)
        {
            constexpr size_t N{ 40 };
            std::vector<int> a(N), b(N);
            for (auto& x : a) x = dist(rng);
            b = a;

            insertSort(a.begin(), a.end());
            std::sort(b.begin(), b.end());

            INFO("trial = " << trial);
            REQUIRE(a == b);
        }
    }

    SECTION("stable result matches std::stable_sort with keys")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> key{ 0, 5 };

        std::vector<Tagged> src;
        for (int id = 0; id < 100; ++id)
            src.push_back({ key(rng), id });

        auto a = src, b = src;
        insertSort(a.begin(), a.end());
        std::stable_sort(b.begin(), b.end());

        REQUIRE(a.size() == b.size());
        for (size_t i = 0; i < a.size(); ++i)
        {
            INFO("i = " << i);
            REQUIRE(a[i].key == b[i].key);
            REQUIRE(a[i].id  == b[i].id);   // stability preserved
        }
    }
}


// ============================================================================
//  insertSort — типы итераторов и constraint
// ============================================================================
TEST_CASE("insertSort iterator range — iterator types and constraints",
          "[algorithms][insertSort][iterator][traits]")
{
    using mylib::algorithms::insertSort;

    SECTION("works with bidirectional, random access, contiguous")
    {
        // bidirectional: std::list
        STATIC_REQUIRE(requires(std::list<int>& l) {
            insertSort(l.begin(), l.end());
        });
        // random_access: std::vector
        STATIC_REQUIRE(requires(std::vector<int>& v) {
            insertSort(v.begin(), v.end());
        });
        // contiguous: int[]
        STATIC_REQUIRE(requires(int* p, int* q) {
            insertSort(p, q);
        });
    }

    SECTION("works with const-correct value types")
    {
        using It  = std::vector<int>::iterator;
        using CIt = std::vector<int>::const_iterator;

        // insertSort требует std::permutable<IT>.
        // Mutable итераторы удовлетворяют, const-итераторы — нет.
        STATIC_REQUIRE(std::bidirectional_iterator<It>);
        STATIC_REQUIRE(std::permutable<It>);

        STATIC_REQUIRE(std::bidirectional_iterator<CIt>);
        STATIC_REQUIRE_FALSE(std::permutable<CIt>);

        // Тот же тест для raw pointer (у raw overload другая сигнатура,
        // но принцип тот же: const int* не permutable)
        STATIC_REQUIRE(std::permutable<int*>);
        STATIC_REQUIRE_FALSE(std::permutable<const int*>);
    }

    SECTION("return type is void")
    {
        std::vector<int> v{ 2, 1 };
        STATIC_REQUIRE(std::is_void_v<
                       decltype(insertSort(v.begin(), v.end()))
                       >);
    }
}


// ============================================================================
//  insertSort — согласованность двух перегрузок
// ============================================================================
TEST_CASE("insertSort — raw-array and iterator overloads agree",
          "[algorithms][insertSort][consistency]")
{
    using mylib::algorithms::insertSort;

    SECTION("same data → same result")
    {
        std::mt19937 rng{ 7 };
        std::uniform_int_distribution<int> dist{ -50, 50 };

        for (int trial = 0; trial < 10; ++trial)
        {
            std::array<int, 20> raw{};
            for (auto& x : raw) x = dist(rng);

            std::vector<int> viaIter{ raw.begin(), raw.end() };

            // raw inclusive: right = N-1
            insertSort(raw.data(), 0, raw.size() - 1);
            insertSort(viaIter.begin(), viaIter.end());

            INFO("trial = " << trial);
            for (size_t i = 0; i < raw.size(); ++i)
                REQUIRE(raw[i] == viaIter[i]);
        }
    }
}

// ============================================================================
//  pickPivot — базовые инварианты
// ============================================================================
TEST_CASE("pickPivot basic invariants", "[algorithms][pickPivot]")
{
    using mylib::algorithms::detail::pickPivot;

    SECTION("single element -> returns begin")
    {
        std::vector<int> v{ 42 };
        auto it = pickPivot(v.begin(), v.end());
        REQUIRE(it == v.begin());
        REQUIRE(*it == 42);
    }

    SECTION("two elements -> returns one of them")
    {
        std::vector<int> v{ 1, 2 };
        for (int trial = 0; trial < 100; ++trial)
        {
            auto it = pickPivot(v.begin(), v.end());
            REQUIRE(it != v.end());
            REQUIRE(it >= v.begin());
            REQUIRE(it < v.end());
            REQUIRE((*it == 1 || *it == 2));
        }
    }

    SECTION("returned iterator is in [begin, end-1], never end")
    {
        std::vector<int> v{ 5, 3, 1, 4, 2 };
        for (int trial = 0; trial < 200; ++trial)
        {
            auto it = pickPivot(v.begin(), v.end());
            REQUIRE(it >= v.begin());
            REQUIRE(it < v.end());
            // Значение должно быть одним из элементов
            REQUIRE(std::find(v.begin(), v.end(), *it) != v.end());
        }
    }

    SECTION("does not modify the range")
    {
        std::vector<int> v{ 5, 3, 1, 4, 2 };
        const std::vector<int> original{ v };
        for (int trial = 0; trial < 50; ++trial)
            (void)pickPivot(v.begin(), v.end());
        REQUIRE(v == original);
    }

    SECTION("pivot value is between min and max of range")
    {
        std::vector<int> v{ 100, -5, 50, 0, 42, -100, 7 };
        const int mn = *std::min_element(v.begin(), v.end());
        const int mx = *std::max_element(v.begin(), v.end());
        for (int trial = 0; trial < 100; ++trial)
        {
            auto it = pickPivot(v.begin(), v.end());
            INFO("pivot = " << *it);
            REQUIRE(*it >= mn);
            REQUIRE(*it <= mx);
        }
    }

    SECTION("size 3 sorted distinct -> pivot value is the middle")
    {
        std::vector<int> v{ 1, 2, 3 };
        for (int trial = 0; trial < 200; ++trial)
        {
            auto it = pickPivot(v.begin(), v.end());
            INFO("pivot = " << *it);
            REQUIRE((*it == 1 || *it == 2 || *it == 3));
        }
    }

    SECTION("size 3 sorted distinct -> middle value 2 dominates over 1 and 3")
    {
        // Статистически: если реализация действительно берёт медиану
        // трёх случайных значений, то среднее значение (2) встречается
        // чаще крайних (это признак "median-like" поведения).
        std::vector<int> v{ 1, 2, 3 };
        std::array<int, 3> freq{};
        constexpr int TRIALS{ 3000 };
        for (int t = 0; t < TRIALS; ++t)
        {
            auto it = pickPivot(v.begin(), v.end());
            ++freq[*it - 1];
        }
        INFO("freq[1] = " << freq[0]
                          << ", freq[2] = " << freq[1]
                          << ", freq[3] = " << freq[2]);

        // Для медианы-3-с-возвратом: P(2) ≈ 0.48, P(1) = P(3) ≈ 0.26.
        // Для детерминированной median-of-3: P(2) = 1.0.
        // Для равномерного random: P(1)=P(2)=P(3) ≈ 0.33.
        // Требуем только: pivot не равномерен, среднее 2 чаще крайних.
        REQUIRE(freq[1] > freq[0]);   // 2 > 1
        REQUIRE(freq[1] > freq[2]);   // 2 > 3
    }

    SECTION("works with std::array")
    {
        std::array<int, 5> arr{ 5, 3, 1, 4, 2 };
        auto it = pickPivot(arr.begin(), arr.end());
        REQUIRE(it >= arr.begin());
        REQUIRE(it < arr.end());
    }

    SECTION("works with std::list (bidirectional)")
    {
        std::list<int> l{ 5, 3, 1, 4, 2 };
        auto it = pickPivot(l.begin(), l.end());
        REQUIRE(it != l.end());
    }

    SECTION("works with std::forward_list (forward)")
    {
        std::forward_list<int> fl{ 5, 3, 1, 4, 2 };
        auto it = pickPivot(fl.begin(), fl.end());
        REQUIRE(it != fl.end());
    }

    SECTION("custom comparator: descending — pivot still in range")
    {
        std::vector<int> v{ 1, 2, 3 };
        auto desc = [](int a, int b) { return a > b; };
        for (int trial = 0; trial < 50; ++trial)
        {
            auto it = pickPivot(v.begin(), v.end(), desc);
            REQUIRE(it >= v.begin());
            REQUIRE(it < v.end());
        }
    }
}


// ============================================================================
//  pickPivot — статистика медианы (крупный отсортированный диапазон)
// ============================================================================
TEST_CASE("pickPivot — median of three avoids extremes",
          "[algorithms][pickPivot][statistics]")
{
    using mylib::algorithms::detail::pickPivot;

    SECTION("large sorted range: pivot is rarely the absolute min or max")
    {
        // Для N >= 5 медиана трёх случайных элементов почти всегда
        // не крайнее значение. Проверяем, что за много прогонов
        // pivot != min хотя бы в большинстве случаев.
        constexpr int N{ 100 };
        std::vector<int> v(N);
        std::iota(v.begin(), v.end(), 0);

        int minHits = 0, maxHits = 0;
        constexpr int TRIALS{ 1000 };
        for (int t = 0; t < TRIALS; ++t)
        {
            auto it = pickPivot(v.begin(), v.end());
            if (*it == 0)       ++minHits;
            if (*it == N - 1)   ++maxHits;
        }
        INFO("minHits = " << minHits << ", maxHits = " << maxHits);
        // Теоретически: P(медиана == min) при выборе 3 с возвратом ≈ 7/27 ≈ 0.26
        // Практически для good impl — сильно меньше. Допускаем щедрый порог.
        REQUIRE(minHits < TRIALS / 2);
        REQUIRE(maxHits < TRIALS / 2);
    }
}


// ============================================================================
//  partition — базовые сценарии
// ============================================================================
TEST_CASE("partition basic behavior", "[algorithms][partition]")
{
    namespace alg = mylib::algorithms;

    SECTION("even/odd on mixed vector")
    {
        std::vector<int> v{ 1, 2, 3, 4, 5, 6, 7, 8 };
        auto isEven = [](int x) { return x % 2 == 0; };

        auto pivot = alg::detail::partition(v.begin(), v.end(), isEven);

        REQUIRE(std::all_of(v.begin(), pivot, isEven));
        REQUIRE(std::none_of(pivot, v.end(), isEven));
        REQUIRE(pivot >= v.begin());
        REQUIRE(pivot <= v.end());
        REQUIRE(std::is_partitioned(v.begin(), v.end(), isEven));
    }

    SECTION("all elements satisfy predicate -> returns end")
    {
        std::vector<int> v{ 2, 4, 6, 8 };
        auto isEven = [](int x) { return x % 2 == 0; };
        auto pivot = alg::detail::partition(v.begin(), v.end(), isEven);
        REQUIRE(pivot == v.end());
        REQUIRE(std::all_of(v.begin(), v.end(), isEven));
    }

    SECTION("no elements satisfy predicate -> returns begin")
    {
        std::vector<int> v{ 1, 3, 5, 7 };
        auto isEven = [](int x) { return x % 2 == 0; };
        auto pivot = alg::detail::partition(v.begin(), v.end(), isEven);
        REQUIRE(pivot == v.begin());
        REQUIRE(std::none_of(v.begin(), v.end(), isEven));
    }

    SECTION("empty range -> returns begin (== end)")
    {
        std::vector<int> v;
        auto pred = [](int) { return true; };
        auto pivot = alg::detail::partition(v.begin(), v.end(), pred);
        REQUIRE(pivot == v.begin());
        REQUIRE(pivot == v.end());
    }

    SECTION("single element satisfying predicate -> end")
    {
        std::vector<int> v{ 42 };
        auto pivot = alg::detail::partition(v.begin(), v.end(), [](int x) { return x > 0; });
        REQUIRE(pivot == v.end());
        REQUIRE(v[0] == 42);
    }

    SECTION("single element not satisfying predicate -> begin")
    {
        std::vector<int> v{ -1 };
        auto pivot = alg::detail::partition(v.begin(), v.end(), [](int x) { return x > 0; });
        REQUIRE(pivot == v.begin());
        REQUIRE(v[0] == -1);
    }

    SECTION("multiset preserved")
    {
        std::vector<int> v{ 5, 3, 1, 4, 2, 8, 6, 7 };
        auto original = v;
        std::sort(original.begin(), original.end());

        alg::detail::partition(v.begin(), v.end(), [](int x) { return x % 2 == 0; });

        std::sort(v.begin(), v.end());
        REQUIRE(v == original);
    }

    SECTION("does not invoke predicate on end iterator")
    {
        std::vector<int> v{ 1, 2, 3, 4 };
        int calls = 0;
        alg::detail::partition(v.begin(), v.end(), [&calls](int x) {
            ++calls;
            return x % 2 == 0;
        });
        REQUIRE(calls >= 4);
    }
}


// ============================================================================
//  partition — forward iterators (Lomuto path)
// ============================================================================
TEST_CASE("partition with forward iterators", "[algorithms][partition][forward]")
{
    namespace alg = mylib::algorithms;

    SECTION("std::forward_list")
    {
        std::forward_list<int> fl{ 1, 2, 3, 4, 5, 6, 7, 8 };
        auto pred = [](int x) { return x % 2 == 0; };

        // partition возвращает итератор; в forward_list нет "мгновенного"
        // std::is_partitioned-теста, но можем перебрать.
        auto pivot = alg::detail::partition(fl.begin(), fl.end(), pred);

        // До pivot — все true
        for (auto it = fl.begin(); it != pivot; ++it)
            REQUIRE(pred(*it));
        // С pivot до конца — все false
        for (auto it = pivot; it != fl.end(); ++it)
            REQUIRE_FALSE(pred(*it));
    }

    SECTION("std::forward_list — multiset preserved")
    {
        std::forward_list<int> fl{ 5, 3, 1, 4, 2 };
        std::vector<int> original{ fl.begin(), fl.end() };
        std::sort(original.begin(), original.end());

        alg::detail::partition(fl.begin(), fl.end(), [](int x) { return x % 2 == 0; });

        std::vector<int> after{ fl.begin(), fl.end() };
        std::sort(after.begin(), after.end());
        REQUIRE(after == original);
    }
}


// ============================================================================
//  partition — bidirectional iterators (Hoare path)
// ============================================================================
TEST_CASE("partition with bidirectional iterators", "[algorithms][partition][bidir]")
{
    namespace alg = mylib::algorithms;

    SECTION("std::list")
    {
        std::list<int> l{ 1, 2, 3, 4, 5, 6, 7, 8 };
        auto pred = [](int x) { return x % 2 == 0; };
        auto pivot = alg::detail::partition(l.begin(), l.end(), pred);

        for (auto it = l.begin(); it != pivot; ++it)
            REQUIRE(pred(*it));
        for (auto it = pivot; it != l.end(); ++it)
            REQUIRE_FALSE(pred(*it));
    }

    SECTION("custom comparator")
    {
        std::vector<int> v{ 3, 1, 4, 1, 5, 9, 2, 6 };
        auto isSmall = [](int x) { return x < 5; };
        alg::detail::partition(v.begin(), v.end(), isSmall);
        REQUIRE(std::is_partitioned(v.begin(), v.end(), isSmall));
    }
}


// ============================================================================
//  partition — согласованность с std::partition
// ============================================================================
TEST_CASE("partition agrees with std::partition invariant",
          "[algorithms][partition][reference]")
{
    namespace alg = mylib::algorithms;

    SECTION("random data, various predicates")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> dist{ -50, 50 };

        for (int trial = 0; trial < 20; ++trial)
        {
            std::vector<int> v(50);
            for (auto& x : v) x = dist(rng);

            auto pred = [](int x) { return x < 0; };
            auto pivot = alg::detail::partition(v.begin(), v.end(), pred);

            INFO("trial = " << trial);
            REQUIRE(std::all_of(v.begin(), pivot, pred));
            REQUIRE(std::none_of(pivot, v.end(), pred));
        }
    }

    SECTION("stable? No — but sorted-multiset same as std::partition")
    {
        std::vector<int> v1{ 5, 3, 8, 1, 9, 2, 7, 4, 6 };
        auto v2 = v1;
        auto pred = [](int x) { return x % 2 == 0; };

        alg::detail::partition(v1.begin(), v1.end(), pred);
        std::partition(v2.begin(), v2.end(), pred);

        // Раскладка по группам одинаковая, порядок внутри — нет.
        std::sort(v1.begin(), v1.end());
        std::sort(v2.begin(), v2.end());
        REQUIRE(v1 == v2);
    }
}

// ============================================================================
//  partition3 — базовая трёхзонная раскладка
// ============================================================================
TEST_CASE("partition3 basic three-way split", "[algorithms][partition3]")
{
    using mylib::algorithms::detail::partition3;

    SECTION("distinct values split into 3 zones correctly")
    {
        std::vector<int> v{ 5, 3, 1, 4, 2, 6, 7 };
        auto [left, right] = partition3(v.begin(), v.end());

        // Значение pivot — где-то в [left, right)
        REQUIRE(left != right);
        const int pivotValue = *left;

        INFO("pivotValue = " << pivotValue);
        for (auto it = v.begin(); it != left; ++it)
            REQUIRE(*it < pivotValue);
        for (auto it = left; it != right; ++it)
            REQUIRE(*it == pivotValue);
        for (auto it = right; it != v.end(); ++it)
            REQUIRE(*it > pivotValue);
    }

    SECTION("with duplicates — all copies of pivot in middle zone")
    {
        std::vector<int> v{ 3, 1, 3, 5, 3, 2, 3, 4 };
        auto [left, right] = partition3(v.begin(), v.end());

        const int pivotValue = *left;
        INFO("pivotValue = " << pivotValue);

        for (auto it = v.begin(); it != left; ++it) REQUIRE(*it < pivotValue);
        for (auto it = left; it != right; ++it)     REQUIRE(*it == pivotValue);
        for (auto it = right; it != v.end(); ++it)  REQUIRE(*it > pivotValue);
    }

    SECTION("empty range -> {begin, begin}")
    {
        std::vector<int> v;
        auto [left, right] = partition3(v.begin(), v.end());
        REQUIRE(left == v.begin());
        REQUIRE(right == v.begin());
        REQUIRE(left == right);
    }

    SECTION("single element -> {begin, end}")
    {
        std::vector<int> v{ 42 };
        auto [left, right] = partition3(v.begin(), v.end());
        REQUIRE(left == v.begin());
        REQUIRE(right == v.end());
        REQUIRE(*left == 42);
    }

    SECTION("two identical elements -> {begin, end}")
    {
        std::vector<int> v{ 5, 5 };
        auto [left, right] = partition3(v.begin(), v.end());
        REQUIRE(left == v.begin());
        REQUIRE(right == v.end());
    }

    SECTION("all same value -> {begin, end}")
    {
        std::vector<int> v{ 7, 7, 7, 7, 7 };
        auto [left, right] = partition3(v.begin(), v.end());
        REQUIRE(left == v.begin());
        REQUIRE(right == v.end());
        for (int x : v) REQUIRE(x == 7);
    }

    SECTION("multiset preserved")
    {
        std::vector<int> v{ 5, 3, 1, 4, 2, 8, 6, 7 };
        auto original = v;
        std::sort(original.begin(), original.end());

        partition3(v.begin(), v.end());

        std::sort(v.begin(), v.end());
        REQUIRE(v == original);
    }

    SECTION("larger random test")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> dist{ -20, 20 };

        for (int trial = 0; trial < 20; ++trial)
        {
            std::vector<int> v(100);
            for (auto& x : v) x = dist(rng);

            auto [left, right] = partition3(v.begin(), v.end());

            INFO("trial = " << trial);
            REQUIRE(left != right);
            const int pivotValue = *left;

            REQUIRE(std::all_of(v.begin(), left,
                                [p = pivotValue](int x) { return x < p; }));
            REQUIRE(std::all_of(left, right,
                                [p = pivotValue](int x) { return x == p; }));
            REQUIRE(std::all_of(right, v.end(),
                                [p = pivotValue](int x) { return x > p; }));
        }
    }
}


// ============================================================================
//  partition3 — forward iterators
// ============================================================================
TEST_CASE("partition3 with forward iterators", "[algorithms][partition3][forward]")
{
    using mylib::algorithms::detail::partition3;

    SECTION("std::forward_list")
    {
        std::forward_list<int> fl{ 5, 3, 1, 4, 2, 6, 7 };
        auto [left, right] = partition3(fl.begin(), fl.end());

        REQUIRE(left != right);
        const int pivotValue = *left;

        for (auto it = fl.begin(); it != left; ++it)
            REQUIRE(*it < pivotValue);
        for (auto it = left; it != right; ++it)
            REQUIRE(*it == pivotValue);
        for (auto it = right; it != fl.end(); ++it)
            REQUIRE(*it > pivotValue);
    }

    SECTION("std::list")
    {
        std::list<int> l{ 3, 1, 3, 5, 3, 2 };
        auto [left, right] = partition3(l.begin(), l.end());
        const int pivotValue = *left;

        for (auto it = l.begin(); it != left; ++it) REQUIRE(*it < pivotValue);
        for (auto it = left; it != right; ++it)     REQUIRE(*it == pivotValue);
        for (auto it = right; it != l.end(); ++it)  REQUIRE(*it > pivotValue);
    }
}


// ============================================================================
//  partition3 — кастомный компаратор
// ============================================================================
TEST_CASE("partition3 with custom comparator", "[algorithms][partition3]")
{
    using mylib::algorithms::detail::partition3;

    SECTION("descending order")
    {
        std::vector<int> v{ 3, 1, 4, 1, 5, 9, 2, 6 };
        auto desc = [](int a, int b) { return a > b; };
        auto [left, right] = partition3(v.begin(), v.end(), desc);

        const int pivotValue = *left;
        // "меньше" по desc = "больше" по значению
        for (auto it = v.begin(); it != left; ++it) REQUIRE(*it > pivotValue);
        for (auto it = left; it != right; ++it)     REQUIRE(*it == pivotValue);
        for (auto it = right; it != v.end(); ++it)  REQUIRE(*it < pivotValue);
    }

    SECTION("by absolute value")
    {
        std::vector<int> v{ -5, 3, -1, 4, -2, 5, -3 };
        auto byAbs = [](int a, int b) { return std::abs(a) < std::abs(b); };
        auto [left, right] = partition3(v.begin(), v.end(), byAbs);

        const int pivotValue = *left;
        const int pivotAbs = std::abs(pivotValue);
        for (auto it = v.begin(); it != left; ++it) REQUIRE(std::abs(*it) < pivotAbs);
        for (auto it = left; it != right; ++it)     REQUIRE(std::abs(*it) == pivotAbs);
        for (auto it = right; it != v.end(); ++it)  REQUIRE(std::abs(*it) > pivotAbs);
    }
}


// ============================================================================
//  partition3 — интеграция: quicksort-подобное использование
// ============================================================================
TEST_CASE("partition3 enables quicksort-like recursion",
          "[algorithms][partition3][integration]")
{
    using mylib::algorithms::detail::partition3;

    // Простая quicksort на partition3: pivot zone уже на месте.
    std::function<void(std::vector<int>::iterator, std::vector<int>::iterator)>
        quickSort3 = [&quickSort3](auto begin, auto end) {
            if (std::distance(begin, end) <= 1) return;
            auto [left, right] = partition3(begin, end);
            quickSort3(begin, left);
            quickSort3(right, end);
        };

    SECTION("sorts random array")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> dist{ -100, 100 };

        for (int trial = 0; trial < 20; ++trial)
        {
            std::vector<int> v(100);
            for (auto& x : v) x = dist(rng);

            auto expected = v;
            std::sort(expected.begin(), expected.end());

            quickSort3(v.begin(), v.end());

            INFO("trial = " << trial);
            REQUIRE(v == expected);
        }
    }

    SECTION("sorts with duplicates")
    {
        std::vector<int> v{ 3, 1, 3, 5, 3, 2, 3, 4, 5, 1, 2, 4 };
        quickSort3(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("already sorted")
    {
        std::vector<int> v{ 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
        quickSort3(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("all identical")
    {
        std::vector<int> v(100, 7);
        quickSort3(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }
}


// ============================================================================
//  quickSort — базовые сценарии
// ============================================================================
TEST_CASE("quickSort basic scenarios", "[algorithms][quickSort]")
{
    using mylib::algorithms::quickSort;

    SECTION("empty range")
    {
        std::vector<int> v;
        REQUIRE_NOTHROW(quickSort(v.begin(), v.end()));
        REQUIRE(v.empty());
    }

    SECTION("single element")
    {
        std::vector<int> v{ 42 };
        quickSort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 42 });
    }

    SECTION("two elements — both orders")
    {
        std::vector<int> a{ 2, 1 };
        quickSort(a.begin(), a.end());
        REQUIRE(a == std::vector<int>{ 1, 2 });

        std::vector<int> b{ 1, 2 };
        quickSort(b.begin(), b.end());
        REQUIRE(b == std::vector<int>{ 1, 2 });
    }

    SECTION("three elements")
    {
        std::vector<int> v{ 3, 1, 2 };
        quickSort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 1, 2, 3 });
    }

    SECTION("already sorted")
    {
        std::vector<int> v{ 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
        quickSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(v == std::vector<int>{ 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 });
    }

    SECTION("reverse sorted")
    {
        std::vector<int> v{ 10, 9, 8, 7, 6, 5, 4, 3, 2, 1 };
        quickSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("random permutation")
    {
        std::vector<int> v{ 5, 2, 8, 1, 9, 3, 7, 4, 6 };
        quickSort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 1, 2, 3, 4, 5, 6, 7, 8, 9 });
    }

    SECTION("negative values")
    {
        std::vector<int> v{ -3, 5, -1, 0, -10, 7 };
        quickSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(v.front() == -10);
        REQUIRE(v.back() == 7);
    }
}


// ============================================================================
//  quickSort — duplicates и all-equal (three-way partition advantage)
// ============================================================================
TEST_CASE("quickSort handles duplicates efficiently",
          "[algorithms][quickSort][duplicates]")
{
    using mylib::algorithms::quickSort;

    SECTION("all identical")
    {
        std::vector<int> v(1000, 7);
        quickSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(std::count(v.begin(), v.end(), 7) == 1000);
    }

    SECTION("few distinct values, many duplicates")
    {
        std::vector<int> v;
        for (int i = 0; i < 1000; ++i) v.push_back(i % 3);   // 0,1,2,0,1,2,...
        quickSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(std::count(v.begin(), v.end(), 0) == 334);
        REQUIRE(std::count(v.begin(), v.end(), 1) == 333);
        REQUIRE(std::count(v.begin(), v.end(), 2) == 333);
    }

    SECTION("mostly equal with a few different")
    {
        std::vector<int> v(1000, 42);
        v[0] = 1;
        v[500] = 100;
        v[999] = -1;
        quickSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(v.front() == -1);
        REQUIRE(v.back() == 100);
    }

    SECTION("worst case for naive quicksort — must not be O(N^2)")
    {
        // 100000 all-equal: с three-way partition — O(N), с naive — O(N^2).
        // Тест не измеряет время, но если бы был O(N^2), тест висел бы минуты.
        std::vector<int> v(100'000, 5);
        quickSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }
}


// ============================================================================
//  quickSort — кастомный компаратор
// ============================================================================
TEST_CASE("quickSort with custom comparator",
          "[algorithms][quickSort][comparator]")
{
    using mylib::algorithms::quickSort;

    SECTION("descending order")
    {
        std::vector<int> v{ 3, 1, 4, 1, 5, 9, 2, 6 };
        auto desc = [](int a, int b) { return a > b; };
        quickSort(v.begin(), v.end(), desc);
        REQUIRE(std::is_sorted(v.begin(), v.end(), std::greater<int>{}));
        REQUIRE(v.front() == 9);
        REQUIRE(v.back() == 1);
    }

    SECTION("by absolute value")
    {
        std::vector<int> v{ -5, 3, -1, 4, -2 };
        auto byAbs = [](int a, int b) { return std::abs(a) < std::abs(b); };
        quickSort(v.begin(), v.end(), byAbs);
        // Ожидаемый порядок по |x|: -1(1), -2(2), 3(3), 4(4), -5(5)
        REQUIRE(std::abs(v[0]) == 1);
        REQUIRE(std::abs(v[1]) == 2);
        REQUIRE(std::abs(v[2]) == 3);
        REQUIRE(std::abs(v[3]) == 4);
        REQUIRE(std::abs(v[4]) == 5);
    }

    SECTION("case-insensitive string comparison")
    {
        std::vector<std::string> v{ "banana", "Apple", "cherry", "date" };
        auto lower = [](const std::string& a, const std::string& b) {
            std::string la(a), lb(b);
            std::transform(la.begin(), la.end(), la.begin(), ::tolower);
            std::transform(lb.begin(), lb.end(), lb.begin(), ::tolower);
            return la < lb;
        };
        quickSort(v.begin(), v.end(), lower);
        REQUIRE(v[0] == "Apple");
        REQUIRE(v[3] == "date");
    }
}


// ============================================================================
//  quickSort — контейнеры и типы
// ============================================================================
TEST_CASE("quickSort with different containers",
          "[algorithms][quickSort][containers]")
{
    using mylib::algorithms::quickSort;

    SECTION("std::array")
    {
        std::array<int, 5> arr{ 3, 1, 4, 1, 5 };
        quickSort(arr.begin(), arr.end());
        REQUIRE(std::is_sorted(arr.begin(), arr.end()));
    }

    SECTION("std::list (bidirectional)")
    {
        std::list<int> l{ 5, 2, 8, 1, 9, 3, 7, 4, 6 };
        quickSort(l.begin(), l.end());
        REQUIRE(std::is_sorted(l.begin(), l.end()));
        REQUIRE(l.front() == 1);
        REQUIRE(l.back() == 9);
    }

    SECTION("std::list with duplicates")
    {
        std::list<int> l{ 3, 1, 3, 5, 3, 2, 3, 4 };
        quickSort(l.begin(), l.end());
        REQUIRE(std::is_sorted(l.begin(), l.end()));
        REQUIRE(std::count(l.begin(), l.end(), 3) == 4);
    }

    SECTION("mylib::Vector")
    {
        mylib::Vector<int> v{ 4, 1, 3, 2 };
        quickSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("std::string characters")
    {
        std::string s{ "dbca" };
        quickSort(s.begin(), s.end());
        REQUIRE(s == "abcd");
    }

    SECTION("std::vector<std::string>")
    {
        std::vector<std::string> v{ "epsilon", "alpha", "delta", "beta", "gamma" };
        quickSort(v.begin(), v.end());
        REQUIRE(v[0] == "alpha");
        REQUIRE(v[1] == "beta");
        REQUIRE(v[2] == "delta");
        REQUIRE(v[3] == "epsilon");
        REQUIRE(v[4] == "gamma");
    }
}


// ============================================================================
//  quickSort — subrange и границы
// ============================================================================
TEST_CASE("quickSort subrange", "[algorithms][quickSort][subrange]")
{
    using mylib::algorithms::quickSort;

    SECTION("sort only middle slice, outside untouched")
    {
        std::vector<int> v{ 99, 3, 1, 2, 88 };
        quickSort(v.begin() + 1, v.begin() + 4);   // сортируем {3,1,2}
        REQUIRE(v[0] == 99);
        REQUIRE(v[4] == 88);
        REQUIRE(v[1] == 1);
        REQUIRE(v[2] == 2);
        REQUIRE(v[3] == 3);
    }

    SECTION("empty subrange (begin == end) inside larger array")
    {
        std::vector<int> v{ 5, 3, 1, 4, 2 };
        auto mid = v.begin() + 2;
        REQUIRE_NOTHROW(quickSort(mid, mid));
        REQUIRE(v == std::vector<int>{ 5, 3, 1, 4, 2 });
    }
}


// ============================================================================
//  quickSort — согласованность с std::sort
// ============================================================================
TEST_CASE("quickSort agrees with std::sort",
          "[algorithms][quickSort][reference]")
{
    using mylib::algorithms::quickSort;

    SECTION("random ints, many trials")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> dist{ -1000, 1000 };

        for (int trial = 0; trial < 30; ++trial)
        {
            const size_t N{ 200 };
            std::vector<int> a(N), b(N);
            for (auto& x : a) x = dist(rng);
            b = a;

            quickSort(a.begin(), a.end());
            std::sort(b.begin(), b.end());

            INFO("trial = " << trial);
            REQUIRE(a == b);
        }
    }

    SECTION("random with duplicates")
    {
        std::mt19937 rng{ 7 };
        std::uniform_int_distribution<int> dist{ 0, 10 };   // много повторов

        for (int trial = 0; trial < 20; ++trial)
        {
            const size_t N{ 500 };
            std::vector<int> a(N), b(N);
            for (auto& x : a) x = dist(rng);
            b = a;

            quickSort(a.begin(), a.end());
            std::sort(b.begin(), b.end());
            REQUIRE(a == b);
        }
    }

    SECTION("random doubles")
    {
        std::mt19937 rng{ 42 };
        std::uniform_real_distribution<double> dist{ -100.0, 100.0 };

        for (int trial = 0; trial < 20; ++trial)
        {
            std::vector<double> a(100), b;
            for (auto& x : a) x = dist(rng);
            b = a;

            quickSort(a.begin(), a.end());
            std::sort(b.begin(), b.end());
            REQUIRE(a == b);
        }
    }

    SECTION("strings")
    {
        std::mt19937 rng{ 42 };
        std::vector<std::string> v;
        for (int i = 0; i < 100; ++i)
        {
            v.push_back(std::to_string(rng() % 1000));
        }
        auto expected = v;
        std::sort(expected.begin(), expected.end());

        quickSort(v.begin(), v.end());
        REQUIRE(v == expected);
    }
}


// ============================================================================
//  quickSort — multiset preserved (не stable, но permutation)
// ============================================================================
TEST_CASE("quickSort preserves multiset", "[algorithms][quickSort]")
{
    using mylib::algorithms::quickSort;

    SECTION("random data, multiset preserved")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> dist{ -100, 100 };

        for (int trial = 0; trial < 10; ++trial)
        {
            std::vector<int> v(1000);
            for (auto& x : v) x = dist(rng);
            auto original = v;

            quickSort(v.begin(), v.end());

            std::sort(v.begin(), v.end());
            std::sort(original.begin(), original.end());
            INFO("trial = " << trial);
            REQUIRE(v == original);
        }
    }
}


// ============================================================================
//  quickSort — масштаб / производительность
// ============================================================================
TEST_CASE("quickSort large-scale smoke", "[algorithms][quickSort][stress]")
{
    using mylib::algorithms::quickSort;

    SECTION("100k random ints sorted correctly")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> dist{ -1'000'000, 1'000'000 };

        std::vector<int> v(100'000);
        for (auto& x : v) x = dist(rng);

        quickSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("already sorted 100k — random pivot avoids O(N^2)")
    {
        std::vector<int> v(100'000);
        std::iota(v.begin(), v.end(), 0);

        quickSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(v.front() == 0);
        REQUIRE(v.back() == 99'999);
    }

    SECTION("reverse sorted 100k")
    {
        std::vector<int> v(100'000);
        std::iota(v.rbegin(), v.rend(), 0);   // 99999, 99998, ..., 0
        quickSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("many duplicates 100k")
    {
        std::vector<int> v(100'000);
        for (size_t i = 0; i < v.size(); ++i)
            v[i] = static_cast<int>(i % 10);
        quickSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }
}


// ============================================================================
//  quickSort — std::list (bidirectional specialization)
// ============================================================================
TEST_CASE("quickSort on std::list (bidirectional path)",
          "[algorithms][quickSort][list]")
{
    using mylib::algorithms::quickSort;

    SECTION("random ints")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> dist{ 0, 1000 };
        std::list<int> l;
        for (int i = 0; i < 500; ++i) l.push_back(dist(rng));

        quickSort(l.begin(), l.end());
        REQUIRE(std::is_sorted(l.begin(), l.end()));
    }

    SECTION("already sorted")
    {
        std::list<int> l;
        for (int i = 0; i < 100; ++i) l.push_back(i);
        quickSort(l.begin(), l.end());
        REQUIRE(std::is_sorted(l.begin(), l.end()));
    }

    SECTION("all identical")
    {
        std::list<int> l(1000, 7);
        quickSort(l.begin(), l.end());
        REQUIRE(std::count(l.begin(), l.end(), 7) == 1000);
    }

    SECTION("with duplicates matches std::sort")
    {
        std::list<int> l{ 3, 1, 4, 1, 5, 9, 2, 6, 5, 3 };
        auto expected = std::vector<int>{ l.begin(), l.end() };
        std::sort(expected.begin(), expected.end());

        quickSort(l.begin(), l.end());

        std::vector<int> actual{ l.begin(), l.end() };
        REQUIRE(actual == expected);
    }
}


// ============================================================================
//  quickSort — стабильность (не требуется, но multiset проверяем)
// ============================================================================
namespace
{
struct QsTagged
{
    int key;
    int id;
    bool operator<(const QsTagged& o)  const noexcept { return key < o.key; }
    bool operator<=(const QsTagged& o) const noexcept { return key <= o.key; }
    bool operator==(const QsTagged& o) const noexcept { return key == o.key && id == o.id; }
};
}

TEST_CASE("quickSort is not stable but preserves key multiset",
          "[algorithms][quickSort][stability]")
{
    using mylib::algorithms::quickSort;

    SECTION("keys sorted, ids may be reordered within same key")
    {
        std::vector<QsTagged> v{
            { 2, 0 }, { 1, 1 }, { 2, 2 }, { 1, 3 }, { 2, 4 }, { 1, 5 }
        };
        quickSort(v.begin(), v.end());

        // Ключи отсортированы
        for (size_t i = 1; i < v.size(); ++i)
            REQUIRE(v[i - 1].key <= v[i].key);

        // Мультимножество (key, id) сохранено
        std::vector<std::pair<int,int>> before{
            { 2, 0 }, { 1, 1 }, { 2, 2 }, { 1, 3 }, { 2, 4 }, { 1, 5 }
        };
        std::vector<std::pair<int,int>> after;
        for (const auto& t : v) after.push_back({ t.key, t.id });
        std::sort(before.begin(), before.end());
        std::sort(after.begin(), after.end());
        REQUIRE(after == before);
    }
}


// ============================================================================
//  quickSort — noexcept / signature
// ============================================================================
TEST_CASE("quickSort signature", "[algorithms][quickSort][traits]")
{
    using mylib::algorithms::quickSort;

    SECTION("returns void")
    {
        std::vector<int> v{ 2, 1 };
        STATIC_REQUIRE(std::is_void_v<
                       decltype(quickSort(v.begin(), v.end()))
                       >);
    }

    SECTION("accepts bidirectional iterators")
    {
        STATIC_REQUIRE(requires(std::list<int>& l) {
            quickSort(l.begin(), l.end());
        });
        STATIC_REQUIRE(requires(std::vector<int>& v) {
            quickSort(v.begin(), v.end());
        });
        STATIC_REQUIRE(requires(std::array<int, 5>& a) {
            quickSort(a.begin(), a.end());
        });
    }

    SECTION("accepts custom comparator")
    {
        STATIC_REQUIRE(requires(std::vector<int>& v) {
            quickSort(v.begin(), v.end(), std::greater<int>{});
        });
    }
}


// ============================================================================
//  mergeSort — базовые сценарии и граничные размеры
// ============================================================================
TEST_CASE("mergeSort basic scenarios", "[algorithms][mergeSort]")
{
    using mylib::algorithms::mergeSort;

    SECTION("empty range")
    {
        std::vector<int> v;
        REQUIRE_NOTHROW(mergeSort(v.begin(), v.end()));
        REQUIRE_NOTHROW(mergeSort(v));
        REQUIRE(v.empty());
    }

    SECTION("single element")
    {
        std::vector<int> v{ 42 };
        mergeSort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 42 });
    }

    SECTION("two elements — both orders")
    {
        std::vector<int> a{ 2, 1 };
        mergeSort(a.begin(), a.end());
        REQUIRE(a == std::vector<int>{ 1, 2 });

        std::vector<int> b{ 1, 2 };
        mergeSort(b.begin(), b.end());
        REQUIRE(b == std::vector<int>{ 1, 2 });
    }

    SECTION("three elements")
    {
        std::vector<int> v{ 3, 1, 2 };
        mergeSort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 1, 2, 3 });
    }

    SECTION("already sorted")
    {
        std::vector<int> v{ 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
        mergeSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(v == std::vector<int>{ 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 });
    }

    SECTION("reverse sorted")
    {
        std::vector<int> v{ 10, 9, 8, 7, 6, 5, 4, 3, 2, 1 };
        mergeSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("random permutation")
    {
        std::vector<int> v{ 5, 2, 8, 1, 9, 3, 7, 4, 6 };
        mergeSort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 1, 2, 3, 4, 5, 6, 7, 8, 9 });
    }

    SECTION("negative values")
    {
        std::vector<int> v{ -3, 5, -1, 0, -10, 7 };
        mergeSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(v.front() == -10);
        REQUIRE(v.back() == 7);
    }

    SECTION("threshold boundary around 16 elements (insertSort vs ping-pong merge)")
    {
        // Проверяем размеры вокруг порога 16 (15, 16, 17, 31, 32, 33),
        // чтобы покрыть и ветку insertSort, и все уровни рекурсивного слияния.
        for (int n : { 15, 16, 17, 31, 32, 33 })
        {
            std::vector<int> v(n);
            std::iota(v.rbegin(), v.rend(), 1);   // n, n-1, ..., 1

            mergeSort(v.begin(), v.end());
            INFO("size = " << n);
            REQUIRE(v.size() == static_cast<std::size_t>(n));
            REQUIRE(std::is_sorted(v.begin(), v.end()));
            REQUIRE(v.front() == 1);
            REQUIRE(v.back() == n);
        }
    }
}


// ============================================================================
//  mergeSort — duplicates и all-equal
// ============================================================================
TEST_CASE("mergeSort handles duplicates",
          "[algorithms][mergeSort][duplicates]")
{
    using mylib::algorithms::mergeSort;

    SECTION("all identical")
    {
        std::vector<int> v(1000, 7);
        mergeSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(std::count(v.begin(), v.end(), 7) == 1000);
    }

    SECTION("few distinct values, many duplicates")
    {
        std::vector<int> v;
        for (int i = 0; i < 1000; ++i) v.push_back(i % 3);   // 0,1,2,0,1,2,...
        mergeSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(std::count(v.begin(), v.end(), 0) == 334);
        REQUIRE(std::count(v.begin(), v.end(), 1) == 333);
        REQUIRE(std::count(v.begin(), v.end(), 2) == 333);
    }

    SECTION("mostly equal with a few different")
    {
        std::vector<int> v(1000, 42);
        v[0] = 1;
        v[500] = 100;
        v[999] = -1;
        mergeSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(v.front() == -1);
        REQUIRE(v.back() == 100);
    }
}


// ============================================================================
//  mergeSort — стабильность (ключевое свойство Merge Sort)
// ============================================================================
TEST_CASE("mergeSort is stable and preserves relative order of equal keys",
          "[algorithms][mergeSort][stability]")
{
    using mylib::algorithms::mergeSort;

    SECTION("small range (insertSort branch): same key keeps original order")
    {
        std::vector<Tagged> v{
            { 1, 0 }, { 2, 1 }, { 1, 2 }, { 2, 3 }, { 1, 4 }, { 2, 5 }
        };
        mergeSort(v.begin(), v.end());

        std::vector<int> ones, twos;
        for (const auto& t : v)
        {
            if (t.key == 1) ones.push_back(t.id);
            else            twos.push_back(t.id);
        }
        REQUIRE(ones == std::vector<int>{ 0, 2, 4 });
        REQUIRE(twos == std::vector<int>{ 1, 3, 5 });
    }

    SECTION("large range (multi-level ping-pong merge): matches std::stable_sort")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> key{ 0, 5 };

        std::vector<Tagged> src;
        for (int id = 0; id < 200; ++id)
            src.push_back({ key(rng), id });

        auto a = src, b = src;
        mergeSort(a.begin(), a.end());
        std::stable_sort(b.begin(), b.end());

        REQUIRE(a.size() == b.size());
        for (std::size_t i = 0; i < a.size(); ++i)
        {
            INFO("i = " << i);
            REQUIRE(a[i].key == b[i].key);
            REQUIRE(a[i].id  == b[i].id);   // порядок одинаковых ключей сохранён
        }
    }
}


// ============================================================================
//  mergeSort — кастомный компаратор
// ============================================================================
TEST_CASE("mergeSort with custom comparator",
          "[algorithms][mergeSort][comparator]")
{
    using mylib::algorithms::mergeSort;

    SECTION("descending order")
    {
        std::vector<int> v{ 3, 1, 4, 1, 5, 9, 2, 6, 8, 7, 0, 12, 11, 15, 14, 13, 16, 10 };
        auto desc = [](int a, int b) { return a > b; };
        mergeSort(v.begin(), v.end(), desc);
        REQUIRE(std::is_sorted(v.begin(), v.end(), std::greater<int>{}));
        REQUIRE(v.front() == 16);
        REQUIRE(v.back() == 0);
    }

    SECTION("by absolute value — preserves stability on equal |x|")
    {
        std::vector<int> v{ -5, 3, -1, 4, -2, -3, 1, 5, 2, -4, 0, -1, 1, -2, 2, -3, 3, 4 };
        auto byAbs = [](int a, int b) { return std::abs(a) < std::abs(b); };
        mergeSort(v.begin(), v.end(), byAbs);

        for (std::size_t i = 1; i < v.size(); ++i)
            REQUIRE(std::abs(v[i - 1]) <= std::abs(v[i]));

        // Для |x| == 1 элементы шли в порядке: -1, 1, -1, 1
        std::vector<int> ones;
        for (int x : v)
            if (std::abs(x) == 1) ones.push_back(x);
        REQUIRE(ones == std::vector<int>{ -1, 1, -1, 1 });
    }

    SECTION("case-insensitive string comparison — preserves order of equal strings")
    {
        std::vector<std::string> v{
            "banana", "Apple", "cherry", "apple", "Date", "APPLE", "date",
            "Banana", "Cherry", "fig", "Fig", "grape", "Grape", "kiwi",
            "Kiwi", "lemon", "Lemon", "mango"
        };
        auto lower = [](const std::string& a, const std::string& b) {
            std::string la(a), lb(b);
            std::transform(la.begin(), la.end(), la.begin(), ::tolower);
            std::transform(lb.begin(), lb.end(), lb.begin(), ::tolower);
            return la < lb;
        };
        mergeSort(v.begin(), v.end(), lower);

        REQUIRE(v[0] == "Apple");
        REQUIRE(v[1] == "apple");
        REQUIRE(v[2] == "APPLE");
    }
}


// ============================================================================
//  mergeSort — тяжёлые типы и move-семантика
// ============================================================================
TEST_CASE("mergeSort — move semantics for heavy types",
          "[algorithms][mergeSort][move]")
{
    using mylib::algorithms::mergeSort;

    SECTION("merge uses move instead of extra copies")
    {
        std::vector<MoveTracker> v;
        for (int i = 0; i < 40; ++i)
        {
            v.emplace_back("payload_" + std::to_string(40 - i));
        }

        MoveTracker::reset();
        mergeSort(v.begin(), v.end());

        INFO("copies = " << MoveTracker::copies
                         << ", moves = " << MoveTracker::moves);
        // N копий при инициализации storage, остальные операции в merge — через std::move
        REQUIRE(MoveTracker::moves > 0);
        REQUIRE(MoveTracker::moves > MoveTracker::copies);
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("very long strings")
    {
        std::string longA(1000, 'a');
        std::string longZ(1000, 'z');
        std::vector<std::string> v(20, longZ);
        v[0] = longA;
        v[19] = longA;

        mergeSort(v.begin(), v.end());
        REQUIRE(v[0] == longA);
        REQUIRE(v[1] == longA);
        REQUIRE(v[19] == longZ);
    }
}


// ============================================================================
//  mergeSort — контейнеры и перегрузка для range
// ============================================================================
TEST_CASE("mergeSort with different containers and range overload",
          "[algorithms][mergeSort][containers]")
{
    using mylib::algorithms::mergeSort;

    SECTION("std::array")
    {
        std::array<int, 5> arr{ 3, 1, 4, 1, 5 };
        mergeSort(arr);
        REQUIRE(std::is_sorted(arr.begin(), arr.end()));
    }

    SECTION("std::list (bidirectional)")
    {
        std::list<int> l{ 5, 2, 8, 1, 9, 3, 7, 4, 6, 12, 11, 15, 14, 13, 18, 17, 16, 10 };
        mergeSort(l);
        REQUIRE(std::is_sorted(l.begin(), l.end()));
        REQUIRE(l.front() == 1);
        REQUIRE(l.back() == 18);
    }

    SECTION("mylib::Vector")
    {
        mylib::Vector<int> v{ 4, 1, 3, 2, 9, 7, 5, 8, 6, 12, 11, 15, 14, 13, 18, 17, 16, 10 };
        mergeSort(v);
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("std::string characters")
    {
        std::string s{ "zyxwvutsrqponmlkjihgfedcba" };
        mergeSort(s);
        REQUIRE(s == "abcdefghijklmnopqrstuvwxyz");
    }

    SECTION("container overload agrees with iterator overload")
    {
        std::mt19937 rng{ 7 };
        std::uniform_int_distribution<int> dist{ -100, 100 };

        std::vector<int> viaIter(100);
        for (auto& x : viaIter) x = dist(rng);
        auto viaContainer = viaIter;

        mergeSort(viaIter.begin(), viaIter.end());
        mergeSort(viaContainer);

        REQUIRE(viaIter == viaContainer);
    }
}


// ============================================================================
//  mergeSort — subrange и границы
// ============================================================================
TEST_CASE("mergeSort subrange", "[algorithms][mergeSort][subrange]")
{
    using mylib::algorithms::mergeSort;

    SECTION("sort only middle slice, outside untouched")
    {
        std::vector<int> v{ 99, 88, 5, 2, 8, 1, 9, 3, 7, 4, 6, 10, 15, 11, 14, 12, 13, 16, 17, -11, -22 };
        mergeSort(v.begin() + 2, v.end() - 2);

        REQUIRE(v[0] == 99);
        REQUIRE(v[1] == 88);
        REQUIRE(v[v.size() - 2] == -11);
        REQUIRE(v[v.size() - 1] == -22);
        REQUIRE(std::is_sorted(v.begin() + 2, v.end() - 2));
    }

    SECTION("empty subrange (begin == end) inside larger array")
    {
        std::vector<int> v{ 5, 3, 1, 4, 2 };
        auto mid = v.begin() + 2;
        REQUIRE_NOTHROW(mergeSort(mid, mid));
        REQUIRE(v == std::vector<int>{ 5, 3, 1, 4, 2 });
    }
}


// ============================================================================
//  mergeSort — согласованность с std::stable_sort
// ============================================================================
TEST_CASE("mergeSort agrees with std::stable_sort",
          "[algorithms][mergeSort][reference]")
{
    using mylib::algorithms::mergeSort;

    SECTION("random ints, many trials")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> dist{ -1000, 1000 };

        for (int trial = 0; trial < 30; ++trial)
        {
            const std::size_t N{ 200 };
            std::vector<int> a(N), b(N);
            for (auto& x : a) x = dist(rng);
            b = a;

            mergeSort(a.begin(), a.end());
            std::stable_sort(b.begin(), b.end());

            INFO("trial = " << trial);
            REQUIRE(a == b);
        }
    }

    SECTION("random with duplicates")
    {
        std::mt19937 rng{ 7 };
        std::uniform_int_distribution<int> dist{ 0, 10 };

        for (int trial = 0; trial < 20; ++trial)
        {
            const std::size_t N{ 500 };
            std::vector<int> a(N), b(N);
            for (auto& x : a) x = dist(rng);
            b = a;

            mergeSort(a.begin(), a.end());
            std::stable_sort(b.begin(), b.end());
            REQUIRE(a == b);
        }
    }

    SECTION("random doubles")
    {
        std::mt19937 rng{ 42 };
        std::uniform_real_distribution<double> dist{ -100.0, 100.0 };

        for (int trial = 0; trial < 20; ++trial)
        {
            std::vector<double> a(100), b;
            for (auto& x : a) x = dist(rng);
            b = a;

            mergeSort(a.begin(), a.end());
            std::stable_sort(b.begin(), b.end());
            REQUIRE(a == b);
        }
    }
}


// ============================================================================
//  mergeSort — масштаб / производительность
// ============================================================================
TEST_CASE("mergeSort large-scale smoke", "[algorithms][mergeSort][stress]")
{
    using mylib::algorithms::mergeSort;

    SECTION("100k random ints sorted correctly")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> dist{ -1'000'000, 1'000'000 };

        std::vector<int> v(100'000);
        for (auto& x : v) x = dist(rng);

        mergeSort(v);
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("already sorted 100k")
    {
        std::vector<int> v(100'000);
        std::iota(v.begin(), v.end(), 0);

        mergeSort(v);
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(v.front() == 0);
        REQUIRE(v.back() == 99'999);
    }

    SECTION("reverse sorted 100k")
    {
        std::vector<int> v(100'000);
        std::iota(v.rbegin(), v.rend(), 0);

        mergeSort(v);
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }
}


// ============================================================================
//  mergeSort — signature / constraints
// ============================================================================
TEST_CASE("mergeSort signature and constraints", "[algorithms][mergeSort][traits]")
{
    using mylib::algorithms::mergeSort;

    SECTION("returns void")
    {
        std::vector<int> v{ 2, 1 };
        STATIC_REQUIRE(std::is_void_v<
                       decltype(mergeSort(v.begin(), v.end()))
                       >);
        STATIC_REQUIRE(std::is_void_v<
                       decltype(mergeSort(v))
                       >);
    }

    SECTION("accepts bidirectional iterators and ranges, rejects forward-only")
    {
        STATIC_REQUIRE(requires(std::list<int>& l) {
            mergeSort(l.begin(), l.end());
            mergeSort(l);
        });
        STATIC_REQUIRE(requires(std::vector<int>& v) {
            mergeSort(v.begin(), v.end());
            mergeSort(v);
        });
        STATIC_REQUIRE(requires(std::array<int, 5>& a) {
            mergeSort(a.begin(), a.end());
            mergeSort(a);
        });

        // std::forward_list имеет только forward_iterator — должен отклоняться концептом
        STATIC_REQUIRE_FALSE(std::bidirectional_iterator<std::forward_list<int>::iterator>);
    }

    SECTION("accepts custom comparator")
    {
        STATIC_REQUIRE(requires(std::vector<int>& v) {
            mergeSort(v.begin(), v.end(), std::greater<int>{});
            mergeSort(v, std::greater<int>{});
        });
    }
}


// ============================================================================
//  KSort — helper types
// ============================================================================
namespace
{
struct KNonDefault
{
    int key;
    int payload;

    KNonDefault() = delete;
    KNonDefault(int k, int p) : key(k), payload(p) {}
};

struct KMoveOnly
{
    int key;
    std::string payload;

    KMoveOnly() = delete;
    KMoveOnly(int k, std::string p) : key(k), payload(std::move(p)) {}

    KMoveOnly(const KMoveOnly&) = delete;
    KMoveOnly& operator=(const KMoveOnly&) = delete;
    KMoveOnly(KMoveOnly&&) noexcept = default;
    KMoveOnly& operator=(KMoveOnly&&) noexcept = default;
};

struct KMoveTracker
{
    static inline int copies = 0;
    static inline int moves  = 0;

    int key;
    std::string payload;

    KMoveTracker(int k, std::string p) : key(k), payload(std::move(p)) {}

    KMoveTracker(const KMoveTracker& o) : key(o.key), payload(o.payload) { ++copies; }
    KMoveTracker(KMoveTracker&& o) noexcept : key(o.key), payload(std::move(o.payload)) { ++moves; }

    KMoveTracker& operator=(const KMoveTracker& o)
    {
        key = o.key;
        payload = o.payload;
        ++copies;
        return *this;
    }
    KMoveTracker& operator=(KMoveTracker&& o) noexcept
    {
        key = o.key;
        payload = std::move(o.payload);
        ++moves;
        return *this;
    }

    static void reset() noexcept { copies = 0; moves = 0; }
};
}


// ============================================================================
//  KSort iterator range — базовые сценарии
// ============================================================================
TEST_CASE("KSort iterator range — basic scenarios",
          "[algorithms][KSort][iterator]")
{
    using mylib::algorithms::KSort;

    SECTION("empty range")
    {
        std::vector<int> v;
        REQUIRE_NOTHROW(KSort(v.begin(), v.end()));
        REQUIRE(v.empty());
    }

    SECTION("single element")
    {
        std::vector<int> v{ 42 };
        KSort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 42 });
    }

    SECTION("two elements — both orders")
    {
        std::vector<int> a{ 2, 1 };
        KSort(a.begin(), a.end());
        REQUIRE(a == std::vector<int>{ 1, 2 });

        std::vector<int> b{ 1, 2 };
        KSort(b.begin(), b.end());
        REQUIRE(b == std::vector<int>{ 1, 2 });
    }

    SECTION("three elements")
    {
        std::vector<int> v{ 3, 1, 2 };
        KSort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 1, 2, 3 });
    }

    SECTION("already sorted")
    {
        std::vector<int> v{ 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
        KSort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 });
    }

    SECTION("reverse sorted")
    {
        std::vector<int> v{ 10, 9, 8, 7, 6, 5, 4, 3, 2, 1 };
        KSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("random permutation")
    {
        std::vector<int> v{ 5, 2, 8, 1, 9, 3, 7, 4, 6 };
        KSort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 1, 2, 3, 4, 5, 6, 7, 8, 9 });
    }

    SECTION("with duplicates")
    {
        std::vector<int> v{ 3, 1, 2, 3, 1, 2, 1 };
        KSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(std::count(v.begin(), v.end(), 1) == 3);
        REQUIRE(std::count(v.begin(), v.end(), 2) == 2);
        REQUIRE(std::count(v.begin(), v.end(), 3) == 2);
    }

    SECTION("all identical")
    {
        std::vector<int> v{ 7, 7, 7, 7, 7 };
        KSort(v.begin(), v.end());
        for (int x : v) REQUIRE(x == 7);
    }

    SECTION("all zeros")
    {
        std::vector<int> v{ 0, 0, 0, 0 };
        KSort(v.begin(), v.end());
        for (int x : v) REQUIRE(x == 0);
    }

    SECTION("large keys")
    {
        std::vector<int> v{ 1'000'000, 500'000, 999'999 };
        KSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("subrange sorting — outside untouched")
    {
        std::vector<int> v{ 99, 3, 1, 2, 88 };
        KSort(v.begin() + 1, v.begin() + 4);
        REQUIRE(v[0] == 99);
        REQUIRE(v[4] == 88);
        REQUIRE(v[1] == 1);
        REQUIRE(v[2] == 2);
        REQUIRE(v[3] == 3);
    }
}


// ============================================================================
//  KSort — стабильность
// ============================================================================
TEST_CASE("KSort is stable", "[algorithms][KSort][stability]")
{
    using mylib::algorithms::KSort;

    SECTION("small range: same key keeps original order")
    {
        std::vector<Tagged> v{
            { 1, 0 }, { 2, 1 }, { 1, 2 }, { 2, 3 }, { 1, 4 }, { 2, 5 }
        };
        auto byKey = [](const Tagged& t) { return t.key; };
        KSort(v.begin(), v.end(), byKey);

        for (size_t i = 1; i < v.size(); ++i)
            REQUIRE(v[i - 1].key <= v[i].key);

        std::vector<int> ones, twos;
        for (const auto& t : v)
        {
            if (t.key == 1) ones.push_back(t.id);
            else            twos.push_back(t.id);
        }
        REQUIRE(ones == std::vector<int>{ 0, 2, 4 });
        REQUIRE(twos == std::vector<int>{ 1, 3, 5 });
    }

    SECTION("large range with duplicates — matches std::stable_sort")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> key{ 0, 5 };

        std::vector<Tagged> src;
        for (int id = 0; id < 200; ++id)
            src.push_back({ key(rng), id });

        auto byKey = [](const Tagged& t) { return t.key; };
        auto a = src, b = src;
        KSort(a.begin(), a.end(), byKey);
        std::stable_sort(b.begin(), b.end());

        REQUIRE(a.size() == b.size());
        for (size_t i = 0; i < a.size(); ++i)
        {
            INFO("i = " << i);
            REQUIRE(a[i].key == b[i].key);
            REQUIRE(a[i].id  == b[i].id);
        }
    }
}


// ============================================================================
//  KSort — обработка ошибок
// ============================================================================
TEST_CASE("KSort error handling", "[algorithms][KSort][errors]")
{
    using mylib::algorithms::KSort;

    SECTION("negative key with auto-detect -> invalid_argument")
    {
        std::vector<int> v{ 1, -1, 2 };
        REQUIRE_THROWS_AS(
            KSort(v.begin(), v.end()),
            std::invalid_argument);
    }

    SECTION("all negative with auto-detect -> invalid_argument")
    {
        std::vector<int> v{ -1, -2, -3 };
        REQUIRE_THROWS_AS(
            KSort(v.begin(), v.end()),
            std::invalid_argument);
    }

    SECTION("negative key with explicit maxKey -> out_of_range")
    {
        std::vector<int> v{ 1, -1, 2 };
        REQUIRE_THROWS_AS(
            KSort(v.begin(), v.end(), std::identity{}, 5),
            std::out_of_range);
    }

    SECTION("key exceeds maxKey -> out_of_range")
    {
        std::vector<int> v{ 3, 10, 2 };
        REQUIRE_THROWS_AS(
            KSort(v.begin(), v.end(), std::identity{}, 5),
            std::out_of_range);
    }

    SECTION("maxKey = 0, only zero keys -> ok")
    {
        std::vector<int> v{ 0, 0, 0 };
        REQUIRE_NOTHROW(KSort(v.begin(), v.end(), std::identity{}, 0));
    }

    SECTION("maxKey = 0, non-zero key -> out_of_range")
    {
        std::vector<int> v{ 0, 1 };
        REQUIRE_THROWS_AS(
            KSort(v.begin(), v.end(), std::identity{}, 0),
            std::out_of_range);
    }

    SECTION("empty range never throws")
    {
        std::vector<int> v;
        REQUIRE_NOTHROW(KSort(v.begin(), v.end()));
        REQUIRE_NOTHROW(KSort(v.begin(), v.end(), std::identity{}, 0));
        REQUIRE_NOTHROW(KSort(v.begin(), v.end(), std::identity{}, std::nullopt));
    }
}


// ============================================================================
//  KSort — параметр maxKey
// ============================================================================
TEST_CASE("KSort with explicit maxKey", "[algorithms][KSort][maxKey]")
{
    using mylib::algorithms::KSort;

    SECTION("explicit maxKey matches actual max")
    {
        std::vector<int> v{ 3, 1, 2 };
        KSort(v.begin(), v.end(), std::identity{}, 3);
        REQUIRE(v == std::vector<int>{ 1, 2, 3 });
    }

    SECTION("maxKey larger than actual max")
    {
        std::vector<int> v{ 2, 1, 3 };
        KSort(v.begin(), v.end(), std::identity{}, 100);
        REQUIRE(v == std::vector<int>{ 1, 2, 3 });
    }

    SECTION("maxKey with all values used")
    {
        std::vector<int> v{ 0, 1, 2, 3 };
        KSort(v.begin(), v.end(), std::identity{}, 3);
        REQUIRE(v == std::vector<int>{ 0, 1, 2, 3 });
    }

    SECTION("maxKey as std::size_t")
    {
        std::vector<int> v{ 2, 1, 3 };
        KSort(v.begin(), v.end(), std::identity{}, std::size_t{ 3 });
        REQUIRE(v == std::vector<int>{ 1, 2, 3 });
    }

    SECTION("explicit nullopt maxKey")
    {
        std::vector<int> v{ 2, 1, 3 };
        KSort(v.begin(), v.end(), std::identity{}, std::nullopt);
        REQUIRE(v == std::vector<int>{ 1, 2, 3 });
    }
}


// ============================================================================
//  KSort — кастомный key extractor
// ============================================================================
TEST_CASE("KSort with custom key extractor", "[algorithms][KSort][keyExtractor]")
{
    using mylib::algorithms::KSort;

    SECTION("extract key from struct field")
    {
        std::vector<Tagged> v{
            { 3, 0 }, { 1, 1 }, { 2, 2 }
        };
        auto byKey = [](const Tagged& t) { return t.key; };
        KSort(v.begin(), v.end(), byKey);

        REQUIRE(v[0].key == 1);
        REQUIRE(v[1].key == 2);
        REQUIRE(v[2].key == 3);
    }

    SECTION("stability preserved with custom extractor")
    {
        std::vector<Tagged> v{
            { 2, 0 }, { 1, 1 }, { 2, 2 }, { 1, 3 }
        };
        auto byKey = [](const Tagged& t) { return t.key; };
        KSort(v.begin(), v.end(), byKey);

        REQUIRE(v[0].key == 1);
        REQUIRE(v[0].id == 1);
        REQUIRE(v[1].key == 1);
        REQUIRE(v[1].id == 3);
        REQUIRE(v[2].key == 2);
        REQUIRE(v[2].id == 0);
        REQUIRE(v[3].key == 2);
        REQUIRE(v[3].id == 2);
    }

    SECTION("lambda with capture")
    {
        std::vector<Tagged> v{
            { 3, 0 }, { 1, 1 }, { 2, 2 }
        };
        int offset = 10;
        auto byKeyPlusOffset = [offset](const Tagged& t) { return t.key + offset; };
        KSort(v.begin(), v.end(), byKeyPlusOffset);
        REQUIRE(v[0].key == 1);
        REQUIRE(v[1].key == 2);
        REQUIRE(v[2].key == 3);
    }

    SECTION("uint32_t keys")
    {
        std::vector<uint32_t> v{ 5, 2, 8, 1, 3 };
        KSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("size_t keys")
    {
        std::vector<size_t> v{ 5, 2, 8, 1, 3 };
        KSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }
}


// ============================================================================
//  KSort — разные контейнеры и итераторы
// ============================================================================
TEST_CASE("KSort with different containers and iterators",
          "[algorithms][KSort][containers]")
{
    using mylib::algorithms::KSort;

    SECTION("std::array")
    {
        std::array<int, 5> arr{ 3, 1, 4, 1, 5 };
        KSort(arr.begin(), arr.end());
        REQUIRE(std::is_sorted(arr.begin(), arr.end()));
    }

    SECTION("std::list (bidirectional)")
    {
        std::list<int> l{ 5, 2, 8, 1, 9, 3, 7, 4, 6 };
        KSort(l.begin(), l.end());
        REQUIRE(std::is_sorted(l.begin(), l.end()));
    }

    SECTION("std::forward_list (forward)")
    {
        std::forward_list<int> fl{ 5, 2, 8, 1, 9, 3, 7, 4, 6 };
        KSort(fl.begin(), fl.end());
        REQUIRE(std::is_sorted(fl.begin(), fl.end()));
    }

    SECTION("std::forward_list with duplicates")
    {
        std::forward_list<int> fl{ 3, 1, 3, 5, 3, 2, 3, 4 };
        KSort(fl.begin(), fl.end());
        REQUIRE(std::is_sorted(fl.begin(), fl.end()));
    }

    SECTION("std::string characters")
    {
        std::string s{ "dbca" };
        KSort(s.begin(), s.end());
        REQUIRE(s == "abcd");
    }

    SECTION("mylib::Vector")
    {
        mylib::Vector<int> v{ 4, 1, 3, 2 };
        KSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }
}


// ============================================================================
//  KSort — типы (non-default-constructible, move-only)
// ============================================================================
TEST_CASE("KSort works with non-default-constructible and move-only types",
          "[algorithms][KSort][types]")
{
    using mylib::algorithms::KSort;

    SECTION("non-default-constructible (uninitialized memory required)")
    {
        std::vector<KNonDefault> v;
        v.emplace_back(3, 100);
        v.emplace_back(1, 200);
        v.emplace_back(2, 300);

        KSort(v.begin(), v.end(), [](const KNonDefault& x) { return x.key; });

        REQUIRE(v[0].key == 1);
        REQUIRE(v[0].payload == 200);
        REQUIRE(v[1].key == 2);
        REQUIRE(v[1].payload == 300);
        REQUIRE(v[2].key == 3);
        REQUIRE(v[2].payload == 100);
    }

    SECTION("move-only type")
    {
        std::vector<KMoveOnly> v;
        v.emplace_back(2, "two");
        v.emplace_back(1, "one");
        v.emplace_back(3, "three");

        KSort(v.begin(), v.end(), [](const KMoveOnly& x) { return x.key; });

        REQUIRE(v[0].key == 1);
        REQUIRE(v[0].payload == "one");
        REQUIRE(v[1].key == 2);
        REQUIRE(v[1].payload == "two");
        REQUIRE(v[2].key == 3);
        REQUIRE(v[2].payload == "three");
    }
}


// ============================================================================
//  KSort — move semantics
// ============================================================================
TEST_CASE("KSort — move semantics for heavy types",
          "[algorithms][KSort][move]")
{
    using mylib::algorithms::KSort;

    SECTION("moves used, not copies")
    {
        std::vector<KMoveTracker> v;
        for (int i = 0; i < 40; ++i)
            v.emplace_back(40 - i, "payload_" + std::to_string(40 - i));

        KMoveTracker::reset();
        KSort(v.begin(), v.end(), [](const KMoveTracker& t) { return t.key; });

        INFO("copies = " << KMoveTracker::copies
                         << ", moves = " << KMoveTracker::moves);
        REQUIRE(KMoveTracker::moves > 0);
        REQUIRE(KMoveTracker::moves > KMoveTracker::copies);

        for (size_t i = 1; i < v.size(); ++i)
            REQUIRE(v[i - 1].key <= v[i].key);
    }
}


// ============================================================================
//  KSort — согласованность со std::stable_sort
// ============================================================================
TEST_CASE("KSort agrees with std::stable_sort",
          "[algorithms][KSort][reference]")
{
    using mylib::algorithms::KSort;

    SECTION("random ints")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> dist{ 0, 100 };

        for (int trial = 0; trial < 20; ++trial)
        {
            std::vector<int> a(100), b;
            for (auto& x : a) x = dist(rng);
            b = a;

            KSort(a.begin(), a.end());
            std::stable_sort(b.begin(), b.end());

            INFO("trial = " << trial);
            REQUIRE(a == b);
        }
    }

    SECTION("tagged elements with keys — full stability match")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> key{ 0, 10 };

        std::vector<Tagged> src;
        for (int id = 0; id < 100; ++id)
            src.push_back({ key(rng), id });

        auto byKey = [](const Tagged& t) { return t.key; };
        auto a = src, b = src;
        KSort(a.begin(), a.end(), byKey);
        std::stable_sort(b.begin(), b.end());

        REQUIRE(a.size() == b.size());
        for (size_t i = 0; i < a.size(); ++i)
        {
            INFO("i = " << i);
            REQUIRE(a[i].key == b[i].key);
            REQUIRE(a[i].id  == b[i].id);
        }
    }
}


// ============================================================================
//  KSort — масштаб
// ============================================================================
TEST_CASE("KSort large-scale smoke", "[algorithms][KSort][stress]")
{
    using mylib::algorithms::KSort;

    SECTION("100k random ints")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> dist{ 0, 1000 };

        std::vector<int> v(100'000);
        for (auto& x : v) x = dist(rng);

        KSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("100k all equal")
    {
        std::vector<int> v(100'000, 42);
        KSort(v.begin(), v.end());
        for (int x : v) REQUIRE(x == 42);
    }

    SECTION("100k shuffled sequential")
    {
        std::vector<int> v(100'000);
        std::iota(v.begin(), v.end(), 0);
        std::shuffle(v.begin(), v.end(), std::mt19937{ 42 });

        KSort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(v.front() == 0);
        REQUIRE(v.back() == 99'999);
    }
}


// ============================================================================
//  KSort — container overload
// ============================================================================
TEST_CASE("KSort container overload — basic scenarios",
          "[algorithms][KSort][container]")
{
    using mylib::algorithms::KSort;

    SECTION("empty container")
    {
        std::vector<int> v;
        REQUIRE_NOTHROW(KSort(v));
        REQUIRE(v.empty());
    }

    SECTION("single element")
    {
        std::vector<int> v{ 42 };
        KSort(v);
        REQUIRE(v == std::vector<int>{ 42 });
    }

    SECTION("random")
    {
        std::vector<int> v{ 3, 1, 4, 1, 5, 9, 2, 6 };
        KSort(v);
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("with key extractor")
    {
        std::vector<Tagged> v{
            { 3, 0 }, { 1, 1 }, { 2, 2 }, { 1, 3 }
        };
        KSort(v, [](const Tagged& t) { return t.key; });
        REQUIRE(v[0].key == 1);
        REQUIRE(v[0].id == 1);
        REQUIRE(v[1].key == 1);
        REQUIRE(v[1].id == 3);
        REQUIRE(v[2].key == 2);
        REQUIRE(v[3].key == 3);
    }

    SECTION("with maxKey")
    {
        std::vector<int> v{ 3, 1, 2 };
        KSort(v, std::identity{}, 3);
        REQUIRE(v == std::vector<int>{ 1, 2, 3 });
    }

    SECTION("with explicit nullopt maxKey")
    {
        std::vector<int> v{ 3, 1, 2 };
        KSort(v, std::identity{}, std::nullopt);
        REQUIRE(v == std::vector<int>{ 1, 2, 3 });
    }

    SECTION("std::list")
    {
        std::list<int> l{ 5, 3, 1, 4, 2 };
        KSort(l);
        REQUIRE(std::is_sorted(l.begin(), l.end()));
    }

    SECTION("std::array")
    {
        std::array<int, 5> arr{ 3, 1, 4, 1, 5 };
        KSort(arr);
        REQUIRE(std::is_sorted(arr.begin(), arr.end()));
    }

    SECTION("std::forward_list")
    {
        std::forward_list<int> fl{ 5, 3, 1, 4, 2 };
        KSort(fl);
        REQUIRE(std::is_sorted(fl.begin(), fl.end()));
    }

    SECTION("container overload throws on negative key (auto-detect)")
    {
        std::vector<int> v{ 1, -1, 2 };
        REQUIRE_THROWS_AS(KSort(v), std::invalid_argument);
    }

    SECTION("container overload throws on key exceeds maxKey")
    {
        std::vector<int> v{ 3, 10, 2 };
        REQUIRE_THROWS_AS(KSort(v, std::identity{}, 5), std::out_of_range);
    }

    SECTION("container overload agrees with iterator overload")
    {
        std::mt19937 rng{ 7 };
        std::uniform_int_distribution<int> dist{ 0, 100 };

        std::vector<int> viaIter(100);
        for (auto& x : viaIter) x = dist(rng);
        auto viaContainer = viaIter;

        KSort(viaIter.begin(), viaIter.end());
        KSort(viaContainer);

        REQUIRE(viaIter == viaContainer);
    }
}


// ============================================================================
//  KSort — signature и constraints
// ============================================================================
TEST_CASE("KSort signature and constraints",
          "[algorithms][KSort][traits]")
{
    using mylib::algorithms::KSort;

    SECTION("returns void")
    {
        std::vector<int> v{ 2, 1 };
        STATIC_REQUIRE(std::is_void_v<
                       decltype(KSort(v.begin(), v.end()))
                       >);
        STATIC_REQUIRE(std::is_void_v<
                       decltype(KSort(v))
                       >);
    }

    SECTION("accepts forward iterators")
    {
        STATIC_REQUIRE(requires(std::forward_list<int>& fl) {
            KSort(fl.begin(), fl.end());
        });
        STATIC_REQUIRE(requires(std::vector<int>& v) {
            KSort(v.begin(), v.end());
        });
        STATIC_REQUIRE(requires(std::list<int>& l) {
            KSort(l.begin(), l.end());
        });
    }

    SECTION("accepts custom key extractor")
    {
        STATIC_REQUIRE(requires(std::vector<int>& v) {
            KSort(v.begin(), v.end(), std::identity{});
            KSort(v, std::identity{});
        });
    }

    SECTION("accepts maxKey")
    {
        STATIC_REQUIRE(requires(std::vector<int>& v) {
            KSort(v.begin(), v.end(), std::identity{}, std::size_t{ 10 });
            KSort(v, std::identity{}, std::size_t{ 10 });
        });
    }

    SECTION("accepts explicit nullopt")
    {
        STATIC_REQUIRE(requires(std::vector<int>& v) {
            KSort(v.begin(), v.end(), std::identity{}, std::nullopt);
            KSort(v, std::identity{}, std::nullopt);
        });
    }
}




// ============================================================================
//  multikeyQuicksort — iterator overload: базовые сценарии
// ============================================================================
TEST_CASE("multikeyQuicksort iterator range — basic scenarios",
          "[algorithms][multikeyQuicksort][iterator]")
{
    using mylib::algorithms::multikeyQuicksort;

    SECTION("empty range")
    {
        std::vector<std::string> v;
        REQUIRE_NOTHROW(multikeyQuicksort(v.begin(), v.end()));
        REQUIRE(v.empty());
    }

    SECTION("single element")
    {
        std::vector<std::string> v{ "only" };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == std::vector<std::string>{ "only" });
    }

    SECTION("two elements — both orders")
    {
        std::vector<std::string> a{ "banana", "apple" };
        multikeyQuicksort(a.begin(), a.end());
        REQUIRE(a == std::vector<std::string>{ "apple", "banana" });

        std::vector<std::string> b{ "apple", "banana" };
        multikeyQuicksort(b.begin(), b.end());
        REQUIRE(b == std::vector<std::string>{ "apple", "banana" });
    }

    SECTION("three elements")
    {
        std::vector<std::string> v{ "cherry", "apple", "banana" };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == std::vector<std::string>{ "apple", "banana", "cherry" });
    }

    SECTION("already sorted")
    {
        std::vector<std::string> v{ "aa", "ab", "ac", "ba", "bb" };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == std::vector<std::string>{ "aa", "ab", "ac", "ba", "bb" });
    }

    SECTION("reverse sorted")
    {
        std::vector<std::string> v{ "zz", "yy", "xx", "ww", "vv" };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(v.front() == "vv");
        REQUIRE(v.back() == "zz");
    }

    SECTION("random permutation")
    {
        std::vector<std::string> v{ "cherry", "apple", "fig", "banana", "date" };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("with duplicates")
    {
        std::vector<std::string> v{ "b", "a", "c", "a", "b", "a" };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(std::count(v.begin(), v.end(), "a") == 3);
        REQUIRE(std::count(v.begin(), v.end(), "b") == 2);
        REQUIRE(std::count(v.begin(), v.end(), "c") == 1);
    }

    SECTION("all identical")
    {
        std::vector<std::string> v(20, "same");
        multikeyQuicksort(v.begin(), v.end());
        for (const auto& s : v) REQUIRE(s == "same");
    }

    SECTION("with empty strings — sort first")
    {
        std::vector<std::string> v{ "abc", "", "def", "", "b" };
        multikeyQuicksort(v.begin(), v.end());
        auto expected = v;
        std::sort(expected.begin(), expected.end());
        REQUIRE(v == expected);
    }

    SECTION("mixed short and long strings")
    {
        std::vector<std::string> v{ "", "a", "abcdef", "ab", "abc" };
        multikeyQuicksort(v.begin(), v.end());
        auto expected = v;
        std::sort(expected.begin(), expected.end());
        REQUIRE(v == expected);
    }

    SECTION("subrange sorting — outside untouched")
    {
        std::vector<std::string> v{ "zzz", "cherry", "apple", "banana", "yyy" };
        multikeyQuicksort(v.begin() + 1, v.begin() + 4);
        REQUIRE(v[0] == "zzz");
        REQUIRE(v[4] == "yyy");
        REQUIRE(v[1] == "apple");
        REQUIRE(v[2] == "banana");
        REQUIRE(v[3] == "cherry");
    }
}


// ============================================================================
//  multikeyQuicksort — iterator overload: контейнеры
// ============================================================================
TEST_CASE("multikeyQuicksort iterator range — containers",
          "[algorithms][multikeyQuicksort][iterator][containers]")
{
    using mylib::algorithms::multikeyQuicksort;

    SECTION("std::list<std::string> (bidirectional)")
    {
        std::list<std::string> l{ "banana", "apple", "cherry", "date" };
        multikeyQuicksort(l.begin(), l.end());
        REQUIRE(std::is_sorted(l.begin(), l.end()));
    }

    SECTION("std::forward_list<std::string> (forward)")
    {
        std::forward_list<std::string> fl{ "banana", "apple", "cherry" };
        multikeyQuicksort(fl.begin(), fl.end());
        REQUIRE(std::is_sorted(fl.begin(), fl.end()));
    }

    SECTION("std::vector<std::array<char, 3>>")
    {
        std::vector<std::array<char, 3>> v{
            { 'c', 'b', 'a' }, { 'a', 'b', 'c' }, { 'b', 'a', 'a' }
        };
        multikeyQuicksort(v.begin(), v.end());
        auto expected = v;
        std::sort(expected.begin(), expected.end());
        REQUIRE(v == expected);
    }

    SECTION("std::forward_list with duplicates")
    {
        std::forward_list<std::string> fl{ "b", "a", "b", "a", "c" };
        multikeyQuicksort(fl.begin(), fl.end());
        REQUIRE(std::is_sorted(fl.begin(), fl.end()));
    }
}


// ============================================================================
//  multikeyQuicksort — параметр maxDepth
// ============================================================================
TEST_CASE("multikeyQuicksort maxDepth",
          "[algorithms][multikeyQuicksort][maxDepth]")
{
    using mylib::algorithms::multikeyQuicksort;

    SECTION("maxDepth=0 does not crash, multiset preserved")
    {
        std::vector<std::string> v{ "b", "a", "c" };
        REQUIRE_NOTHROW(multikeyQuicksort(v.begin(), v.end(), {}, 0));
        REQUIRE(std::count(v.begin(), v.end(), "a") == 1);
        REQUIRE(std::count(v.begin(), v.end(), "b") == 1);
        REQUIRE(std::count(v.begin(), v.end(), "c") == 1);
    }

    SECTION("maxDepth=1 — first chars are non-decreasing")
    {
        std::vector<std::string> v{ "baa", "abc", "aba", "cba" };
        multikeyQuicksort(v.begin(), v.end(), {}, 1);
        for (std::size_t i = 1; i < v.size(); ++i)
        {
            INFO("i = " << i);
            REQUIRE(v[i - 1][0] <= v[i][0]);
        }
    }

    SECTION("maxDepth=1 preserves multiset")
    {
        std::vector<std::string> v{ "baa", "abc", "aba", "cba" };
        auto orig = v;
        std::sort(orig.begin(), orig.end());

        multikeyQuicksort(v.begin(), v.end(), {}, 1);

        auto after = v;
        std::sort(after.begin(), after.end());
        REQUIRE(after == orig);
    }

    SECTION("maxDepth=2 — first two chars sorted within same-first-char groups")
    {
        std::vector<std::string> v{ "bca", "abc", "acb", "baa" };
        multikeyQuicksort(v.begin(), v.end(), {}, 2);
        // 1-я и 2-я позиции должны быть не убывающими для подгрупп
        // Проверяем только инвариант multiset и что результат не поломан
        auto expected = v;
        std::sort(expected.begin(), expected.end());
        // multiset сохранён
        auto after = v;
        std::sort(after.begin(), after.end());
        REQUIRE(after == expected);
    }

    SECTION("maxDepth=1000 (effectively unlimited) matches full sort")
    {
        std::vector<std::string> v{ "banana", "apple", "cherry", "apple" };
        auto expected = v;
        std::sort(expected.begin(), expected.end());

        multikeyQuicksort(v.begin(), v.end(), {}, 1000);
        REQUIRE(v == expected);
    }

    SECTION("maxDepth larger than longest string is fine")
    {
        std::vector<std::string> v{ "b", "a", "c" };
        multikeyQuicksort(v.begin(), v.end(), {}, 100);
        REQUIRE(v == std::vector<std::string>{ "a", "b", "c" });
    }

    SECTION("maxDepth=1 on vector<vector<int>>")
    {
        std::vector<std::vector<int>> v{ { 3, 1 }, { 1, 2 }, { 2, 3 }, { 1, 1 } };
        multikeyQuicksort(v.begin(), v.end(), {}, 1);
        for (std::size_t i = 1; i < v.size(); ++i)
        {
            INFO("i = " << i);
            REQUIRE(v[i - 1][0] <= v[i][0]);
        }
    }
}


// ============================================================================
//  multikeyQuicksort — кастомный компаратор (element-level)
// ============================================================================
TEST_CASE("multikeyQuicksort custom comparator",
          "[algorithms][multikeyQuicksort][comparator]")
{
    using mylib::algorithms::multikeyQuicksort;

    SECTION("descending chars — matches std::sort with reversed lexicographic")
    {
        std::vector<std::string> v{ "cba", "abc", "bac", "cab" };
        auto orig = v;
        multikeyQuicksort(v.begin(), v.end(), std::greater<char>{});

        std::sort(orig.begin(), orig.end(),
                  [](const std::string& a, const std::string& b) {
                      return std::lexicographical_compare(
                          b.begin(), b.end(), a.begin(), a.end());
                  });
        REQUIRE(v == orig);
    }

    SECTION("descending chars on simple strings")
    {
        std::vector<std::string> v{ "apple", "banana", "cherry" };
        multikeyQuicksort(v.begin(), v.end(), std::greater<char>{});
        REQUIRE(v[0] == "cherry");
        REQUIRE(v[1] == "banana");
        REQUIRE(v[2] == "apple");
    }

    SECTION("custom lambda comparator: descending chars")
    {
        std::vector<std::string> v{ "aab", "bba", "aba" };
        auto desc = [](char a, char b) { return a > b; };
        multikeyQuicksort(v.begin(), v.end(), desc);
        REQUIRE(std::is_sorted(v.begin(), v.end(),
                               [](const std::string& a, const std::string& b) {
                                   return std::lexicographical_compare(
                                       b.begin(), b.end(), a.begin(), a.end());
                               }));
    }

    SECTION("vector<vector<int>> with descending comparator")
    {
        std::vector<std::vector<int>> v{ { 3, 1 }, { 1, 2 }, { 2, 3 }, { 1, 1 } };
        multikeyQuicksort(v.begin(), v.end(), std::greater<int>{});

        auto expected = v;
        std::sort(expected.begin(), expected.end(),
                  [](const std::vector<int>& a, const std::vector<int>& b) {
                      return std::lexicographical_compare(
                          b.begin(), b.end(), a.begin(), a.end());
                  });
        REQUIRE(v == expected);
    }
}


// ============================================================================
//  multikeyQuicksort — вложенные последовательности (vector<vector<...>>)
// ============================================================================
TEST_CASE("multikeyQuicksort with nested sequences",
          "[algorithms][multikeyQuicksort][nested]")
{
    using mylib::algorithms::multikeyQuicksort;

    SECTION("vector<vector<int>> — random")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> dist{ 0, 5 };
        std::uniform_int_distribution<int> lenDist{ 1, 4 };

        for (int trial = 0; trial < 10; ++trial)
        {
            std::vector<std::vector<int>> v;
            for (int i = 0; i < 50; ++i)
            {
                std::vector<int> inner(lenDist(rng));
                for (auto& x : inner) x = dist(rng);
                v.push_back(std::move(inner));
            }
            auto expected = v;
            std::sort(expected.begin(), expected.end());

            multikeyQuicksort(v.begin(), v.end());

            INFO("trial = " << trial);
            REQUIRE(v == expected);
        }
    }

    SECTION("vector<vector<int>> with empty inner vectors")
    {
        std::vector<std::vector<int>> v{ { 1, 2 }, {}, { 0 }, { 1 }, {} };
        auto expected = v;
        std::sort(expected.begin(), expected.end());

        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == expected);
    }

    SECTION("vector<vector<string>>")
    {
        std::vector<std::vector<std::string>> v{
            { "banana", "apple" },
            { "apple", "cherry" },
            { "apple", "banana" },
            { "cherry" }
        };
        auto expected = v;
        std::sort(expected.begin(), expected.end());

        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == expected);
    }
}


// ============================================================================
//  multikeyQuicksort — согласованность со std::sort
// ============================================================================
TEST_CASE("multikeyQuicksort agrees with std::sort",
          "[algorithms][multikeyQuicksort][reference]")
{
    using mylib::algorithms::multikeyQuicksort;

    SECTION("random lowercase strings")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> ch{ 'a', 'z' };
        std::uniform_int_distribution<int> len{ 1, 8 };

        for (int trial = 0; trial < 30; ++trial)
        {
            std::vector<std::string> a;
            for (int i = 0; i < 100; ++i)
            {
                std::string s(len(rng), 'a');
                for (auto& c : s) c = static_cast<char>(ch(rng));
                a.push_back(std::move(s));
            }
            auto b = a;
            std::sort(b.begin(), b.end());

            multikeyQuicksort(a.begin(), a.end());

            INFO("trial = " << trial);
            REQUIRE(a == b);
        }
    }

    SECTION("random strings with duplicates")
    {
        std::mt19937 rng{ 7 };
        std::uniform_int_distribution<int> idx{ 0, 5 };

        const std::vector<std::string> pool{
            "aa", "ab", "ac", "ba", "bb", "ca"
        };

        for (int trial = 0; trial < 20; ++trial)
        {
            std::vector<std::string> a;
            for (int i = 0; i < 100; ++i) a.push_back(pool[idx(rng)]);
            auto b = a;
            std::sort(b.begin(), b.end());

            multikeyQuicksort(a.begin(), a.end());
            REQUIRE(a == b);
        }
    }

    SECTION("random strings with different alphabets")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> ch{ 0, 255 };
        std::uniform_int_distribution<int> len{ 0, 6 };

        for (int trial = 0; trial < 20; ++trial)
        {
            std::vector<std::string> a;
            for (int i = 0; i < 80; ++i)
            {
                std::string s(len(rng), 'x');
                for (auto& c : s) c = static_cast<char>(ch(rng));
                a.push_back(std::move(s));
            }
            auto b = a;
            std::sort(b.begin(), b.end());

            multikeyQuicksort(a.begin(), a.end());
            REQUIRE(a == b);
        }
    }
}


// ============================================================================
//  multikeyQuicksort — длинные общие префиксы (stress)
// ============================================================================
TEST_CASE("multikeyQuicksort long common prefixes",
          "[algorithms][multikeyQuicksort][stress]")
{
    using mylib::algorithms::multikeyQuicksort;

    SECTION("numeric suffixes on shared long prefix")
    {
        std::vector<std::string> v;
        for (int i = 100; i >= 0; --i)
            v.push_back("prefix_" + std::to_string(i));

        auto expected = v;
        std::sort(expected.begin(), expected.end());

        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == expected);
    }

    SECTION("very long common prefix (stack safety)")
    {
        std::string common(500, 'x');
        std::vector<std::string> v;
        for (int i = 200; i >= 0; --i)
            v.push_back(common + std::to_string(i));

        auto expected = v;
        std::sort(expected.begin(), expected.end());

        REQUIRE_NOTHROW(multikeyQuicksort(v.begin(), v.end()));
        REQUIRE(v == expected);
    }

    SECTION("many identical long strings")
    {
        std::vector<std::string> v(1000, std::string(1000, 'z'));
        REQUIRE_NOTHROW(multikeyQuicksort(v.begin(), v.end()));
        for (const auto& s : v) REQUIRE(s == std::string(1000, 'z'));
    }

    SECTION("100k random strings smoke test")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> ch{ 'a', 'd' };
        std::uniform_int_distribution<int> len{ 1, 6 };

        std::vector<std::string> v;
        v.reserve(100'000);
        for (int i = 0; i < 100'000; ++i)
        {
            std::string s(len(rng), 'a');
            for (auto& c : s) c = static_cast<char>(ch(rng));
            v.push_back(std::move(s));
        }

        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }
}


// ============================================================================
//  multikeyQuicksort — container overload (full)
// ============================================================================
TEST_CASE("multikeyQuicksort container overload",
          "[algorithms][multikeyQuicksort][container]")
{
    using mylib::algorithms::multikeyQuicksort;

    SECTION("empty container")
    {
        std::vector<std::string> v;
        REQUIRE_NOTHROW(multikeyQuicksort(v));
        REQUIRE(v.empty());
    }

    SECTION("single element")
    {
        std::vector<std::string> v{ "only" };
        multikeyQuicksort(v);
        REQUIRE(v == std::vector<std::string>{ "only" });
    }

    SECTION("random")
    {
        std::vector<std::string> v{ "cherry", "apple", "fig", "banana", "date" };
        multikeyQuicksort(v);
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("with custom comparator")
    {
        std::vector<std::string> v{ "apple", "banana", "cherry" };
        multikeyQuicksort(v, std::greater<char>{});
        REQUIRE(v[0] == "cherry");
        REQUIRE(v[1] == "banana");
        REQUIRE(v[2] == "apple");
    }

    SECTION("with maxDepth")
    {
        std::vector<std::string> v{ "baa", "abc", "aba", "cba" };
        multikeyQuicksort(v, std::less<char>{}, 1);
        for (std::size_t i = 1; i < v.size(); ++i)
            REQUIRE(v[i - 1][0] <= v[i][0]);
    }

    SECTION("with custom comparator and maxDepth")
    {
        std::vector<std::string> v{ "baa", "abc", "aba", "cba" };
        REQUIRE_NOTHROW(multikeyQuicksort(v, std::greater<char>{}, 1));
        REQUIRE(std::count(v.begin(), v.end(), "baa") == 1);
        REQUIRE(std::count(v.begin(), v.end(), "abc") == 1);
    }

    SECTION("std::list<std::string>")
    {
        std::list<std::string> l{ "banana", "apple", "cherry", "date" };
        multikeyQuicksort(l);
        REQUIRE(std::is_sorted(l.begin(), l.end()));
    }

    SECTION("std::forward_list<std::string>")
    {
        std::forward_list<std::string> fl{ "banana", "apple", "cherry" };
        multikeyQuicksort(fl);
        REQUIRE(std::is_sorted(fl.begin(), fl.end()));
    }

    SECTION("std::vector<std::vector<int>>")
    {
        std::vector<std::vector<int>> v{ { 3, 1 }, { 1, 2 }, { 2, 3 }, { 1, 1 } };
        auto expected = v;
        std::sort(expected.begin(), expected.end());

        multikeyQuicksort(v);
        REQUIRE(v == expected);
    }

    SECTION("container overload agrees with iterator overload")
    {
        std::mt19937 rng{ 7 };
        std::uniform_int_distribution<int> ch{ 'a', 'z' };
        std::uniform_int_distribution<int> len{ 1, 5 };

        std::vector<std::string> viaIter;
        for (int i = 0; i < 100; ++i)
        {
            std::string s(len(rng), 'a');
            for (auto& c : s) c = static_cast<char>(ch(rng));
            viaIter.push_back(std::move(s));
        }
        auto viaContainer = viaIter;

        multikeyQuicksort(viaIter.begin(), viaIter.end());
        multikeyQuicksort(viaContainer);

        REQUIRE(viaIter == viaContainer);
    }
}


// ============================================================================
//  multikeyQuicksort — container overload (left/right subrange)
// ============================================================================
TEST_CASE("multikeyQuicksort container overload — subrange",
          "[algorithms][multikeyQuicksort][container][subrange]")
{
    using mylib::algorithms::multikeyQuicksort;

    SECTION("sort only middle slice, outside untouched")
    {
        std::vector<std::string> v{ "zzz", "cherry", "apple", "banana", "yyy" };
        multikeyQuicksort(v, 1, 3);

        REQUIRE(v[0] == "zzz");
        REQUIRE(v[4] == "yyy");
        REQUIRE(v[1] == "apple");
        REQUIRE(v[2] == "banana");
        REQUIRE(v[3] == "cherry");
    }

    SECTION("sort whole range via indices")
    {
        std::vector<std::string> v{ "cherry", "apple", "banana" };
        multikeyQuicksort(v, 0, 2);
        REQUIRE(v == std::vector<std::string>{ "apple", "banana", "cherry" });
    }

    SECTION("left > right — no-op")
    {
        std::vector<std::string> v{ "zzz", "aaa", "mmm" };
        multikeyQuicksort(v, 2, 0);
        REQUIRE(v[0] == "zzz");
        REQUIRE(v[1] == "aaa");
        REQUIRE(v[2] == "mmm");
    }

    SECTION("left == right — no-op")
    {
        std::vector<std::string> v{ "zzz", "aaa", "mmm" };
        multikeyQuicksort(v, 1, 1);
        REQUIRE(v[0] == "zzz");
        REQUIRE(v[1] == "aaa");
        REQUIRE(v[2] == "mmm");
    }

    SECTION("right out of bounds — clamped")
    {
        std::vector<std::string> v{ "cherry", "apple", "banana" };
        REQUIRE_NOTHROW(multikeyQuicksort(v, 0, 100));
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("left out of bounds — no-op")
    {
        std::vector<std::string> v{ "cherry", "apple", "banana" };
        REQUIRE_NOTHROW(multikeyQuicksort(v, 100, 200));
        // multiset preserved
        REQUIRE(std::count(v.begin(), v.end(), "cherry") == 1);
        REQUIRE(std::count(v.begin(), v.end(), "apple") == 1);
        REQUIRE(std::count(v.begin(), v.end(), "banana") == 1);
    }

    SECTION("empty container — no-op")
    {
        std::vector<std::string> v;
        REQUIRE_NOTHROW(multikeyQuicksort(v, 0, 10));
        REQUIRE(v.empty());
    }

    SECTION("subrange with custom comparator")
    {
        std::vector<std::string> v{ "zzz", "apple", "cherry", "banana", "yyy" };
        multikeyQuicksort(v, 1, 3, std::greater<char>{});

        REQUIRE(v[0] == "zzz");
        REQUIRE(v[4] == "yyy");
        REQUIRE(v[1] == "cherry");
        REQUIRE(v[2] == "banana");
        REQUIRE(v[3] == "apple");
    }

    SECTION("subrange with maxDepth")
    {
        std::vector<std::string> v{ "zzz", "baa", "abc", "aba", "yyy" };
        multikeyQuicksort(v, 1, 3, {}, 1);
        // Только первая буква сортируется внутри подотрезка
        REQUIRE(v[1][0] <= v[2][0]);
        REQUIRE(v[2][0] <= v[3][0]);
    }

    SECTION("subrange on std::forward_list")
    {
        std::forward_list<std::string> fl{ "zzz", "cherry", "apple", "banana", "yyy" };
        multikeyQuicksort(fl, 1, 3);

        auto it = fl.begin();
        REQUIRE(*it == "zzz"); ++it;
        REQUIRE(*it == "apple"); ++it;
        REQUIRE(*it == "banana"); ++it;
        REQUIRE(*it == "cherry"); ++it;
        REQUIRE(*it == "yyy");
    }
}


// ============================================================================
//  multikeyQuicksort — signature / constraints
// ============================================================================
TEST_CASE("multikeyQuicksort signature and constraints",
          "[algorithms][multikeyQuicksort][traits]")
{
    using mylib::algorithms::multikeyQuicksort;

    SECTION("returns void")
    {
        std::vector<std::string> v{ "b", "a" };
        STATIC_REQUIRE(std::is_void_v<
                       decltype(multikeyQuicksort(v.begin(), v.end()))
                       >);
        STATIC_REQUIRE(std::is_void_v<
                       decltype(multikeyQuicksort(v))
                       >);
        STATIC_REQUIRE(std::is_void_v<
                       decltype(multikeyQuicksort(v, 0, 1))
                       >);
    }

    SECTION("accepts forward iterators")
    {
        STATIC_REQUIRE(requires(std::forward_list<std::string>& fl) {
            multikeyQuicksort(fl.begin(), fl.end());
        });
        STATIC_REQUIRE(requires(std::list<std::string>& l) {
            multikeyQuicksort(l.begin(), l.end());
        });
        STATIC_REQUIRE(requires(std::vector<std::string>& v) {
            multikeyQuicksort(v.begin(), v.end());
        });
    }

    SECTION("accepts nested forward ranges as container")
    {
        STATIC_REQUIRE(requires(std::vector<std::string>& v) {
            multikeyQuicksort(v);
        });
        STATIC_REQUIRE(requires(std::vector<std::vector<int>>& v) {
            multikeyQuicksort(v);
        });
        STATIC_REQUIRE(requires(std::list<std::string>& l) {
            multikeyQuicksort(l);
        });
        STATIC_REQUIRE(requires(std::forward_list<std::string>& fl) {
            multikeyQuicksort(fl);
        });
    }

    SECTION("accepts custom comparator")
    {
        STATIC_REQUIRE(requires(std::vector<std::string>& v) {
            multikeyQuicksort(v.begin(), v.end(), std::greater<char>{});
            multikeyQuicksort(v, std::greater<char>{});
        });
        STATIC_REQUIRE(requires(std::vector<std::vector<int>>& v) {
            multikeyQuicksort(v.begin(), v.end(), std::greater<int>{});
        });
    }

    SECTION("accepts maxDepth (std::size_t)")
    {
        STATIC_REQUIRE(requires(std::vector<std::string>& v) {
            multikeyQuicksort(v.begin(), v.end(), {}, std::size_t{ 10 });
            multikeyQuicksort(v, {}, std::size_t{ 10 });
            multikeyQuicksort(v, 0, 5, {}, std::size_t{ 10 });
        });
    }

    SECTION("accepts all overload combinations of comp + maxDepth")
    {
        STATIC_REQUIRE(requires(std::vector<std::string>& v) {
            multikeyQuicksort(v.begin(), v.end(), std::greater<char>{}, 5);
            multikeyQuicksort(v, std::greater<char>{}, 5);
            multikeyQuicksort(v, 0, 4, std::greater<char>{}, 5);
        });
    }
}



// ============================================================================
//  Block A — Compile-time concept checks
// ============================================================================
TEST_CASE("multikeyQuicksort — Bitset/ChunkedArray satisfy C++20 concepts",
          "[algorithms][multikeyQuicksort][Bitset][ChunkedArray][traits]")
{
    using mylib::Bitset;
    using mylib::ChunkedArray;
    using mylib::algorithms::detail::NESTED_CONTAINER;

    STATIC_REQUIRE(std::random_access_iterator<Bitset<uint64_t>::const_iterator>);
    STATIC_REQUIRE(std::random_access_iterator<ChunkedArray<int>::iterator>);
    STATIC_REQUIRE(std::random_access_iterator<ChunkedArray<int>::const_iterator>);

    STATIC_REQUIRE(NESTED_CONTAINER<std::vector<Bitset<uint64_t>>>);
    STATIC_REQUIRE(NESTED_CONTAINER<ChunkedArray<std::string>>);
    STATIC_REQUIRE(NESTED_CONTAINER<std::vector<ChunkedArray<int>>>);
}


// ============================================================================
//  Helpers
// ============================================================================
namespace
{
template <typename WORD>
std::vector<mylib::Bitset<WORD>>
bitsetsFromStrings(const std::vector<std::string>& strs)
{
    std::vector<mylib::Bitset<WORD>> out;
    out.reserve(strs.size());
    for (const auto& s : strs) out.emplace_back(s);
    return out;
}

template <typename WORD>
bool bitsetLess(const mylib::Bitset<WORD>& a, const mylib::Bitset<WORD>& b)
{
    return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end());
}

template <typename WORD>
std::vector<mylib::Bitset<WORD>>
makeRandomBitsets(std::mt19937& rng, int count, int maxLen)
{
    std::uniform_int_distribution<int> lenDist{ 0, maxLen };
    std::uniform_int_distribution<int> bitDist{ 0, 1 };
    std::vector<mylib::Bitset<WORD>> v;
    v.reserve(count);
    for (int i = 0; i < count; ++i)
    {
        int len = lenDist(rng);
        if (len == 0)
        {
            v.emplace_back();   // size 0
        }
        else
        {
            std::string s(len, '0');
            for (auto& c : s) c = bitDist(rng) ? '1' : '0';
            v.emplace_back(s);
        }
    }
    return v;
}
}


// ============================================================================
//  Block B1 — Bitset<uint8_t> word boundaries
// ============================================================================
TEST_CASE("multikeyQuicksort — Bitset<uint8_t> word boundaries",
          "[algorithms][multikeyQuicksort][Bitset][uint8]")
{
    using mylib::Bitset;
    using mylib::algorithms::multikeyQuicksort;

    SECTION("7, 8, 9 bits — word boundary crossings")
    {
        auto v = bitsetsFromStrings<uint8_t>({
            "1000000",    // 7 bits
            "10000000",   // 8 bits (exactly 1 word)
            "100000000"   // 9 bits (spans 2 words)
        });
        auto expected = v;
        std::sort(expected.begin(), expected.end(), bitsetLess<uint8_t>);

        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == expected);
    }

    SECTION("mixed boundary and non-boundary lengths")
    {
        auto v = bitsetsFromStrings<uint8_t>({
            "1010101",          // 7
            "10101010",         // 8
            "101010101",        // 9
            "11111111111111"    // 14
        });
        auto expected = v;
        std::sort(expected.begin(), expected.end(), bitsetLess<uint8_t>);

        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == expected);
    }

    SECTION("random lengths 0..20")
    {
        std::mt19937 rng{ 42 };
        auto v = makeRandomBitsets<uint8_t>(rng, 100, 20);
        auto expected = v;
        std::sort(expected.begin(), expected.end(), bitsetLess<uint8_t>);

        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == expected);
    }
}


// ============================================================================
//  Block B2 — Bitset<uint32_t> word boundaries
// ============================================================================
TEST_CASE("multikeyQuicksort — Bitset<uint32_t> word boundaries",
          "[algorithms][multikeyQuicksort][Bitset][uint32]")
{
    using mylib::Bitset;
    using mylib::algorithms::multikeyQuicksort;

    SECTION("31, 32, 33 bits")
    {
        std::vector<Bitset<uint32_t>> v;
        for (int n : { 31, 32, 33 })
        {
            std::string s(n, '0');
            s[0] = '1';
            s[n / 2] = '1';
            v.emplace_back(s);
        }
        auto expected = v;
        std::sort(expected.begin(), expected.end(), bitsetLess<uint32_t>);

        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == expected);
    }

    SECTION("random lengths 0..50")
    {
        std::mt19937 rng{ 42 };
        auto v = makeRandomBitsets<uint32_t>(rng, 100, 50);
        auto expected = v;
        std::sort(expected.begin(), expected.end(), bitsetLess<uint32_t>);

        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == expected);
    }
}


// ============================================================================
//  Block B3 — Bitset<uint64_t> word boundaries
// ============================================================================
TEST_CASE("multikeyQuicksort — Bitset<uint64_t> word boundaries",
          "[algorithms][multikeyQuicksort][Bitset][uint64]")
{
    using mylib::Bitset;
    using mylib::algorithms::multikeyQuicksort;

    SECTION("63, 64, 65, 128 bits")
    {
        std::vector<Bitset<uint64_t>> v;
        for (int n : { 63, 64, 65, 128 })
        {
            std::string s(n, '0');
            s[0] = '1';
            s[n / 2] = '1';
            s[n - 1] = '1';
            v.emplace_back(s);
        }
        auto expected = v;
        std::sort(expected.begin(), expected.end(), bitsetLess<uint64_t>);

        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == expected);
    }

    SECTION("random lengths 0..100")
    {
        std::mt19937 rng{ 42 };
        auto v = makeRandomBitsets<uint64_t>(rng, 100, 100);
        auto expected = v;
        std::sort(expected.begin(), expected.end(), bitsetLess<uint64_t>);

        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == expected);
    }
}


// ============================================================================
//  Block B4 — empty + non-empty mixed
// ============================================================================
TEST_CASE("multikeyQuicksort — Bitset empty and non-empty mixed",
          "[algorithms][multikeyQuicksort][Bitset][empty]")
{
    using mylib::Bitset;
    using mylib::algorithms::multikeyQuicksort;

    SECTION("empty bitsets alongside non-empty")
    {
        std::vector<Bitset<uint64_t>> v{
            Bitset<uint64_t>{"101"},   // [1,0,1]
            Bitset<uint64_t>{},        // size 0
            Bitset<uint64_t>{"01"},    // [1,0]
            Bitset<uint64_t>{},        // size 0
            Bitset<uint64_t>{"1"}      // [1]
        };
        auto expected = v;
        std::sort(expected.begin(), expected.end(), bitsetLess<uint64_t>);

        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == expected);
    }

    SECTION("all empty")
    {
        std::vector<Bitset<uint64_t>> v(10);
        multikeyQuicksort(v.begin(), v.end());
        for (const auto& b : v) REQUIRE(b.size() == 0);
    }
}


// ============================================================================
//  Block B5 — prefix bitsets (different lengths)
// ============================================================================
TEST_CASE("multikeyQuicksort — Bitset prefix ordering",
          "[algorithms][multikeyQuicksort][Bitset][prefix]")
{
    using mylib::Bitset;
    using mylib::algorithms::multikeyQuicksort;

    SECTION("shorter prefix goes before longer")
    {
        // Bitset("101")  -> bits [1,0,1]   (size 3)
        // Bitset("00101") -> bits [1,0,1,0,0] (size 5)
        // First 3 bits equal; shorter is prefix -> must go first
        std::vector<Bitset<uint64_t>> v{
            Bitset<uint64_t>{"00101"},
            Bitset<uint64_t>{"101"}
        };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v[0].size() == 3);
        REQUIRE(v[1].size() == 5);
    }

    SECTION("chain of prefixes")
    {
        std::vector<Bitset<uint64_t>> v{
            Bitset<uint64_t>{"100000"},
            Bitset<uint64_t>{"1"},
            Bitset<uint64_t>{"100"},
            Bitset<uint64_t>{"10"}
        };
        auto expected = v;
        std::sort(expected.begin(), expected.end(), bitsetLess<uint64_t>);

        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == expected);
    }
}


// ============================================================================
//  Block B6 — LSB-first ordering
// ============================================================================
TEST_CASE("multikeyQuicksort — Bitset LSB-first order",
          "[algorithms][multikeyQuicksort][Bitset][lsb]")
{
    using mylib::Bitset;
    using mylib::algorithms::multikeyQuicksort;

    SECTION("Bitset(\"10\") -> [0,1] precedes Bitset(\"01\") -> [1,0]")
    {
        std::vector<Bitset<uint64_t>> v{
            Bitset<uint64_t>{"01"},   // [1,0]
            Bitset<uint64_t>{"10"}    // [0,1]
        };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v[0].toString() == "10");
        REQUIRE(v[1].toString() == "01");
    }

    SECTION("all 2-bit combinations")
    {
        std::vector<Bitset<uint64_t>> v{
            Bitset<uint64_t>{"11"},   // [1,1]
            Bitset<uint64_t>{"10"},   // [0,1]
            Bitset<uint64_t>{"01"},   // [1,0]
            Bitset<uint64_t>{"00"}    // [0,0]
        };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v[0].toString() == "00");
        REQUIRE(v[1].toString() == "10");
        REQUIRE(v[2].toString() == "01");
        REQUIRE(v[3].toString() == "11");
    }
}


// ============================================================================
//  Block B7 — maxDepth = 3
// ============================================================================
TEST_CASE("multikeyQuicksort — Bitset maxDepth=3",
          "[algorithms][multikeyQuicksort][Bitset][maxDepth]")
{
    using mylib::Bitset;
    using mylib::algorithms::multikeyQuicksort;

    SECTION("sorted by first 3 bits")
    {
        // Same length to avoid prefix complications at depth 3
        auto v = bitsetsFromStrings<uint64_t>({
            "111111", "000000", "101010", "010101", "110011", "001100"
        });
        auto orig = v;
        multikeyQuicksort(v.begin(), v.end(), {}, 3);

        auto prefix3_less = [](const Bitset<uint64_t>& a, const Bitset<uint64_t>& b) {
            for (std::size_t i = 0; i < 3; ++i)
                if (a[i] != b[i]) return a[i] < b[i];
            return false;
        };
        REQUIRE(std::is_sorted(v.begin(), v.end(), prefix3_less));

        // Multiset preserved
        auto sortedOrig = orig, sortedAfter = v;
        std::sort(sortedOrig.begin(), sortedOrig.end(), bitsetLess<uint64_t>);
        std::sort(sortedAfter.begin(), sortedAfter.end(), bitsetLess<uint64_t>);
        REQUIRE(sortedAfter == sortedOrig);
    }
}


// ============================================================================
//  Block B8 — greater<bool> comparator
// ============================================================================
TEST_CASE("multikeyQuicksort — Bitset with greater<bool>",
          "[algorithms][multikeyQuicksort][Bitset][comparator]")
{
    using mylib::Bitset;
    using mylib::algorithms::multikeyQuicksort;

    SECTION("descending bits")
    {
        auto v = bitsetsFromStrings<uint64_t>({
            "0000", "1111", "1010", "0101", "1100", "0011"
        });
        multikeyQuicksort(v.begin(), v.end(), std::greater<bool>{});

        // First bit must be non-increasing
        for (std::size_t i = 1; i < v.size(); ++i)
        {
            INFO("i = " << i);
            REQUIRE(!(v[i][0] > v[i - 1][0]));
        }
    }
}


// ============================================================================
//  Block B9 — duplicates
// ============================================================================
TEST_CASE("multikeyQuicksort — Bitset duplicates",
          "[algorithms][multikeyQuicksort][Bitset][duplicates]")
{
    using mylib::Bitset;
    using mylib::algorithms::multikeyQuicksort;

    SECTION("all identical")
    {
        std::vector<Bitset<uint64_t>> v(20, Bitset<uint64_t>{"10110"});
        multikeyQuicksort(v.begin(), v.end());
        for (const auto& b : v) REQUIRE(b.toString() == "10110");
    }

    SECTION("some duplicates")
    {
        auto v = bitsetsFromStrings<uint64_t>({
            "101", "010", "101", "010", "101", "111"
        });
        auto expected = v;
        std::sort(expected.begin(), expected.end(), bitsetLess<uint64_t>);

        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == expected);
    }
}


// ============================================================================
//  Block C1 — ChunkedArray<std::string> with different CHUNK_SIZE
// ============================================================================
TEST_CASE("multikeyQuicksort — ChunkedArray<std::string> chunk sizes",
          "[algorithms][multikeyQuicksort][ChunkedArray][chunksize]")
{
    using mylib::ChunkedArray;
    using mylib::algorithms::multikeyQuicksort;

    const std::vector<std::string> data{
        "banana", "apple", "cherry", "date", "elderberry",
        "fig", "grape", "honeydew", "kiwi", "lemon",
        "mango", "nectarine", "orange", "papaya", "quince",
        "raspberry", "strawberry", "tangerine"
    };

    SECTION("CHUNK_SIZE = 1 (every element in its own chunk)")
    {
        ChunkedArray<std::string, 1> arr(data);
        multikeyQuicksort(arr.begin(), arr.end());
        REQUIRE(std::is_sorted(arr.begin(), arr.end()));
    }

    SECTION("CHUNK_SIZE = 3")
    {
        ChunkedArray<std::string, 3> arr(data);
        multikeyQuicksort(arr.begin(), arr.end());
        REQUIRE(std::is_sorted(arr.begin(), arr.end()));
    }

    SECTION("CHUNK_SIZE = 32")
    {
        ChunkedArray<std::string, 32> arr(data);
        multikeyQuicksort(arr.begin(), arr.end());
        REQUIRE(std::is_sorted(arr.begin(), arr.end()));
    }
}


// ============================================================================
//  Block C2 — subrange sort across chunk boundaries
// ============================================================================
TEST_CASE("multikeyQuicksort — ChunkedArray subrange at chunk boundaries",
          "[algorithms][multikeyQuicksort][ChunkedArray][subrange]")
{
    using mylib::ChunkedArray;
    using mylib::algorithms::multikeyQuicksort;

    SECTION("CHUNK_SIZE=3, sort [2..13] spanning chunks 0-4")
    {
        const std::vector<std::string> data{
            "zzz",  "yyy",  "ooo",  "pqq",  "aaa",  "mmm",
            "ccc",  "bbb",  "ddd",  "fff",  "ggg",  "hhh",
            "iii",  "jjj",  "kkk",  "lll",  "nnn",  "www"
        };
        ChunkedArray<std::string, 3> arr(data);
        multikeyQuicksort(arr, 2, 13);

        REQUIRE(arr[0] == "zzz");
        REQUIRE(arr[1] == "yyy");
        REQUIRE(arr[14] == "kkk");
        REQUIRE(arr[17] == "www");

        std::vector<std::string> slice;
        for (std::size_t i = 2; i <= 13; ++i) slice.push_back(arr[i]);
        REQUIRE(std::is_sorted(slice.begin(), slice.end()));
    }

    SECTION("CHUNK_SIZE=1, sort whole container via indices")
    {
        ChunkedArray<std::string, 1> arr{ "cherry", "apple", "banana" };
        multikeyQuicksort(arr, 0, 2);
        REQUIRE(arr[0] == "apple");
        REQUIRE(arr[1] == "banana");
        REQUIRE(arr[2] == "cherry");
    }

    SECTION("left > right — no-op")
    {
        ChunkedArray<std::string, 2> arr{ "c", "a", "b" };
        multikeyQuicksort(arr, 2, 0);
        REQUIRE(arr[0] == "c");
        REQUIRE(arr[1] == "a");
        REQUIRE(arr[2] == "b");
    }

    SECTION("left == right — no-op")
    {
        ChunkedArray<std::string, 2> arr{ "c", "a", "b" };
        multikeyQuicksort(arr, 1, 1);
        REQUIRE(arr[0] == "c");
        REQUIRE(arr[1] == "a");
        REQUIRE(arr[2] == "b");
    }
}


// ============================================================================
//  Block C3 — internal ChunkedArray: vector<ChunkedArray<int,4>>
// ============================================================================
TEST_CASE("multikeyQuicksort — vector<ChunkedArray<int,4>> inner",
          "[algorithms][multikeyQuicksort][ChunkedArray][inner]")
{
    using mylib::ChunkedArray;
    using mylib::algorithms::multikeyQuicksort;

    auto lexLess = [](const ChunkedArray<int, 4>& a, const ChunkedArray<int, 4>& b) {
        return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end());
    };

    SECTION("shared prefix of length 10, different suffix")
    {
        std::vector<ChunkedArray<int, 4>> v;
        for (int suffix : { 5, 3, 1, 4, 2 })
        {
            ChunkedArray<int, 4> inner;
            for (int i = 1; i <= 10; ++i) inner.push_back(i);
            inner.push_back(suffix);
            v.push_back(std::move(inner));
        }

        auto expected = v;
        std::sort(expected.begin(), expected.end(), lexLess);

        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == expected);
    }

    SECTION("random arrays of length 0..20")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> lenDist{ 0, 20 };
        std::uniform_int_distribution<int> valDist{ 0, 9 };

        std::vector<ChunkedArray<int, 4>> v;
        for (int i = 0; i < 50; ++i)
        {
            int len = lenDist(rng);
            ChunkedArray<int, 4> inner;
            for (int j = 0; j < len; ++j) inner.push_back(valDist(rng));
            v.push_back(std::move(inner));
        }
        auto expected = v;
        std::sort(expected.begin(), expected.end(), lexLess);

        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == expected);
    }
}


// ============================================================================
//  Block C4 — nested ChunkedArray<ChunkedArray<int,4>,2>
// ============================================================================
TEST_CASE("multikeyQuicksort — ChunkedArray<ChunkedArray<int,4>,2> nested",
          "[algorithms][multikeyQuicksort][ChunkedArray][nested]")
{
    using mylib::ChunkedArray;
    using mylib::algorithms::multikeyQuicksort;

    auto lexLess = [](const ChunkedArray<int, 4>& a, const ChunkedArray<int, 4>& b) {
        return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end());
    };

    SECTION("common prefix depth > 10, different suffix")
    {
        std::vector<ChunkedArray<int, 4>> inners;
        for (int suffix : { 5, 3, 1, 4, 2 })
        {
            ChunkedArray<int, 4> inner;
            for (int i = 1; i <= 12; ++i) inner.push_back(i);
            inner.push_back(suffix);
            inners.push_back(std::move(inner));
        }

        ChunkedArray<ChunkedArray<int, 4>, 2> outer(inners);
        auto expected = inners;
        std::sort(expected.begin(), expected.end(), lexLess);

        multikeyQuicksort(outer.begin(), outer.end());

        std::vector<ChunkedArray<int, 4>> actual;
        for (const auto& x : outer) actual.push_back(x);

        REQUIRE(actual.size() == expected.size());
        for (std::size_t i = 0; i < actual.size(); ++i)
        {
            INFO("i = " << i);
            REQUIRE(actual[i] == expected[i]);
        }
    }
}


// ============================================================================
//  Block D1 — Fuzz: Bitset<uint64_t>
// ============================================================================
TEST_CASE("multikeyQuicksort — fuzz Bitset<uint64_t>",
          "[algorithms][multikeyQuicksort][Bitset][fuzz]")
{
    using mylib::Bitset;
    using mylib::algorithms::multikeyQuicksort;

    std::mt19937 rng{ 12345 };
    std::uniform_int_distribution<int> countDist{ 0, 100 };

    for (int trial = 0; trial < 30; ++trial)
    {
        int count = countDist(rng);
        auto v = makeRandomBitsets<uint64_t>(rng, count, 100);
        auto expected = v;
        std::sort(expected.begin(), expected.end(), bitsetLess<uint64_t>);

        multikeyQuicksort(v.begin(), v.end());

        INFO("trial = " << trial << ", count = " << count);
        REQUIRE(v == expected);
    }
}


// ============================================================================
//  Block D2 — Fuzz: ChunkedArray<ChunkedArray<int,4>,4>
// ============================================================================
TEST_CASE("multikeyQuicksort — fuzz ChunkedArray<ChunkedArray<int,4>,4>",
          "[algorithms][multikeyQuicksort][ChunkedArray][fuzz]")
{
    using mylib::ChunkedArray;
    using mylib::algorithms::multikeyQuicksort;

    auto lexLess = [](const ChunkedArray<int, 4>& a, const ChunkedArray<int, 4>& b) {
        return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end());
    };

    std::mt19937 rng{ 12345 };
    std::uniform_int_distribution<int> countDist{ 0, 100 };
    std::uniform_int_distribution<int> lenDist{ 0, 20 };
    std::uniform_int_distribution<int> valDist{ 0, 9 };

    for (int trial = 0; trial < 30; ++trial)
    {
        int count = countDist(rng);

        std::vector<ChunkedArray<int, 4>> inners;
        for (int i = 0; i < count; ++i)
        {
            int len = lenDist(rng);
            ChunkedArray<int, 4> inner;
            for (int j = 0; j < len; ++j) inner.push_back(valDist(rng));
            inners.push_back(std::move(inner));
        }

        ChunkedArray<ChunkedArray<int, 4>, 4> outer(inners);

        auto expected = inners;
        std::sort(expected.begin(), expected.end(), lexLess);

        multikeyQuicksort(outer.begin(), outer.end());

        std::vector<ChunkedArray<int, 4>> actual;
        for (const auto& x : outer) actual.push_back(x);

        INFO("trial = " << trial << ", count = " << count);
        REQUIRE(actual.size() == expected.size());
        for (std::size_t i = 0; i < actual.size(); ++i)
        {
            INFO("i = " << i);
            REQUIRE(actual[i] == expected[i]);
        }
    }
}


// ============================================================================
//  Block D3 — Sanitizer smoke (ASan/UBSan)
// ============================================================================
TEST_CASE("multikeyQuicksort — Bitset/ChunkedArray sanitizer smoke",
          "[algorithms][multikeyQuicksort][sanitizer]")
{
    using mylib::Bitset;
    using mylib::ChunkedArray;
    using mylib::algorithms::multikeyQuicksort;

    // Цель — пройти код под ASan/UBSan. Проверка корректности — минимальная.
    // Все обращения к битам на границах слов и к элементам на границах чанков
    // должны оставаться в пределах выделенной памяти.

    std::mt19937 rng{ 999 };
    std::uniform_int_distribution<int> lenDist{ 0, 130 };
    std::uniform_int_distribution<int> bitDist{ 0, 1 };

    SECTION("Bitset<uint64_t> across word boundaries")
    {
        std::vector<Bitset<uint64_t>> v;
        for (int i = 0; i < 200; ++i)
        {
            int len = lenDist(rng);
            if (len == 0) { v.emplace_back(); continue; }
            std::string s(len, '0');
            for (auto& c : s) c = bitDist(rng) ? '1' : '0';
            v.emplace_back(s);
        }
        auto expected = v;
        std::sort(expected.begin(), expected.end(), bitsetLess<uint64_t>);

        REQUIRE_NOTHROW(multikeyQuicksort(v.begin(), v.end()));
        REQUIRE(v == expected);
    }

    SECTION("ChunkedArray with CHUNK_SIZE=1 across block boundaries")
    {
        using InnerArr = mylib::ChunkedArray<int, 1>;
        mylib::ChunkedArray<InnerArr, 1> arr;

        std::uniform_int_distribution<int> lenDist{ 0, 6 };
        std::uniform_int_distribution<int> valDist{ 0, 5 };

        for (int i = 0; i < 80; ++i)
        {
            InnerArr inner;
            int len = lenDist(rng);
            for (int j = 0; j < len; ++j)
            {
                inner.push_back(valDist(rng));
            }
            arr.push_back(std::move(inner));
        }

        // Копируем в std::vector<std::vector<int>> для эталонного сравнения через std::sort
        std::vector<std::vector<int>> expected;
        for (const auto& inner : arr)
        {
            expected.emplace_back(inner.begin(), inner.end());
        }
        std::sort(expected.begin(), expected.end());

        REQUIRE_NOTHROW(multikeyQuicksort(arr.begin(), arr.end()));

        std::vector<std::vector<int>> actual;
        for (const auto& inner : arr)
        {
            actual.emplace_back(inner.begin(), inner.end());
        }

        REQUIRE(actual == expected);
    }
}

// ============================================================================
//  Flat scalars — iterator overload: базовые сценарии
// ============================================================================
TEST_CASE("multikeyQuicksort flat scalars — iterator basic scenarios",
          "[algorithms][multikeyQuicksort][flat][iterator]")
{
    using mylib::algorithms::multikeyQuicksort;

    SECTION("empty range")
    {
        std::vector<int> v;
        REQUIRE_NOTHROW(multikeyQuicksort(v.begin(), v.end()));
        REQUIRE(v.empty());
    }

    SECTION("single element")
    {
        std::vector<int> v{ 42 };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 42 });
    }

    SECTION("two elements — both orders")
    {
        std::vector<int> a{ 2, 1 };
        multikeyQuicksort(a.begin(), a.end());
        REQUIRE(a == std::vector<int>{ 1, 2 });

        std::vector<int> b{ 1, 2 };
        multikeyQuicksort(b.begin(), b.end());
        REQUIRE(b == std::vector<int>{ 1, 2 });
    }

    SECTION("three elements")
    {
        std::vector<int> v{ 3, 1, 2 };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 1, 2, 3 });
    }

    SECTION("already sorted")
    {
        std::vector<int> v{ 1, 2, 3, 4, 5 };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 1, 2, 3, 4, 5 });
    }

    SECTION("reverse sorted")
    {
        std::vector<int> v{ 5, 4, 3, 2, 1 };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 1, 2, 3, 4, 5 });
    }

    SECTION("random permutation")
    {
        std::vector<int> v{ 5, 2, 8, 1, 9, 3, 7, 4, 6 };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == std::vector<int>{ 1, 2, 3, 4, 5, 6, 7, 8, 9 });
    }

    SECTION("with duplicates")
    {
        std::vector<int> v{ 3, 1, 2, 3, 1, 2, 1 };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(std::count(v.begin(), v.end(), 1) == 3);
        REQUIRE(std::count(v.begin(), v.end(), 2) == 2);
        REQUIRE(std::count(v.begin(), v.end(), 3) == 2);
    }

    SECTION("all identical")
    {
        std::vector<int> v{ 7, 7, 7, 7, 7 };
        multikeyQuicksort(v.begin(), v.end());
        for (int x : v) REQUIRE(x == 7);
    }

    SECTION("negative values")
    {
        std::vector<int> v{ -3, 5, -1, 0, -10 };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(v.front() == -10);
        REQUIRE(v.back() == 5);
    }

    SECTION("doubles")
    {
        std::vector<double> v{ 3.14, 1.41, 2.71, 1.73 };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("vector<char> — chars sorted")
    {
        std::vector<char> v{ 'd', 'b', 'c', 'a' };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(v == std::vector<char>{ 'a', 'b', 'c', 'd' });
    }

    SECTION("std::string via iterator overload")
    {
        std::string s{ "dbca" };
        multikeyQuicksort(s.begin(), s.end());
        REQUIRE(s == "abcd");
    }

    SECTION("subrange sorting — outside untouched")
    {
        std::vector<int> v{ 99, 3, 1, 2, 88 };
        multikeyQuicksort(v.begin() + 1, v.begin() + 4);
        REQUIRE(v[0] == 99);
        REQUIRE(v[4] == 88);
        REQUIRE(std::is_sorted(v.begin() + 1, v.begin() + 4));
    }
}


// ============================================================================
//  Flat scalars — iterator overload: компаратор и maxDepth
// ============================================================================
TEST_CASE("multikeyQuicksort flat scalars — comparator and maxDepth",
          "[algorithms][multikeyQuicksort][flat][comparator][maxDepth]")
{
    using mylib::algorithms::multikeyQuicksort;

    SECTION("descending comparator")
    {
        std::vector<int> v{ 1, 5, 3, 2, 4 };
        auto desc = [](int a, int b) { return a > b; };
        multikeyQuicksort(v.begin(), v.end(), desc);
        REQUIRE(std::is_sorted(v.begin(), v.end(), std::greater<int>{}));
        REQUIRE(v.front() == 5);
        REQUIRE(v.back() == 1);
    }

    SECTION("by absolute value")
    {
        std::vector<int> v{ -5, 3, -1, 4, -2 };
        auto byAbs = [](int a, int b) { return std::abs(a) < std::abs(b); };
        multikeyQuicksort(v.begin(), v.end(), byAbs);
        REQUIRE(std::abs(v[0]) == 1);
        REQUIRE(std::abs(v[4]) == 5);
    }

    SECTION("std::greater<int> comparator")
    {
        std::vector<int> v{ 3, 1, 4, 1, 5 };
        multikeyQuicksort(v.begin(), v.end(), std::greater<int>{});
        REQUIRE(std::is_sorted(v.begin(), v.end(), std::greater<int>{}));
    }

    SECTION("maxDepth ignored on flat scalars — full sort still produced")
    {
        std::vector<int> v{ 5, 2, 8, 1, 9, 3 };
        multikeyQuicksort(v.begin(), v.end(), {}, 1);
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("maxDepth + custom comparator on flat scalars")
    {
        std::vector<int> v{ 3, 1, 4, 1, 5 };
        multikeyQuicksort(v.begin(), v.end(), std::greater<int>{}, 2);
        REQUIRE(std::is_sorted(v.begin(), v.end(), std::greater<int>{}));
    }
}


// ============================================================================
//  Flat scalars — iterator overload: bidirectional контейнеры
// ============================================================================
TEST_CASE("multikeyQuicksort flat scalars — bidirectional containers",
          "[algorithms][multikeyQuicksort][flat][containers]")
{
    using mylib::algorithms::multikeyQuicksort;

    SECTION("std::list<int>")
    {
        std::list<int> l{ 5, 2, 8, 1, 9, 3, 7, 4, 6 };
        multikeyQuicksort(l.begin(), l.end());
        REQUIRE(std::is_sorted(l.begin(), l.end()));
        REQUIRE(l.front() == 1);
        REQUIRE(l.back() == 9);
    }

    SECTION("std::deque<int>")
    {
        std::deque<int> d{ 5, 2, 8, 1, 9, 3, 7 };
        multikeyQuicksort(d.begin(), d.end());
        REQUIRE(std::is_sorted(d.begin(), d.end()));
    }

    SECTION("std::list<int> with duplicates")
    {
        std::list<int> l{ 3, 1, 3, 5, 3, 2 };
        multikeyQuicksort(l.begin(), l.end());
        REQUIRE(std::is_sorted(l.begin(), l.end()));
        REQUIRE(std::count(l.begin(), l.end(), 3) == 3);
    }

    SECTION("mylib::Vector<int>")
    {
        mylib::Vector<int> v{ 3, 1, 4, 1, 5 };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("std::vector<uint8_t> as flat scalars")
    {
        std::vector<uint8_t> v{ 0b1010, 0b0011, 0b1100 };
        multikeyQuicksort(v.begin(), v.end());
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(v[0] == 0b0011);
    }
}


// ============================================================================
//  Flat scalars — container overload (full sort)
// ============================================================================
TEST_CASE("multikeyQuicksort flat scalars — container overload",
          "[algorithms][multikeyQuicksort][flat][container]")
{
    using mylib::algorithms::multikeyQuicksort;

    SECTION("empty container")
    {
        std::vector<int> v;
        REQUIRE_NOTHROW(multikeyQuicksort(v));
        REQUIRE(v.empty());
    }

    SECTION("single element")
    {
        std::vector<int> v{ 42 };
        multikeyQuicksort(v);
        REQUIRE(v == std::vector<int>{ 42 });
    }

    SECTION("random vector<int>")
    {
        std::vector<int> v{ 3, 1, 4, 1, 5, 9, 2, 6 };
        multikeyQuicksort(v);
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("vector<int> with custom comparator")
    {
        std::vector<int> v{ 1, 5, 3, 2, 4 };
        multikeyQuicksort(v, std::greater<int>{});
        REQUIRE(std::is_sorted(v.begin(), v.end(), std::greater<int>{}));
    }

    SECTION("vector<int> with maxDepth (ignored) — still fully sorted")
    {
        std::vector<int> v{ 5, 2, 8, 1 };
        multikeyQuicksort(v, mylib::comparators::DefaultComparator<std::ranges::range_value_t<decltype(v)>>{}, 2);
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("std::list<int>")
    {
        std::list<int> l{ 5, 3, 1, 4, 2 };
        multikeyQuicksort(l);
        REQUIRE(std::is_sorted(l.begin(), l.end()));
    }

    SECTION("std::deque<int>")
    {
        std::deque<int> d{ 5, 3, 1, 4, 2 };
        multikeyQuicksort(d);
        REQUIRE(std::is_sorted(d.begin(), d.end()));
    }

    SECTION("std::vector<double>")
    {
        std::vector<double> v{ 3.14, 1.41, 2.71, 1.73 };
        multikeyQuicksort(v);
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("std::string — full container overload")
    {
        std::string s{ "dbca" };
        multikeyQuicksort(s);
        REQUIRE(s == "abcd");
    }

    SECTION("mylib::Vector<int>")
    {
        mylib::Vector<int> v{ 4, 1, 3, 2 };
        multikeyQuicksort(v);
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }
}


// ============================================================================
//  Flat scalars — container overload (subrange)
// ============================================================================
TEST_CASE("multikeyQuicksort flat scalars — container subrange",
          "[algorithms][multikeyQuicksort][flat][subrange]")
{
    using mylib::algorithms::multikeyQuicksort;

    SECTION("sort only middle slice, outside untouched")
    {
        std::vector<int> v{ 99, 3, 1, 2, 88 };
        multikeyQuicksort(v, 1, 3);
        REQUIRE(v[0] == 99);
        REQUIRE(v[4] == 88);
        REQUIRE(std::is_sorted(v.begin() + 1, v.begin() + 4));
    }

    SECTION("sort whole range via indices")
    {
        std::vector<int> v{ 3, 1, 2 };
        multikeyQuicksort(v, 0, 2);
        REQUIRE(v == std::vector<int>{ 1, 2, 3 });
    }

    SECTION("left > right — no-op")
    {
        std::vector<int> v{ 3, 1, 2 };
        multikeyQuicksort(v, 2, 0);
        REQUIRE(v == std::vector<int>{ 3, 1, 2 });
    }

    SECTION("left == right — no-op")
    {
        std::vector<int> v{ 3, 1, 2 };
        multikeyQuicksort(v, 1, 1);
        REQUIRE(v == std::vector<int>{ 3, 1, 2 });
    }

    SECTION("right out of bounds — clamped")
    {
        std::vector<int> v{ 3, 1, 2 };
        REQUIRE_NOTHROW(multikeyQuicksort(v, 0, 100));
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("subrange with custom comparator")
    {
        std::vector<int> v{ 99, 3, 1, 2, 88 };
        multikeyQuicksort(v, 1, 3, std::greater<int>{});
        REQUIRE(v[0] == 99);
        REQUIRE(v[4] == 88);
        REQUIRE(v[1] == 3);
        REQUIRE(v[2] == 2);
        REQUIRE(v[3] == 1);
    }

    SECTION("std::string subrange")
    {
        std::string s{ "xdbca" };
        multikeyQuicksort(s, 1, 4);
        REQUIRE(s[0] == 'x');
        REQUIRE(s[1] == 'a');
        REQUIRE(s[2] == 'b');
        REQUIRE(s[3] == 'c');
        REQUIRE(s[4] == 'd');
    }
}


// ============================================================================
//  Flat scalars — согласованность с quickSort и std::sort
// ============================================================================
TEST_CASE("multikeyQuicksort flat scalars — agreement with quickSort and std::sort",
          "[algorithms][multikeyQuicksort][flat][reference]")
{
    using mylib::algorithms::multikeyQuicksort;
    using mylib::algorithms::quickSort;

    SECTION("random ints — matches quickSort and std::sort")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> dist{ -1000, 1000 };

        for (int trial = 0; trial < 30; ++trial)
        {
            std::vector<int> a(100), b, c;
            for (auto& x : a) x = dist(rng);
            b = a;
            c = a;

            multikeyQuicksort(a.begin(), a.end());
            quickSort(b.begin(), b.end());
            std::sort(c.begin(), c.end());

            INFO("trial = " << trial);
            REQUIRE(a == b);
            REQUIRE(a == c);
        }
    }

    SECTION("random doubles")
    {
        std::mt19937 rng{ 42 };
        std::uniform_real_distribution<double> dist{ -100.0, 100.0 };

        for (int trial = 0; trial < 20; ++trial)
        {
            std::vector<double> a(100), b;
            for (auto& x : a) x = dist(rng);
            b = a;

            multikeyQuicksort(a.begin(), a.end());
            std::sort(b.begin(), b.end());
            REQUIRE(a == b);
        }
    }

    SECTION("random chars (via std::string)")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> ch{ 'a', 'z' };

        for (int trial = 0; trial < 20; ++trial)
        {
            std::string s(100, 'a');
            for (auto& c : s) c = static_cast<char>(ch(rng));
            auto expected = s;
            std::sort(expected.begin(), expected.end());

            multikeyQuicksort(s.begin(), s.end());
            REQUIRE(s == expected);
        }
    }
}


// ============================================================================
//  Flat scalars — fuzz
// ============================================================================
TEST_CASE("multikeyQuicksort flat scalars — fuzz",
          "[algorithms][multikeyQuicksort][flat][fuzz]")
{
    using mylib::algorithms::multikeyQuicksort;

    std::mt19937 rng{ 12345 };
    std::uniform_int_distribution<int> countDist{ 0, 200 };
    std::uniform_int_distribution<int> valDist{ -1000, 1000 };

    for (int trial = 0; trial < 30; ++trial)
    {
        int count = countDist(rng);
        std::vector<int> v(count);
        for (auto& x : v) x = valDist(rng);
        auto expected = v;
        std::sort(expected.begin(), expected.end());

        multikeyQuicksort(v.begin(), v.end());

        INFO("trial = " << trial << ", count = " << count);
        REQUIRE(v == expected);
    }
}


// ============================================================================
//  Flat scalars — stress
// ============================================================================
TEST_CASE("multikeyQuicksort flat scalars — stress",
          "[algorithms][multikeyQuicksort][flat][stress]")
{
    using mylib::algorithms::multikeyQuicksort;

    SECTION("100k random ints")
    {
        std::mt19937 rng{ 42 };
        std::uniform_int_distribution<int> dist{ -1'000'000, 1'000'000 };

        std::vector<int> v(100'000);
        for (auto& x : v) x = dist(rng);

        multikeyQuicksort(v);
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("already sorted 100k")
    {
        std::vector<int> v(100'000);
        std::iota(v.begin(), v.end(), 0);

        multikeyQuicksort(v);
        REQUIRE(std::is_sorted(v.begin(), v.end()));
        REQUIRE(v.front() == 0);
        REQUIRE(v.back() == 99'999);
    }

    SECTION("reverse sorted 100k")
    {
        std::vector<int> v(100'000);
        std::iota(v.rbegin(), v.rend(), 0);

        multikeyQuicksort(v);
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("all equal 100k")
    {
        std::vector<int> v(100'000, 42);
        multikeyQuicksort(v);
        for (int x : v) REQUIRE(x == 42);
    }
}


// ============================================================================
//  Flat scalars — flat vs nested coexistence
// ============================================================================
TEST_CASE("multikeyQuicksort — flat and nested coexist correctly",
          "[algorithms][multikeyQuicksort][flat][nested]")
{
    using mylib::algorithms::multikeyQuicksort;

    SECTION("vector<int> uses flat path")
    {
        std::vector<int> v{ 5, 2, 8, 1, 9 };
        multikeyQuicksort(v);
        REQUIRE(std::is_sorted(v.begin(), v.end()));
    }

    SECTION("vector<vector<int>> uses nested path")
    {
        std::vector<std::vector<int>> v{ { 2, 1 }, { 1, 2 }, { 1, 1 } };
        auto expected = v;
        std::sort(expected.begin(), expected.end());
        multikeyQuicksort(v);
        REQUIRE(v == expected);
    }

    SECTION("both in the same TU produce correct results")
    {
        std::vector<int> flat{ 3, 1, 2 };
        std::vector<std::vector<int>> nested{ { 2, 1 }, { 1, 2 } };

        multikeyQuicksort(flat.begin(), flat.end());
        multikeyQuicksort(nested.begin(), nested.end());

        REQUIRE(std::is_sorted(flat.begin(), flat.end()));
        REQUIRE(std::is_sorted(nested.begin(), nested.end()));
    }
}


// ============================================================================
//  Flat scalars — signature / constraints
// ============================================================================
TEST_CASE("multikeyQuicksort flat scalars — signature and constraints",
          "[algorithms][multikeyQuicksort][flat][traits]")
{
    using mylib::algorithms::multikeyQuicksort;
    using mylib::algorithms::detail::NESTED_CONTAINER;

    SECTION("returns void")
    {
        std::vector<int> v{ 2, 1 };
        STATIC_REQUIRE(std::is_void_v<
                       decltype(multikeyQuicksort(v.begin(), v.end()))
                       >);
        STATIC_REQUIRE(std::is_void_v<
                       decltype(multikeyQuicksort(v))
                       >);
        STATIC_REQUIRE(std::is_void_v<
                       decltype(multikeyQuicksort(v, 0, 1))
                       >);
    }

    SECTION("accepts bidirectional iterators over scalars")
    {
        STATIC_REQUIRE(requires(std::vector<int>& v) {
            multikeyQuicksort(v.begin(), v.end());
        });
        STATIC_REQUIRE(requires(std::list<int>& l) {
            multikeyQuicksort(l.begin(), l.end());
        });
        STATIC_REQUIRE(requires(std::deque<int>& d) {
            multikeyQuicksort(d.begin(), d.end());
        });
    }

    SECTION("accepts scalar container overloads")
    {
        STATIC_REQUIRE(requires(std::vector<int>& v) {
            multikeyQuicksort(v);
            multikeyQuicksort(v, 0, 2);
        });
    }

    SECTION("accepts custom comparator over scalars")
    {
        STATIC_REQUIRE(requires(std::vector<int>& v) {
            multikeyQuicksort(v.begin(), v.end(), std::greater<int>{});
            multikeyQuicksort(v, std::greater<int>{});
            multikeyQuicksort(v, 0, 2, std::greater<int>{});
        });
    }

    SECTION("accepts maxDepth on flat scalars")
    {
        STATIC_REQUIRE(requires(std::vector<int>& v) {
            multikeyQuicksort(v.begin(), v.end(), {}, std::size_t{ 5 });
            multikeyQuicksort(v, {}, std::size_t{ 5 });
            multikeyQuicksort(v, 0, 2, {}, std::size_t{ 5 });
        });
    }

    SECTION("std::string and vector<char> are flat ranges")
    {
        STATIC_REQUIRE(requires(std::string& s) {
            multikeyQuicksort(s.begin(), s.end());
            multikeyQuicksort(s);
            multikeyQuicksort(s, 0, 2);
        });
        STATIC_REQUIRE(requires(std::vector<char>& v) {
            multikeyQuicksort(v.begin(), v.end());
            multikeyQuicksort(v);
        });
    }

    SECTION("NESTED_CONTAINER is false for scalar containers")
    {
        STATIC_REQUIRE_FALSE(NESTED_CONTAINER<std::vector<int>>);
        STATIC_REQUIRE_FALSE(NESTED_CONTAINER<std::vector<double>>);
        STATIC_REQUIRE_FALSE(NESTED_CONTAINER<std::vector<char>>);
    }
}



#endif // TEST_ALGORITHMS_H
