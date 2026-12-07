// dynamic_prog.h - 0/1 knapsack, matrix chain, LCS, optimal BST, Bellman-Ford, Floyd-Warshall, TSP
#pragma once
#include <vector>
#include <string>
#include <climits>
#include <algorithm>
#include "greedy.h"

namespace tt {

// ============ 0/1 Knapsack: O(nW) ============
// Domain: choose electives (weight = room-hours, value = student demand) within the free room-hour budget.
inline long long knapsack01(const std::vector<int>& wt, const std::vector<long long>& val, int W, std::vector<int>* pick = nullptr) {
    int n = (int)wt.size();
    std::vector<std::vector<long long>> dp(n + 1, std::vector<long long>(W + 1, 0));
    for (int i = 1; i <= n; i++)
        for (int w = 0; w <= W; w++) {
            dp[i][w] = dp[i - 1][w];
            if (wt[i - 1] <= w) dp[i][w] = std::max(dp[i][w], dp[i - 1][w - wt[i - 1]] + val[i - 1]);
        }
    if (pick) {
        pick->clear();
        for (int i = n, w = W; i > 0; i--) if (dp[i][w] != dp[i - 1][w]) { pick->push_back(i - 1); w -= wt[i - 1]; }
        std::reverse(pick->begin(), pick->end());
    }
    return dp[n][W];
}

// ============ Matrix chain multiplication: O(n^3) ============
inline long long matrixChain(const std::vector<int>& dims, std::string* paren = nullptr) {
    int n = (int)dims.size() - 1;
    if (n <= 0) return 0;
    std::vector<std::vector<long long>> m(n, std::vector<long long>(n, 0));
    std::vector<std::vector<int>> s(n, std::vector<int>(n, 0));
    for (int len = 2; len <= n; len++)
        for (int i = 0; i + len - 1 < n; i++) {
            int j = i + len - 1; m[i][j] = LLONG_MAX;
            for (int k = i; k < j; k++) {
                long long c = m[i][k] + m[k + 1][j] + 1LL * dims[i] * dims[k + 1] * dims[j + 1];
                if (c < m[i][j]) { m[i][j] = c; s[i][j] = k; }
            }
        }
    if (paren) {
        std::function<std::string(int, int)> P = [&](int i, int j) -> std::string {
            if (i == j) return "M" + std::to_string(i + 1);
            return "(" + P(i, s[i][j]) + " x " + P(s[i][j] + 1, j) + ")";
        };
        *paren = P(0, n - 1);
    }
    return m[0][n - 1];
}

// ============ LCS over tokens: O(nm) ============
// Domain: compare two versions of a room's weekly sequence -> stability of a re-schedule.
inline int lcs(const std::vector<std::string>& a, const std::vector<std::string>& b, std::vector<std::string>* seq = nullptr) {
    int n = (int)a.size(), m = (int)b.size();
    std::vector<std::vector<int>> L(n + 1, std::vector<int>(m + 1, 0));
    for (int i = 1; i <= n; i++) for (int j = 1; j <= m; j++)
        L[i][j] = a[i - 1] == b[j - 1] ? L[i - 1][j - 1] + 1 : std::max(L[i - 1][j], L[i][j - 1]);
    if (seq) {
        seq->clear();
        for (int i = n, j = m; i > 0 && j > 0;) {
            if (a[i - 1] == b[j - 1]) { seq->push_back(a[i - 1]); i--; j--; }
            else if (L[i - 1][j] >= L[i][j - 1]) i--; else j--;
        }
        std::reverse(seq->begin(), seq->end());
    }
    return L[n][m];
}

// ============ Optimal BST (successful search frequencies): O(n^3) ============
// Domain: build the course-code lookup tree that minimises expected comparisons.
struct OBSTResult { long long cost = 0; std::vector<std::vector<int>> root; std::string shape; };
inline OBSTResult optimalBST(const std::vector<std::string>& keys, const std::vector<long long>& freq) {
    int n = (int)keys.size(); OBSTResult R;
    if (n == 0) return R;
    std::vector<std::vector<long long>> c(n + 2, std::vector<long long>(n + 1, 0)), w = c;
    R.root.assign(n + 2, std::vector<int>(n + 1, 0));
    for (int i = 1; i <= n; i++) { c[i][i] = w[i][i] = freq[i - 1]; R.root[i][i] = i; }
    for (int len = 2; len <= n; len++)
        for (int i = 1; i + len - 1 <= n; i++) {
            int j = i + len - 1;
            w[i][j] = w[i][j - 1] + freq[j - 1];
            c[i][j] = LLONG_MAX;
            for (int r = i; r <= j; r++) {
                long long left = r > i ? c[i][r - 1] : 0, right = r < j ? c[r + 1][j] : 0;
                if (left + right + w[i][j] < c[i][j]) { c[i][j] = left + right + w[i][j]; R.root[i][j] = r; }
            }
        }
    R.cost = c[1][n];
    std::function<std::string(int, int)> S = [&](int i, int j) -> std::string {
        if (i > j) return "-";
        int r = R.root[i][j];
        if (i == j) return keys[r - 1];
        return keys[r - 1] + "(" + S(i, r - 1) + ", " + S(r + 1, j) + ")";
    };
    R.shape = S(1, n);
    return R;
}

// ============ Bellman-Ford: O(VE), handles negative weights, detects negative cycles ============
inline std::vector<long long> bellmanFord(int n, const std::vector<Edge>& E, int src, bool& negCycle) {
    std::vector<long long> d(n, INF); d[src] = 0; negCycle = false;
    for (int i = 0; i < n - 1; i++) {
        bool ch = false;
        for (auto& e : E) if (d[e.u] != INF && d[e.u] + e.w < d[e.v]) { d[e.v] = d[e.u] + e.w; ch = true; }
        if (!ch) break;
    }
    for (auto& e : E) if (d[e.u] != INF && d[e.u] + e.w < d[e.v]) { negCycle = true; break; }
    return d;
}

// ============ Floyd-Warshall: O(V^3) all pairs ============
inline std::vector<std::vector<long long>> floydWarshall(std::vector<std::vector<long long>> d) {
    int n = (int)d.size();
    for (int k = 0; k < n; k++) for (int i = 0; i < n; i++) {
        if (d[i][k] == INF) continue;
        for (int j = 0; j < n; j++) if (d[k][j] != INF && d[i][k] + d[k][j] < d[i][j]) d[i][j] = d[i][k] + d[k][j];
    }
    return d;
}

// ============ TSP (Held-Karp bitmask DP): O(n^2 2^n), bounded n <= 16 ============
// Domain: exam invigilator / inspection route visiting all exam halls once and returning.
inline long long tspHeldKarp(const std::vector<std::vector<long long>>& d, std::vector<int>* tour = nullptr) {
    int n = (int)d.size(); if (n <= 1) { if (tour) *tour = {0, 0}; return 0; }
    int FULL = 1 << n;
    std::vector<std::vector<long long>> dp(FULL, std::vector<long long>(n, INF));
    std::vector<std::vector<int>> par(FULL, std::vector<int>(n, -1));
    dp[1][0] = 0;
    for (int mask = 1; mask < FULL; mask++) if (mask & 1)
        for (int u = 0; u < n; u++) if ((mask >> u & 1) && dp[mask][u] < INF)
            for (int v = 0; v < n; v++) if (!(mask >> v & 1)) {
                long long c = dp[mask][u] + d[u][v];
                if (c < dp[mask | 1 << v][v]) { dp[mask | 1 << v][v] = c; par[mask | 1 << v][v] = u; }
            }
    long long best = INF; int last = -1;
    for (int u = 1; u < n; u++) if (dp[FULL - 1][u] + d[u][0] < best) { best = dp[FULL - 1][u] + d[u][0]; last = u; }
    if (tour && last >= 0) {
        tour->clear(); int mask = FULL - 1, cur = last;
        while (cur != -1) { tour->push_back(cur); int p = par[mask][cur]; mask ^= 1 << cur; cur = p; }
        std::reverse(tour->begin(), tour->end()); tour->push_back(0);
    }
    return best;
}

} // namespace tt
