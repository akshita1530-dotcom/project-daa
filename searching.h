// searching.h - iterative & recursive binary search + domain indices (rooms by capacity, courses by code)
#pragma once
#include <vector>
#include <string>
#include "models.h"
#include "sorting.h"

namespace tt {

// ---- exact match, iterative: O(log n) time, O(1) space ----
template <class T>
int binarySearchIter(const std::vector<T>& a, const T& key, long long* steps = nullptr) {
    int lo = 0, hi = (int)a.size() - 1;
    while (lo <= hi) {
        if (steps) (*steps)++;
        int mid = lo + (hi - lo) / 2;
        if (a[mid] == key) return mid;
        if (a[mid] < key) lo = mid + 1; else hi = mid - 1;
    }
    return -1;
}

// ---- exact match, recursive: T(n) = T(n/2) + O(1) = O(log n), O(log n) stack ----
template <class T>
int binarySearchRec(const std::vector<T>& a, const T& key, int lo, int hi, long long* steps = nullptr) {
    if (lo > hi) return -1;
    if (steps) (*steps)++;
    int mid = lo + (hi - lo) / 2;
    if (a[mid] == key) return mid;
    if (a[mid] < key) return binarySearchRec(a, key, mid + 1, hi, steps);
    return binarySearchRec(a, key, lo, mid - 1, steps);
}

// ---- first index with a[i] >= key (lower bound) ----
template <class T>
int lowerBoundIter(const std::vector<T>& a, const T& key) {
    int lo = 0, hi = (int)a.size();
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (a[mid] < key) lo = mid + 1; else hi = mid;
    }
    return lo;
}
template <class T>
int lowerBoundRec(const std::vector<T>& a, const T& key, int lo, int hi) {
    if (lo >= hi) return lo;
    int mid = lo + (hi - lo) / 2;
    if (a[mid] < key) return lowerBoundRec(a, key, mid + 1, hi);
    return lowerBoundRec(a, key, lo, mid);
}

// ---- Domain index #1: rooms sorted by capacity, best-fit lookup ----
struct RoomIndex {
    std::vector<int> order;   // room indices sorted by capacity
    std::vector<int> caps;    // capacities in the same order
    void build(const Dataset& ds) {
        order.clear();
        for (int i = 0; i < (int)ds.rooms.size(); i++) order.push_back(i);
        mergeSort(order, [&](int x, int y) { return ds.rooms[x].capacity < ds.rooms[y].capacity; });
        caps.clear();
        for (int r : order) caps.push_back(ds.rooms[r].capacity);
    }
    // first position in 'order' whose capacity >= students
    int firstFit(int students) const { return lowerBoundIter(caps, students); }
};

// ---- Domain index #2: course codes sorted for O(log n) lookup ----
struct CourseIndex {
    std::vector<std::string> codes;
    std::vector<int> ids;
    void build(const Dataset& ds) {
        std::vector<int> ord;
        for (int i = 0; i < (int)ds.courses.size(); i++) ord.push_back(i);
        mergeSort(ord, [&](int x, int y) { return ds.courses[x].code < ds.courses[y].code; });
        codes.clear(); ids.clear();
        for (int i : ord) { codes.push_back(ds.courses[i].code); ids.push_back(i); }
    }
    int find(const std::string& code, bool recursive, long long* steps = nullptr) const {
        int p = recursive ? binarySearchRec(codes, code, 0, (int)codes.size() - 1, steps)
                          : binarySearchIter(codes, code, steps);
        return p < 0 ? -1 : ids[p];
    }
};

} // namespace tt
