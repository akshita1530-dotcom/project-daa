// flow_np.h - Ford-Fulkerson max flow, bipartite matching, Chinese Remainder Theorem
#pragma once
#include <vector>
#include <numeric>
#include <climits>
#include <algorithm>

namespace tt {

// ============ Ford-Fulkerson (DFS augmenting paths): O(E * maxflow) ============
// Domain: departments -> room types -> sink. Max weekly hours that can actually be allocated.
struct FlowNetwork {
    struct E { int to; long long cap; int rev; long long orig; };
    std::vector<std::vector<E>> g;
    long long augmentations = 0;
    explicit FlowNetwork(int n = 0) : g(n) {}
    int addEdge(int u, int v, long long c) {
        g[u].push_back({v, c, (int)g[v].size(), c});
        g[v].push_back({u, 0, (int)g[u].size() - 1, 0});
        return (int)g[u].size() - 1;
    }
    long long dfs(int u, int t, long long f, std::vector<char>& vis) {
        if (u == t) return f;
        vis[u] = 1;
        for (auto& e : g[u]) {
            if (vis[e.to] || e.cap <= 0) continue;
            long long d = dfs(e.to, t, std::min(f, e.cap), vis);
            if (d > 0) { e.cap -= d; g[e.to][e.rev].cap += d; return d; }
        }
        return 0;
    }
    long long maxFlow(int s, int t) {
        long long flow = 0;
        while (true) {
            std::vector<char> vis(g.size(), 0);
            long long f = dfs(s, t, LLONG_MAX, vis);
            if (!f) break;
            flow += f; augmentations++;
        }
        return flow;
    }
    long long flowOn(int u, int idx) const { return g[u][idx].orig - g[u][idx].cap; }
};

// ============ Maximum bipartite matching (Kuhn's augmenting paths): O(V * E) ============
// Domain: sessions in one time slot <-> free compatible rooms (or TAs <-> lab sessions).
struct Matching {
    int nL, nR; std::vector<std::vector<int>> adj; std::vector<int> mL, mR;
    Matching(int l, int r) : nL(l), nR(r), adj(l), mL(l, -1), mR(r, -1) {}
    bool tryKuhn(int u, std::vector<char>& used) {
        for (int v : adj[u]) {
            if (used[v]) continue;
            used[v] = 1;
            if (mR[v] == -1 || tryKuhn(mR[v], used)) { mL[u] = v; mR[v] = u; return true; }
        }
        return false;
    }
    int solve() {
        int cnt = 0;
        for (int u = 0; u < nL; u++) { std::vector<char> used(nR, 0); if (tryKuhn(u, used)) cnt++; }
        return cnt;
    }
};

// same matching through max-flow (used as an oracle in tests)
inline int matchingViaFlow(int nL, int nR, const std::vector<std::vector<int>>& adj) {
    FlowNetwork F(nL + nR + 2); int s = nL + nR, t = s + 1;
    for (int u = 0; u < nL; u++) { F.addEdge(s, u, 1); for (int v : adj[u]) F.addEdge(u, nL + v, 1); }
    for (int v = 0; v < nR; v++) F.addEdge(nL + v, t, 1);
    return (int)F.maxFlow(s, t);
}

// ============ Chinese Remainder Theorem (general, non-coprime moduli supported) ============
// Domain: recurring events (lab every 3 days at offset 1, seminar every 4 days at offset 2 ...)
// -> first day d where all recur together.
inline long long extGcd(long long a, long long b, long long& x, long long& y) {
    if (b == 0) { x = 1; y = 0; return a; }
    long long x1, y1; long long g = extGcd(b, a % b, x1, y1);
    x = y1; y = x1 - (a / b) * y1; return g;
}
struct CRTResult { bool ok = false; long long x = 0, mod = 1; };
inline CRTResult crt(const std::vector<long long>& rem, const std::vector<long long>& mod) {
    CRTResult R; R.ok = true; R.x = 0; R.mod = 1;
    for (size_t i = 0; i < rem.size(); i++) {
        long long m = mod[i]; if (m <= 0) { R.ok = false; return R; }
        long long r = ((rem[i] % m) + m) % m;
        long long p, q; long long g = extGcd(R.mod, m, p, q);
        if ((r - R.x) % g != 0) { R.ok = false; return R; }
        long long lcm = R.mod / g * m;
        __int128 t = (__int128)(r - R.x) / g * p % (m / g);
        long long x = (long long)(((__int128)R.x + (__int128)R.mod * t) % lcm);
        R.x = (x + lcm) % lcm; R.mod = lcm;
    }
    return R;
}

} // namespace tt
