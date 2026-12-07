// test_main.cpp - unit + integration tests with brute-force oracles, edge cases and invalid inputs
#include "models.h"
#include "sorting.h"
#include "searching.h"
#include "divide_conquer.h"
#include "greedy.h"
#include "dynamic_prog.h"
#include "backtracking.h"
#include "flow_np.h"
#include "string_match.h"
#include "data.h"
#include "scheduler.h"
#include <cstdio>
#include <random>
#include <algorithm>
#include <filesystem>

using namespace tt;
static int passed = 0, failed = 0;
#define CHECK(cond, name) do { if (cond) passed++; else { failed++; std::printf("  FAIL: %s  (%s:%d)\n", name, __FILE__, __LINE__); } } while (0)

static std::mt19937 rng(7);
static int R(int a, int b) { return std::uniform_int_distribution<int>(a, b)(rng); }

static void testSorting() {
    for (int n : {0, 1, 2, 7, 100, 1000}) {
        for (int mode = 0; mode < 3; mode++) {      // random, sorted, all-equal (adversarial)
            std::vector<int> a(n);
            for (int i = 0; i < n; i++) a[i] = mode == 0 ? R(-50, 50) : mode == 1 ? i : 5;
            auto b = a, c = a, o = a;
            std::sort(o.begin(), o.end());
            mergeSort(b, std::less<int>()); quickSort(c, std::less<int>());
            CHECK(b == o, "merge sort == std::sort"); CHECK(c == o, "quick sort == std::sort");
        }
    }
    // stability of merge sort
    std::vector<std::pair<int, int>> s = {{2, 0}, {1, 1}, {2, 2}, {1, 3}};
    mergeSort(s, [](auto& x, auto& y) { return x.first < y.first; });
    CHECK(s[0].second == 1 && s[1].second == 3 && s[2].second == 0 && s[3].second == 2, "merge sort stable");
}

static void testSearching() {
    std::vector<int> a; for (int i = 0; i < 200; i += 3) a.push_back(i);
    for (int k = -2; k < 205; k++) {
        int lin = -1; for (int i = 0; i < (int)a.size(); i++) if (a[i] == k) lin = i;
        CHECK(binarySearchIter(a, k) == lin, "binary iter == linear");
        CHECK(binarySearchRec(a, k, 0, (int)a.size() - 1) == lin, "binary rec == linear");
        CHECK(lowerBoundIter(a, k) == lowerBoundRec(a, k, 0, (int)a.size()), "lower bound iter == rec");
        CHECK(lowerBoundIter(a, k) == (int)(std::lower_bound(a.begin(), a.end(), k) - a.begin()), "lower bound == std");
    }
    std::vector<int> e;
    CHECK(binarySearchIter(e, 3) == -1, "binary search empty");
}

static void testDivideConquer() {
    for (int t = 0; t < 50; t++) {
        int n = R(1, 40); std::vector<long long> a(n); for (auto& x : a) x = R(-20, 20);
        CHECK(maxSubarray(a).sum == maxSubarrayBrute(a).sum, "max subarray D&C == brute");
    }
    std::vector<long long> neg = {-5, -2, -9};
    CHECK(maxSubarray(neg).sum == -2, "max subarray all negative");
    for (int t = 0; t < 30; t++) {
        long long b = R(2, 1000), e = R(0, 500), m = 1000000007;
        CHECK(fastPowRec(b, e, m) == naivePow(b, e, m) && fastPowIter(b, e, m) == naivePow(b, e, m), "fast pow == naive");
    }
    for (int t = 0; t < 20; t++) {
        int n = R(1, 12), c = R(0, n - 1); bool has = R(0, 1);
        std::vector<std::vector<int>> k(n, std::vector<int>(n, 0));
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) if (i != j) k[i][j] = R(0, 1);
        if (has) for (int i = 0; i < n; i++) if (i != c) { k[i][c] = 1; k[c][i] = 0; }
        int brute = -1;
        for (int x = 0; x < n; x++) { bool ok = true; for (int y = 0; y < n; y++) if (y != x && (k[x][y] || !k[y][x])) ok = false; if (ok) brute = x; }
        CHECK(findCelebrity(k) == brute, "celebrity == brute");
    }
    for (int n : {1, 3, 8, 13, 40}) {
        Mat A = matZero(n, n), B = matZero(n, n);
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) { A[i][j] = R(-5, 5); B[i][j] = R(-5, 5); }
        CHECK(multiplyStrassen(A, B, 2) == multiplyClassical(A, B), "strassen == classical");
    }
}

