// greedy.h - activity selection, interval partitioning, Huffman, Dijkstra, Prim, Kruskal
#pragma once
#include <vector>
#include <string>
#include <queue>
#include <map>
#include <memory>
#include <functional>
#include <climits>
#include <algorithm>
#include <tuple>
#include "sorting.h"

namespace tt {

// ============ Intervals (events in a hall) ============
struct Interval { int start, end, id; };

// Activity selection: sort by finish time, take every compatible one. O(n log n)
inline std::vector<int> activitySelection(std::vector<Interval> v) {
    mergeSort(v, [](const Interval& a, const Interval& b) { return a.end < b.end; });
    std::vector<int> chosen;
    int lastEnd = INT_MIN;
    for (auto& x : v) if (x.start >= lastEnd) { chosen.push_back(x.id); lastEnd = x.end; }
    return chosen;
}

// Interval partitioning: minimum number of rooms so no two overlapping events share one.
// Sort by start, min-heap of room end times. O(n log n). Returns roomOf[id], and #rooms.
inline int intervalPartitioning(std::vector<Interval> v, std::vector<int>& roomOf) {
    mergeSort(v, [](const Interval& a, const Interval& b) { return a.start < b.start; });
    int maxId = 0; for (auto& x : v) maxId = std::max(maxId, x.id);
    roomOf.assign(maxId + 1, -1);
    using P = std::pair<int, int>; // (endTime, room)
    std::priority_queue<P, std::vector<P>, std::greater<P>> pq;
    int rooms = 0;
    for (auto& x : v) {
        if (!pq.empty() && pq.top().first <= x.start) {
            auto [e, r] = pq.top(); pq.pop();
            roomOf[x.id] = r; pq.push({x.end, r});
        } else {
            roomOf[x.id] = rooms; pq.push({x.end, rooms}); rooms++;
        }
    }
    return rooms;
}

// ============ Huffman coding: O(n + k log k) ============
struct HuffNode {
    long long f; unsigned char ch; bool leaf;
    std::shared_ptr<HuffNode> l, r;
};
struct HuffmanResult {
    std::map<unsigned char, std::string> codes;
    std::map<unsigned char, long long> freq;
    long long originalBits = 0, encodedBits = 0;
    std::string encoded;
};
inline HuffmanResult huffmanEncode(const std::string& s) {
    HuffmanResult R;
    for (unsigned char c : s) R.freq[c]++;
    auto cmp = [](const std::shared_ptr<HuffNode>& a, const std::shared_ptr<HuffNode>& b) { return a->f > b->f; };
    std::priority_queue<std::shared_ptr<HuffNode>, std::vector<std::shared_ptr<HuffNode>>, decltype(cmp)> pq(cmp);
    for (auto& [c, f] : R.freq) pq.push(std::make_shared<HuffNode>(HuffNode{f, c, true, nullptr, nullptr}));
    if (pq.empty()) return R;
    if (pq.size() == 1) { R.codes[pq.top()->ch] = "0"; }
    else {
        while (pq.size() > 1) {
            auto a = pq.top(); pq.pop(); auto b = pq.top(); pq.pop();
            pq.push(std::make_shared<HuffNode>(HuffNode{a->f + b->f, 0, false, a, b}));
        }
        std::function<void(std::shared_ptr<HuffNode>, std::string)> walk = [&](std::shared_ptr<HuffNode> n, std::string p) {
            if (n->leaf) { R.codes[n->ch] = p; return; }
            walk(n->l, p + "0"); walk(n->r, p + "1");
        };
        walk(pq.top(), "");
    }
    R.originalBits = 8LL * (long long)s.size();
    for (unsigned char c : s) { R.encoded += R.codes[c]; }
    R.encodedBits = (long long)R.encoded.size();
    return R;
}
inline std::string huffmanDecode(const std::string& bits, const std::map<unsigned char, std::string>& codes) {
    std::map<std::string, unsigned char> rev;
    for (auto& [c, code] : codes) rev[code] = c;
    std::string out, cur;
    for (char b : bits) { cur += b; auto it = rev.find(cur); if (it != rev.end()) { out += (char)it->second; cur.clear(); } }
    return out;
}

// ============ Weighted graphs ============
struct Edge { int u, v; long long w; };
using Adj = std::vector<std::vector<std::pair<int, long long>>>;

inline Adj toAdj(int n, const std::vector<Edge>& E, bool undirected = true) {
    Adj g(n);
    for (auto& e : E) { g[e.u].push_back({e.v, e.w}); if (undirected) g[e.v].push_back({e.u, e.w}); }
    return g;
}

const long long INF = (long long)4e18;

// Dijkstra with binary heap: O((V+E) log V). Non-negative weights only.
inline std::vector<long long> dijkstra(const Adj& g, int src, std::vector<int>* parent = nullptr) {
    int n = (int)g.size();
    std::vector<long long> d(n, INF);
    if (parent) parent->assign(n, -1);
    using P = std::pair<long long, int>;
    std::priority_queue<P, std::vector<P>, std::greater<P>> pq;
    d[src] = 0; pq.push({0, src});
    while (!pq.empty()) {
        auto [du, u] = pq.top(); pq.pop();
        if (du != d[u]) continue;
        for (auto [v, w] : g[u]) if (d[u] + w < d[v]) {
            d[v] = d[u] + w; if (parent) (*parent)[v] = u; pq.push({d[v], v});
        }
    }
    return d;
}
inline std::vector<int> buildPath(const std::vector<int>& parent, int t) {
    std::vector<int> p;
    for (int v = t; v != -1; v = parent[v]) p.push_back(v);
    std::reverse(p.begin(), p.end());
    return p;
}

// Prim with heap: O(E log V). Returns total weight (or -1 if disconnected), edges chosen.
inline long long primMST(const Adj& g, std::vector<Edge>* out = nullptr) {
    int n = (int)g.size(); if (n == 0) return 0;
    std::vector<bool> in(n, false);
    using T = std::tuple<long long, int, int>; // w, v, from
    std::priority_queue<T, std::vector<T>, std::greater<T>> pq;
    pq.push({0, 0, -1});
    long long total = 0; int cnt = 0;
    while (!pq.empty()) {
        auto [w, v, from] = pq.top(); pq.pop();
        if (in[v]) continue;
        in[v] = true; total += w; cnt++;
        if (from >= 0 && out) out->push_back({from, v, w});
        for (auto [x, wx] : g[v]) if (!in[x]) pq.push({wx, x, v});
    }
    return cnt == n ? total : -1;
}

// Disjoint set union (union by rank + path compression) for Kruskal
struct DSU {
    std::vector<int> p, r;
    explicit DSU(int n) : p(n), r(n, 0) { for (int i = 0; i < n; i++) p[i] = i; }
    int find(int x) { return p[x] == x ? x : p[x] = find(p[x]); }
    bool unite(int a, int b) {
        a = find(a); b = find(b); if (a == b) return false;
        if (r[a] < r[b]) std::swap(a, b);
        p[b] = a; if (r[a] == r[b]) r[a]++;
        return true;
    }
};
// Kruskal: sort edges O(E log E) + DSU
inline long long kruskalMST(int n, std::vector<Edge> E, std::vector<Edge>* out = nullptr) {
    mergeSort(E, [](const Edge& a, const Edge& b) { return a.w < b.w; });
    DSU d(n); long long total = 0; int cnt = 0;
    for (auto& e : E) if (d.unite(e.u, e.v)) { total += e.w; cnt++; if (out) out->push_back(e); }
    return (cnt == n - 1 || n <= 1) ? total : -1;
}

} // namespace tt
