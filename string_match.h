// string_match.h - naive, Rabin-Karp, finite automaton and KMP matching with comparison counters
#pragma once
#include <string>
#include <vector>

namespace tt {

struct MatchResult { std::vector<int> pos; long long comparisons = 0; };

// Naive: O((n-m+1) m)
inline MatchResult matchNaive(const std::string& T, const std::string& P) {
    MatchResult R; int n = (int)T.size(), m = (int)P.size();
    if (m == 0 || m > n) return R;
    for (int s = 0; s + m <= n; s++) {
        int j = 0;
        while (j < m) { R.comparisons++; if (T[s + j] != P[j]) break; j++; }
        if (j == m) R.pos.push_back(s);
    }
    return R;
}

// Rabin-Karp rolling hash: expected O(n + m), worst O(nm)
inline MatchResult matchRabinKarp(const std::string& T, const std::string& P, long long q = 1000000007LL, long long d = 256) {
    MatchResult R; int n = (int)T.size(), m = (int)P.size();
    if (m == 0 || m > n) return R;
    long long h = 1; for (int i = 0; i < m - 1; i++) h = h * d % q;
    long long p = 0, t = 0;
    for (int i = 0; i < m; i++) { p = (p * d + (unsigned char)P[i]) % q; t = (t * d + (unsigned char)T[i]) % q; }
    for (int s = 0; s + m <= n; s++) {
        R.comparisons++; // hash comparison
        if (p == t) {
            int j = 0; while (j < m) { R.comparisons++; if (T[s + j] != P[j]) break; j++; }
            if (j == m) R.pos.push_back(s);
        }
        if (s + m < n) {
            t = (d * (t - (unsigned char)T[s] * h % q + q) + (unsigned char)T[s + m]) % q;
        }
    }
    return R;
}

// KMP prefix function: O(m)
inline std::vector<int> prefixFunction(const std::string& P) {
    int m = (int)P.size(); std::vector<int> pi(m, 0);
    for (int i = 1, k = 0; i < m; i++) {
        while (k > 0 && P[k] != P[i]) k = pi[k - 1];
        if (P[k] == P[i]) k++;
        pi[i] = k;
    }
    return pi;
}

// Finite automaton: O(m * |Sigma|) preprocessing (built from pi), O(n) matching
inline MatchResult matchAutomaton(const std::string& T, const std::string& P) {
    MatchResult R; int n = (int)T.size(), m = (int)P.size();
    if (m == 0 || m > n) return R;
    std::vector<int> pi = prefixFunction(P);
    std::vector<std::vector<int>> delta(m + 1, std::vector<int>(256, 0));
    for (int q = 0; q <= m; q++)
        for (int a = 0; a < 256; a++) {
            if (q < m && (unsigned char)P[q] == a) delta[q][a] = q + 1;
            else delta[q][a] = q == 0 ? 0 : delta[pi[q - 1]][a];
        }
    int q = 0;
    for (int i = 0; i < n; i++) {
        R.comparisons++; // one transition per character
        q = delta[q][(unsigned char)T[i]];
        if (q == m) R.pos.push_back(i - m + 1);
    }
    return R;
}

// KMP: O(n + m)
inline MatchResult matchKMP(const std::string& T, const std::string& P) {
    MatchResult R; int n = (int)T.size(), m = (int)P.size();
    if (m == 0 || m > n) return R;
    std::vector<int> pi = prefixFunction(P);
    for (int i = 0, q = 0; i < n; i++) {
        while (q > 0 && P[q] != T[i]) { R.comparisons++; q = pi[q - 1]; }
        R.comparisons++;
        if (P[q] == T[i]) q++;
        if (q == m) { R.pos.push_back(i - m + 1); q = pi[q - 1]; }
    }
    return R;
}

} // namespace tt
