// backtracking.h - N-Queens, subset sum, and FIFO / LIFO / least-cost branch-and-bound
#pragma once
#include <vector>
#include <deque>
#include <queue>
#include <climits>
#include <algorithm>

namespace tt {

// ============ N-Queens: O(n!) worst case, pruned by column/diagonal sets ============
struct NQueensResult { long long solutions = 0; long long nodes = 0; std::vector<int> first; };
inline void nqRec(int r, int n, std::vector<int>& pos, std::vector<char>& col, std::vector<char>& d1,
                  std::vector<char>& d2, NQueensResult& R, bool countAll) {
    R.nodes++;
    if (r == n) { if (R.solutions++ == 0) R.first = pos; return; }
    for (int c = 0; c < n; c++) {
        if (col[c] || d1[r + c] || d2[r - c + n - 1]) continue; // prune
        col[c] = d1[r + c] = d2[r - c + n - 1] = 1; pos[r] = c;
        nqRec(r + 1, n, pos, col, d1, d2, R, countAll);
        col[c] = d1[r + c] = d2[r - c + n - 1] = 0;
        if (!countAll && R.solutions) return;
    }
}
inline NQueensResult nQueens(int n, bool countAll = true) {
    NQueensResult R;
    if (n <= 0) return R;
    std::vector<int> pos(n, -1); std::vector<char> col(n, 0), d1(2 * n, 0), d2(2 * n, 0);
    nqRec(0, n, pos, col, d1, d2, R, countAll);
    return R;
}

// ============ Subset sum (backtracking with sorted bound pruning) ============
// Domain: pick sections whose sizes exactly fill an exam hall.
struct SubsetResult { bool found = false; std::vector<int> pick; long long nodes = 0; long long solutions = 0; };
inline void ssRec(int i, long long sum, long long remain, long long target, const std::vector<long long>& v,
                  const std::vector<int>& idx, std::vector<int>& cur, SubsetResult& R, bool countAll) {
    R.nodes++;
    if (sum == target) { if (!R.found) { R.found = true; R.pick = cur; } R.solutions++; if (!countAll) return; }
    if (i == (int)v.size() || sum > target || sum + remain < target) return; // bound
    if (!countAll && R.found) return;
    cur.push_back(idx[i]);
    ssRec(i + 1, sum + v[i], remain - v[i], target, v, idx, cur, R, countAll);
    cur.pop_back();
    if (!countAll && R.found) return;
    ssRec(i + 1, sum, remain - v[i], target, v, idx, cur, R, countAll);
}
inline SubsetResult subsetSum(const std::vector<long long>& values, long long target, bool countAll = false) {
    SubsetResult R;
    std::vector<int> idx(values.size());
    for (size_t i = 0; i < idx.size(); i++) idx[i] = (int)i;
    std::sort(idx.begin(), idx.end(), [&](int a, int b) { return values[a] < values[b]; });
    std::vector<long long> v; long long remain = 0;
    for (int i : idx) { v.push_back(values[i]); remain += values[i]; }
    std::vector<int> cur;
    if (target == 0) { R.found = true; R.solutions = 1; return R; }
    ssRec(0, 0, remain, target, v, idx, cur, R, countAll);
    // when counting all, the empty prefix never matches target>0, fine
    return R;
}

// ============ Branch & Bound: faculty-to-course assignment (exact) ============
// cost[i][j] = cost (e.g. preference penalty) of faculty i teaching course j. Minimise total.
enum class BBMode { FIFO = 0, LIFO = 1, LeastCost = 2 };
inline const char* bbName(BBMode m) { return m == BBMode::FIFO ? "FIFO (BFS)" : m == BBMode::LIFO ? "LIFO (DFS)" : "Least-Cost"; }

struct BBResult { long long best = LLONG_MAX; std::vector<int> assign; long long expanded = 0; long long generated = 0; size_t maxLive = 0; };

struct BBNode { int row; long long cost, bound; unsigned mask; std::vector<int> assign; };

inline long long bbLowerBound(const std::vector<std::vector<long long>>& c, int row, unsigned mask, long long cost) {
    int n = (int)c.size(); long long lb = cost;
    for (int i = row; i < n; i++) {
        long long mn = LLONG_MAX;
        for (int j = 0; j < n; j++) if (!(mask >> j & 1)) mn = std::min(mn, c[i][j]);
        if (mn != LLONG_MAX) lb += mn;
    }
    return lb;
}

inline BBResult branchAndBoundAssign(const std::vector<std::vector<long long>>& c, BBMode mode) {
    int n = (int)c.size(); BBResult R;
    if (n == 0) { R.best = 0; return R; }
    auto cmp = [](const BBNode& a, const BBNode& b) { return a.bound > b.bound; };
    std::deque<BBNode> dq;                                                  // FIFO / LIFO live list
    std::priority_queue<BBNode, std::vector<BBNode>, decltype(cmp)> pq(cmp); // LC live list
    BBNode root{0, 0, bbLowerBound(c, 0, 0, 0), 0, {}};
    auto push = [&](BBNode&& x) { R.generated++; if (mode == BBMode::LeastCost) pq.push(std::move(x)); else dq.push_back(std::move(x)); };
    auto liveSize = [&]() { return mode == BBMode::LeastCost ? pq.size() : dq.size(); };
    push(std::move(root));
    while (liveSize()) {
        R.maxLive = std::max(R.maxLive, liveSize());
        BBNode x;
        if (mode == BBMode::LeastCost) { x = pq.top(); pq.pop(); }
        else if (mode == BBMode::FIFO) { x = std::move(dq.front()); dq.pop_front(); }
        else { x = std::move(dq.back()); dq.pop_back(); }
        if (x.bound >= R.best) continue; // kill node
        R.expanded++;
        if (x.row == n) { R.best = x.cost; R.assign = x.assign; continue; }
        for (int j = 0; j < n; j++) if (!(x.mask >> j & 1)) {
            BBNode y{x.row + 1, x.cost + c[x.row][j], 0, x.mask | (1u << j), x.assign};
            y.assign.push_back(j);
            y.bound = bbLowerBound(c, y.row, y.mask, y.cost);
            if (y.bound < R.best) push(std::move(y));
        }
    }
    return R;
}

// brute-force oracle O(n!)
inline long long assignBrute(const std::vector<std::vector<long long>>& c) {
    int n = (int)c.size(); std::vector<int> p(n);
    for (int i = 0; i < n; i++) p[i] = i;
    long long best = LLONG_MAX;
    do { long long s = 0; for (int i = 0; i < n; i++) s += c[i][p[i]]; best = std::min(best, s); }
    while (std::next_permutation(p.begin(), p.end()));
    return n ? best : 0;
}

} // namespace tt
