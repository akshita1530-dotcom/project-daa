// divide_conquer.h - maximum subarray, fast powering, celebrity discovery, classical vs Strassen
#pragma once
#include <vector>
#include <climits>
#include <stack>
#include <algorithm>

namespace tt {

// ================= Maximum subarray (D&C): T(n) = 2T(n/2) + O(n) = O(n log n) =================
// Domain: given hourly "over-demand" values (requests - capacity), find the busiest contiguous window.
struct SubRes { int lo = 0, hi = -1; long long sum = LLONG_MIN; };

inline SubRes maxCrossing(const std::vector<long long>& a, int lo, int mid, int hi) {
    long long s = 0, left = LLONG_MIN; int li = mid;
    for (int i = mid; i >= lo; i--) { s += a[i]; if (s > left) { left = s; li = i; } }
    s = 0; long long right = LLONG_MIN; int ri = mid + 1;
    for (int j = mid + 1; j <= hi; j++) { s += a[j]; if (s > right) { right = s; ri = j; } }
    return {li, ri, left + right};
}
inline SubRes maxSubarrayDC(const std::vector<long long>& a, int lo, int hi, long long* calls = nullptr) {
    if (calls) (*calls)++;
    if (lo == hi) return {lo, hi, a[lo]};
    int mid = lo + (hi - lo) / 2;
    SubRes L = maxSubarrayDC(a, lo, mid, calls);
    SubRes R = maxSubarrayDC(a, mid + 1, hi, calls);
    SubRes C = maxCrossing(a, lo, mid, hi);
    if (L.sum >= R.sum && L.sum >= C.sum) return L;
    if (R.sum >= L.sum && R.sum >= C.sum) return R;
    return C;
}
inline SubRes maxSubarray(const std::vector<long long>& a) {
    if (a.empty()) return {};
    return maxSubarrayDC(a, 0, (int)a.size() - 1);
}
// O(n^2) oracle for testing
inline SubRes maxSubarrayBrute(const std::vector<long long>& a) {
    SubRes b;
    for (int i = 0; i < (int)a.size(); i++) {
        long long s = 0;
        for (int j = i; j < (int)a.size(); j++) { s += a[j]; if (s > b.sum) b = {i, j, s}; }
    }
    return b;
}

// ================= Fast powering: T(n) = T(n/2) + O(1) = O(log n) =================
inline long long mulmod(long long a, long long b, long long m) { return (long long)((__int128)a * b % m); }
inline long long fastPowRec(long long b, long long e, long long m, long long* mults = nullptr) {
    if (e == 0) return 1 % m;
    long long h = fastPowRec(b, e / 2, m, mults);
    long long r = mulmod(h, h, m); if (mults) (*mults)++;
    if (e & 1) { r = mulmod(r, b % m, m); if (mults) (*mults)++; }
    return r;
}
inline long long fastPowIter(long long b, long long e, long long m) {
    long long r = 1 % m; b %= m;
    while (e > 0) { if (e & 1) r = mulmod(r, b, m); b = mulmod(b, b, m); e >>= 1; }
    return r;
}
inline long long naivePow(long long b, long long e, long long m, long long* mults = nullptr) {
    long long r = 1 % m;
    for (long long i = 0; i < e; i++) { r = mulmod(r, b % m, m); if (mults) (*mults)++; }
    return r;
}

// ================= Celebrity discovery: O(n) elimination + O(n) verification =================
// Domain: among faculty, find the "coordinator" whom everyone knows but who knows no one.
inline int findCelebrity(const std::vector<std::vector<int>>& knows, long long* queries = nullptr) {
    int n = (int)knows.size();
    if (n == 0) return -1;
    std::stack<int> st;
    for (int i = 0; i < n; i++) st.push(i);
    while (st.size() > 1) {
        int a = st.top(); st.pop();
        int b = st.top(); st.pop();
        if (queries) (*queries)++;
        if (knows[a][b]) st.push(b); else st.push(a); // a knows b -> a is not celeb
    }
    int c = st.top();
    for (int i = 0; i < n; i++) if (i != c) {
        if (queries) *queries += 2;
        if (knows[c][i] || !knows[i][c]) return -1;
    }
    return c;
}

// ================= Matrix multiplication: classical O(n^3) vs Strassen O(n^2.807) =================
using Mat = std::vector<std::vector<long long>>;

inline Mat matZero(int n, int m) { return Mat(n, std::vector<long long>(m, 0)); }
inline Mat multiplyClassical(const Mat& A, const Mat& B, long long* ops = nullptr) {
    int n = (int)A.size(), k = (int)B.size(), m = B.empty() ? 0 : (int)B[0].size();
    Mat C = matZero(n, m);
    for (int i = 0; i < n; i++)
        for (int t = 0; t < k; t++) {
            long long a = A[i][t];
            if (!a) { if (ops) *ops += m; continue; }
            for (int j = 0; j < m; j++) C[i][j] += a * B[t][j];
            if (ops) *ops += m;
        }
    return C;
}

namespace detail {
inline Mat add(const Mat& A, const Mat& B, int s = 1) {
    int n = (int)A.size(); Mat C = matZero(n, n);
    for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) C[i][j] = A[i][j] + s * B[i][j];
    return C;
}
inline Mat strassenSq(const Mat& A, const Mat& B, int leaf, long long* ops) {
    int n = (int)A.size();
    if (n <= leaf) return multiplyClassical(A, B, ops);
    int h = n / 2;
    Mat a11 = matZero(h, h), a12 = a11, a21 = a11, a22 = a11, b11 = a11, b12 = a11, b21 = a11, b22 = a11;
    for (int i = 0; i < h; i++) for (int j = 0; j < h; j++) {
        a11[i][j] = A[i][j]; a12[i][j] = A[i][j + h]; a21[i][j] = A[i + h][j]; a22[i][j] = A[i + h][j + h];
        b11[i][j] = B[i][j]; b12[i][j] = B[i][j + h]; b21[i][j] = B[i + h][j]; b22[i][j] = B[i + h][j + h];
    }
    // 7 recursive products instead of 8 -> T(n) = 7T(n/2) + O(n^2)
    Mat M1 = strassenSq(add(a11, a22), add(b11, b22), leaf, ops);
    Mat M2 = strassenSq(add(a21, a22), b11, leaf, ops);
    Mat M3 = strassenSq(a11, add(b12, b22, -1), leaf, ops);
    Mat M4 = strassenSq(a22, add(b21, b11, -1), leaf, ops);
    Mat M5 = strassenSq(add(a11, a12), b22, leaf, ops);
    Mat M6 = strassenSq(add(a21, a11, -1), add(b11, b12), leaf, ops);
    Mat M7 = strassenSq(add(a12, a22, -1), add(b21, b22), leaf, ops);
    Mat C = matZero(n, n);
    for (int i = 0; i < h; i++) for (int j = 0; j < h; j++) {
        C[i][j]         = M1[i][j] + M4[i][j] - M5[i][j] + M7[i][j];
        C[i][j + h]     = M3[i][j] + M5[i][j];
        C[i + h][j]     = M2[i][j] + M4[i][j];
        C[i + h][j + h] = M1[i][j] - M2[i][j] + M3[i][j] + M6[i][j];
    }
    if (ops) *ops += 18LL * h * h;
    return C;
}
} // namespace detail

// works for any rectangular A(n x k) * B(k x m): pads to the next power of two
inline Mat multiplyStrassen(const Mat& A, const Mat& B, int leaf = 32, long long* ops = nullptr) {
    int n = (int)A.size(), k = (int)B.size(), m = B.empty() ? 0 : (int)B[0].size();
    int mx = std::max(n, std::max(k, m)), p = 1;
    while (p < mx) p <<= 1;
    Mat PA = matZero(p, p), PB = matZero(p, p);
    for (int i = 0; i < n; i++) for (int j = 0; j < k; j++) PA[i][j] = A[i][j];
    for (int i = 0; i < k; i++) for (int j = 0; j < m; j++) PB[i][j] = B[i][j];
    Mat PC = detail::strassenSq(PA, PB, leaf, ops);
    Mat C = matZero(n, m);
    for (int i = 0; i < n; i++) for (int j = 0; j < m; j++) C[i][j] = PC[i][j];
    return C;
}

} // namespace tt