static void testGreedy() {
    std::vector<Interval> v = {{1, 4, 0}, {3, 5, 1}, {0, 6, 2}, {5, 7, 3}, {3, 9, 4}, {5, 9, 5}, {6, 10, 6}, {8, 11, 7}, {8, 12, 8}, {2, 14, 9}, {12, 16, 10}};
    CHECK(activitySelection(v).size() == 4, "activity selection CLRS = 4");
    std::vector<int> room; int k = intervalPartitioning(v, room);
    int depth = 0; for (int t = 0; t < 20; t++) { int d = 0; for (auto& x : v) if (x.start <= t && t < x.end) d++; depth = std::max(depth, d); }
    CHECK(k == depth, "interval partitioning == max depth");
    for (size_t i = 0; i < v.size(); i++) for (size_t j = i + 1; j < v.size(); j++)
        if (room[v[i].id] == room[v[j].id]) CHECK(v[i].end <= v[j].start || v[j].end <= v[i].start, "partition no overlap");
    std::string s = "MON 09:00 CSE101 CSE-A LT-101; MON 10:00 CSE102 CSE-A CR-102;";
    auto H = huffmanEncode(s);
    CHECK(huffmanDecode(H.encoded, H.codes) == s, "huffman round trip");
    CHECK(H.encodedBits < H.originalBits, "huffman compresses");
    CHECK(huffmanDecode(huffmanEncode("aaaa").encoded, huffmanEncode("aaaa").codes) == "aaaa", "huffman single symbol");
    // graphs
    for (int t = 0; t < 15; t++) {
        int n = R(2, 9); std::vector<Edge> E;
        for (int i = 1; i < n; i++) E.push_back({R(0, i - 1), i, R(1, 20)});
        for (int i = 0; i < n; i++) E.push_back({R(0, n - 1), R(0, n - 1), R(1, 20)});
        Adj g = toAdj(n, E);
        CHECK(primMST(g) == kruskalMST(n, E), "prim == kruskal");
        std::vector<Edge> dir; for (auto& e : E) { dir.push_back(e); dir.push_back({e.v, e.u, e.w}); }
        bool neg; auto bf = bellmanFord(n, dir, 0, neg);
        CHECK(dijkstra(g, 0) == bf && !neg, "dijkstra == bellman-ford");
        std::vector<std::vector<long long>> d(n, std::vector<long long>(n, INF));
        for (int i = 0; i < n; i++) d[i][i] = 0;
        for (auto& e : dir) d[e.u][e.v] = std::min(d[e.u][e.v], e.w);
        CHECK(floydWarshall(d)[0] == bf, "floyd row 0 == bellman-ford");
    }
    bool neg; bellmanFord(3, {{0, 1, 1}, {1, 2, -2}, {2, 1, 1}}, 0, neg);
    CHECK(neg, "bellman-ford detects negative cycle");
}

