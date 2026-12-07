// sorting.h - student implementations of merge sort and quick sort (with operation counters)
#pragma once
#include <vector>
#include <cstdlib>
#include <utility>

namespace tt {

struct SortStats { long long comparisons = 0; long long moves = 0; };

// ---------- Merge sort: T(n) = 2T(n/2) + O(n) = O(n log n), stable, O(n) extra ----------
template <class T, class Cmp>
void mergeRec(std::vector<T>& a, std::vector<T>& buf, int lo, int hi, Cmp& cmp, SortStats* st) {
    if (hi - lo <= 1) return;
    int mid = lo + (hi - lo) / 2;
    mergeRec(a, buf, lo, mid, cmp, st);
    mergeRec(a, buf, mid, hi, cmp, st);
    int i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        if (st) st->comparisons++;
        // take from right only if strictly smaller -> stable
        if (cmp(a[j], a[i])) buf[k++] = a[j++];
        else buf[k++] = a[i++];
    }
    while (i < mid) buf[k++] = a[i++];
    while (j < hi) buf[k++] = a[j++];
    for (int t = lo; t < hi; t++) a[t] = buf[t];
    if (st) st->moves += 2LL * (hi - lo);
}

template <class T, class Cmp>
void mergeSort(std::vector<T>& a, Cmp cmp, SortStats* st = nullptr) {
    if (a.size() < 2) return;
    std::vector<T> buf(a.size());
    mergeRec(a, buf, 0, (int)a.size(), cmp, st);
}

// ---------- Quick sort: median-of-three pivot + Hoare partition, avg O(n log n), worst O(n^2) ----------
template <class T, class Cmp>
void quickRec(std::vector<T>& a, int lo, int hi, Cmp& cmp, SortStats* st) {
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        // median of three -> protects against already-sorted (adversarial) input
        if (cmp(a[mid], a[lo])) std::swap(a[mid], a[lo]);
        if (cmp(a[hi], a[lo])) std::swap(a[hi], a[lo]);
        if (cmp(a[hi], a[mid])) std::swap(a[hi], a[mid]);
        if (st) st->comparisons += 3;
        T pivot = a[mid];
        int i = lo - 1, j = hi + 1;
        while (true) {
            do { i++; if (st) st->comparisons++; } while (cmp(a[i], pivot));
            do { j--; if (st) st->comparisons++; } while (cmp(pivot, a[j]));
            if (i >= j) break;
            std::swap(a[i], a[j]);
            if (st) st->moves += 3;
        }
        // recurse on smaller part, loop on bigger part -> O(log n) stack
        if (j - lo < hi - j) { quickRec(a, lo, j, cmp, st); lo = j + 1; }
        else { quickRec(a, j + 1, hi, cmp, st); hi = j; }
    }
}

template <class T, class Cmp>
void quickSort(std::vector<T>& a, Cmp cmp, SortStats* st = nullptr) {
    if (a.size() < 2) return;
    quickRec(a, 0, (int)a.size() - 1, cmp, st);
}

} // namespace tt