static void testDP() {
    for (int t = 0; t < 20; t++) {
        int n = R(1, 10), W = R(0, 30); std::vector<int> w(n); std::vector<long long> v(n);
        for (int i = 0; i < n; i++) { w[i] = R(1, 12); v[i] = R(1, 40); }
        long long brute = 0;
        for (int m = 0; m < (1 << n); m++) { long long sw = 0, sv = 0; for (int i = 0; i < n; i++) if (m >> i & 1) { sw += w[i]; sv += v[i]; } if (sw <= W) brute = std::max(brute, sv); }
        std::vector<int> pick; long long got = knapsack01(w, v, W, &pick);
        long long sw = 0, sv = 0; for (int i : pick) { sw += w[i]; sv += v[i]; }
        CHECK(got == brute && sv == got && sw <= W, "knapsack == brute + valid pick");
    }
    CHECK(matrixChain({40, 20, 30, 10, 30}) == 26000, "matrix chain classic = 26000");
    CHECK(matrixChain({10, 20}) == 0, "matrix chain single");
    std::vector<std::string> a = {"A", "B", "C", "B", "D", "A", "B"}, b = {"B", "D", "C", "A", "B", "A"};
    CHECK(lcs(a, b) == 4, "LCS classic = 4");
    CHECK(lcs({}, b) == 0, "LCS empty");
    auto ob = optimalBST({"A", "B", "C", "D"}, {3, 3, 1, 1});
    CHECK(ob.cost == 14, "optimal BST cost = 14");
    for (int t = 0; t < 8; t++) {
        int n = R(2, 7); std::vector<std::vector<long long>> d(n, std::vector<long long>(n, 0));
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) if (i != j) d[i][j] = R(1, 30);
        std::vector<int> p(n); for (int i = 0; i < n; i++) p[i] = i;
        long long brute = INF;
        do { if (p[0]) break; long long s = 0; for (int i = 0; i < n; i++) s += d[p[i]][p[(i + 1) % n]]; brute = std::min(brute, s); } while (std::next_permutation(p.begin(), p.end()));
        std::vector<int> tour; long long got = tspHeldKarp(d, &tour);
        long long s = 0; for (size_t i = 0; i + 1 < tour.size(); i++) s += d[tour[i]][tour[i + 1]];
        CHECK(got == brute && s == got && (int)tour.size() == n + 1, "TSP Held-Karp == brute");
    }
}

static void testBacktracking() {
    long long known[] = {1, 0, 0, 2, 10, 4, 40, 92};
    for (int n = 1; n <= 8; n++) CHECK(nQueens(n).solutions == known[n - 1], "n-queens count");
    auto q = nQueens(8, false);
    bool ok = true; for (int i = 0; i < 8; i++) for (int j = i + 1; j < 8; j++) if (q.first[i] == q.first[j] || std::abs(q.first[i] - q.first[j]) == j - i) ok = false;
    CHECK(ok, "n-queens first solution valid");
    for (int t = 0; t < 20; t++) {
        int n = R(1, 12); std::vector<long long> v(n); for (auto& x : v) x = R(1, 30);
        long long target = R(1, 80); bool brute = false;
        for (int m = 1; m < (1 << n); m++) { long long s = 0; for (int i = 0; i < n; i++) if (m >> i & 1) s += v[i]; if (s == target) brute = true; }
        auto r = subsetSum(v, target);
        long long s = 0; for (int i : r.pick) s += v[i];
        CHECK(r.found == brute && (!r.found || s == target), "subset sum == brute");
    }
    for (int t = 0; t < 10; t++) {
        int n = R(1, 7); std::vector<std::vector<long long>> c(n, std::vector<long long>(n));
        for (auto& row : c) for (auto& x : row) x = R(1, 50);
        long long b = assignBrute(c);
        for (int m = 0; m < 3; m++) CHECK(branchAndBoundAssign(c, (BBMode)m).best == b, "B&B == brute permutations");
    }
}

static void testFlowNP() {
    for (int t = 0; t < 20; t++) {
        int L = R(1, 8), Rn = R(1, 8); std::vector<std::vector<int>> adj(L);
        for (int u = 0; u < L; u++) for (int v = 0; v < Rn; v++) if (R(0, 2) == 0) adj[u].push_back(v);
        Matching M(L, Rn); M.adj = adj;
        CHECK(M.solve() == matchingViaFlow(L, Rn, adj), "kuhn matching == max flow");
    }
    FlowNetwork F(4); F.addEdge(0, 1, 3); F.addEdge(0, 2, 2); F.addEdge(1, 2, 1); F.addEdge(1, 3, 2); F.addEdge(2, 3, 3);
    CHECK(F.maxFlow(0, 3) == 5, "max flow small");
    auto c = crt({2, 3, 2}, {3, 5, 7});
    CHECK(c.ok && c.x == 23 && c.mod == 105, "CRT classic = 23");
    auto c2 = crt({1, 3}, {4, 6});
    CHECK(c2.ok && c2.x % 4 == 1 && c2.x % 6 == 3, "CRT non-coprime");
    CHECK(!crt({1, 2}, {4, 6}).ok, "CRT inconsistent detected");
}

static void testStrings() {
    std::string text;
    for (int i = 0; i < 2000; i++) text += "ab"[R(0, 1)];
    for (std::string p : {"a", "ab", "abab", "babba", "aaaaaa", "ba"}) {
        auto n = matchNaive(text, p).pos;
        CHECK(matchRabinKarp(text, p).pos == n, "rabin-karp == naive");
        CHECK(matchAutomaton(text, p).pos == n, "automaton == naive");
        CHECK(matchKMP(text, p).pos == n, "kmp == naive");
    }
    CHECK(matchKMP("abc", "").pos.empty() && matchKMP("ab", "abc").pos.empty(), "string edge cases");
}

static void testScheduler() {
    for (int s = 0; s < 4; s++) {
        Dataset ds = generateDataset(presetFor((Scenario)s), (Scenario)s);
        for (int st = 0; st < 3; st++) {
            SchedOptions o; o.strategy = (Strategy)st; o.timeLimitMs = 800;
            Timetable t = schedule(ds, o);
            CHECK(t.m.hardViolations == 0, "schedule has zero hard violations");
            CHECK(t.m.placed + (int)t.diagnostics.size() == t.m.totalSessions, "placed + unplaced == sessions");
        }
    }
    Dataset ds = generateDataset(presetFor(Scenario::Normal), Scenario::Normal);
    Timetable t = schedule(ds, {});
    CHECK(t.m.placed == t.m.totalSessions, "normal scenario fully placed");
    // the oracle must catch planted violations
    auto P = t.placements; P.push_back(P[0]);
    CHECK(countHardViolations(ds, P) > 0, "validator catches duplicate");
    // invalid input: course bigger than every room -> diagnosed
    Dataset bad = ds; bad.courses[0].students = 9999;
    Timetable tb = schedule(bad, {});
    CHECK(!tb.diagnostics.empty() && tb.m.hardViolations == 0, "oversized course diagnosed, not placed");
    CHECK(!precheck(bad).empty(), "precheck reports capacity issue");
    Dataset empty; Timetable te = schedule(empty, {});
    CHECK(te.m.placed == 0, "empty dataset handled");
    // CSV round trip + invalid CSV
    std::string err;
    CHECK(saveCSVFolder("build/test_csv", ds, err), "save csv");
    Dataset back; CHECK(loadCSVFolder("build/test_csv", back, err), "load csv");
    CHECK(back.courses.size() == ds.courses.size() && back.rooms.size() == ds.rooms.size(), "csv round trip sizes");
    Dataset none; CHECK(!loadCSVFolder("build/does_not_exist", none, err), "missing folder rejected");
    // regression: fixed seed gives fixed result
    Timetable a = schedule(ds, {}), b = schedule(ds, {});
    CHECK(a.m.placed == b.m.placed && a.m.softPenalty == b.m.softPenalty, "deterministic regression");
}

int main() {
    std::printf("Running tests...\n");
    testSorting(); testSearching(); testDivideConquer(); testGreedy(); testDP();
    testBacktracking(); testFlowNP(); testStrings(); testScheduler();
    std::printf("\n%d passed, %d failed\n", passed, failed);
    return failed ? 1 : 0;
}
