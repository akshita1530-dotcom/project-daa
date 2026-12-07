// lab.cpp - Algorithm Lab: every syllabus algorithm, mapped to a timetable / campus problem
#include "app.h"
#include "ui.h"
#include "sorting.h"
#include "searching.h"
#include "divide_conquer.h"
#include "greedy.h"
#include "dynamic_prog.h"
#include "backtracking.h"
#include "flow_np.h"
#include "string_match.h"
#include "imgui.h"
#include <random>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>

using namespace tt;
using ui::P;
using ui::fmt;

// --------------------------------------------------------------- shared helpers
static std::mt19937 rng(2026);
static int rnd(int a, int b) { return std::uniform_int_distribution<int>(a, b)(rng); }

static const std::vector<ui::GNode> CAMPUS = {
    {"Main Gate", 0.02f, 0.50f}, {"Block A", 0.22f, 0.12f}, {"Block B", 0.22f, 0.88f}, {"Library", 0.45f, 0.50f},
    {"Block C", 0.66f, 0.10f}, {"Labs", 0.66f, 0.90f}, {"Block D", 0.86f, 0.35f}, {"Hostel", 0.98f, 0.78f}};
static const std::vector<Edge> CAMPUS_E = {{0, 1, 4}, {0, 2, 5}, {1, 3, 3}, {2, 3, 2}, {1, 4, 7}, {3, 4, 4}, {3, 5, 5},
                                           {2, 5, 8}, {4, 6, 3}, {5, 6, 6}, {5, 7, 4}, {6, 7, 5}, {3, 6, 9}};
static std::vector<ui::GEdge> toG(const std::vector<Edge>& E) {
    std::vector<ui::GEdge> g; for (auto& e : E) g.push_back({e.u, e.v, e.w}); return g;
}
static int edgeIndex(const std::vector<Edge>& E, int u, int v) {
    for (int i = 0; i < (int)E.size(); i++) if ((E[i].u == u && E[i].v == v) || (E[i].u == v && E[i].v == u)) return i;
    return -1;
}
bool g_labAutoRun = false;   // used only by the headless screenshot tool
static bool RunButton(const char* label = "Run") { ImGui::Dummy(ImVec2(0, 2)); return ui::PrimaryButton(label, ImVec2(150, 34)) || g_labAutoRun; }
static void Result(const char* label, const std::string& v) {
    ui::Muted("%s", label); ImGui::SameLine(230); ImGui::TextUnformatted(v.c_str());
}
static void MiniBars(const char* id, const std::vector<long long>& v, int lo, int hi, float h = 120) {
    ImGui::PushID(id);
    float W = ImGui::GetContentRegionAvail().x;
    ImVec2 o = ImGui::GetCursorScreenPos(); ImGui::Dummy(ImVec2(W, h));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    long long mx = 1; for (auto x : v) mx = std::max(mx, std::llabs(x));
    float mid = o.y + h / 2, bw = W / std::max<size_t>(1, v.size());
    dl->AddLine(ImVec2(o.x, mid), ImVec2(o.x + W, mid), P.border);
    if (lo <= hi) dl->AddRectFilled(ImVec2(o.x + lo * bw, o.y), ImVec2(o.x + (hi + 1) * bw, o.y + h), P.accentSoft, 6);
    for (size_t i = 0; i < v.size(); i++) {
        float y = mid - (float)v[i] / mx * (h / 2 - 6);
        ImU32 c = ((int)i >= lo && (int)i <= hi) ? P.accent : ui::WithAlpha(P.muted, 0.45f);
        dl->AddRectFilled(ImVec2(o.x + i * bw + 1.5f, std::min(y, mid)), ImVec2(o.x + (i + 1) * bw - 1.5f, std::max(y, mid)), c, 2);
    }
    ImGui::PopID();
}
static void Timeline(const char* id, const std::vector<Interval>& v, const std::vector<int>& lane, int lanes, const std::vector<int>& hi) {
    ImGui::PushID(id);
    float W = ImGui::GetContentRegionAvail().x, rowH = 22;
    int L = std::max(1, lanes);
    ImVec2 o = ImGui::GetCursorScreenPos(); ImGui::Dummy(ImVec2(W, L * rowH + 22));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    int t0 = 8, t1 = 21; auto X = [&](float t) { return o.x + 40 + (W - 50) * (t - t0) / (t1 - t0); };
    for (int t = t0; t <= t1; t++) {
        dl->AddLine(ImVec2(X(t), o.y), ImVec2(X(t), o.y + L * rowH), ui::WithAlpha(P.border, 0.8f));
        dl->AddText(ui::fSmall, ui::fSmall->FontSize, ImVec2(X(t) - 6, o.y + L * rowH + 4), P.muted, fmt("%d", t).c_str());
    }
    for (int l = 0; l < L && lanes > 1; l++) dl->AddText(ui::fSmall, ui::fSmall->FontSize, ImVec2(o.x, o.y + l * rowH + 4), P.muted, fmt("H%d", l + 1).c_str());
    for (auto& x : v) {
        int l = lane.empty() ? 0 : lane[x.id];
        bool h = hi.empty() || std::find(hi.begin(), hi.end(), x.id) != hi.end();
        ImU32 c = lanes > 1 ? ui::CourseColor(l * 3 + 1, 0.85f) : (h ? P.accent : ui::WithAlpha(P.muted, 0.25f));
        float y = o.y + l * rowH + (lanes > 1 ? 3 : (x.id % 4) * 0.f + 3);
        dl->AddRectFilled(ImVec2(X((float)x.start) + 1, y), ImVec2(X((float)x.end) - 1, y + rowH - 6), c, 8);
        dl->AddText(ui::fSmall, ui::fSmall->FontSize, ImVec2(X((float)x.start) + 6, y + 1), IM_COL32_WHITE, fmt("E%d", x.id).c_str());
    }
    ImGui::PopID();
}

// --------------------------------------------------------------- panels
static void pSort(App& a) {
    static int n = 20000, kind = 0; static std::string out[2]; static double tm[3]; static SortStats st[2]; static bool ran = false, ok = false;
    ImGui::SetNextItemWidth(260); ImGui::SliderInt("records", &n, 1000, 200000, "%d", ImGuiSliderFlags_Logarithmic);
    ImGui::SetNextItemWidth(260); ImGui::Combo("input order", &kind, "random enrolments\0already sorted\0reverse sorted\0all equal (adversarial)\0");
    if (RunButton()) {
        std::vector<int> base(n);
        for (int i = 0; i < n; i++) base[i] = kind == 0 ? rnd(20, 180) : kind == 1 ? i : kind == 2 ? n - i : 60;
        auto m = base, q = base, s = base; st[0] = st[1] = SortStats();
        Timer t1; mergeSort(m, std::less<int>(), &st[0]); tm[0] = t1.ms();
        Timer t2; quickSort(q, std::less<int>(), &st[1]); tm[1] = t2.ms();
        Timer t3; std::sort(s.begin(), s.end()); tm[2] = t3.ms();
        ok = m == s && q == s; ran = true;
    }
    if (ran) {
        ui::CompareBars("sb", {"Time (ms)", "Comparisons (k)", "Moves (k)"}, {tm[0], st[0].comparisons / 1e3, st[0].moves / 1e3},
                        {tm[1], st[1].comparisons / 1e3, st[1].moves / 1e3}, "Merge sort", "Quick sort", "");
        Result("std::sort reference", fmt("%.3f ms", tm[2]));
        Result("Output check", ok ? "both outputs identical to std::sort" : "MISMATCH");
        ui::Muted("Merge sort is stable and always n log n. Median-of-three quick sort avoids the O(n^2) worst case on sorted input.");
    }
    ImGui::Separator();
    ui::Muted("Live use in the engine: sessions are ordered by difficulty with merge sort before placement; tables on the Data page sort with it too.");
    (void)a;
}

static void pSearch(App& a) {
    static int seats = 85; static int iterPos = -1, recPos = -1; static double tI = 0, tR = 0; static bool ran = false;
    RoomIndex ri; ri.build(a.ds);
    ImGui::SetNextItemWidth(200); ImGui::InputInt("seats needed", &seats);
    if (RunButton()) {
        iterPos = lowerBoundIter(ri.caps, seats); recPos = lowerBoundRec(ri.caps, seats, 0, (int)ri.caps.size());
        std::vector<int> q(200000); for (auto& x : q) x = rnd(10, 160);
        volatile int sink = 0;
        Timer t1; for (int x : q) sink += lowerBoundIter(ri.caps, x); tI = t1.ms();
        Timer t2; for (int x : q) sink += lowerBoundRec(ri.caps, x, 0, (int)ri.caps.size()); tR = t2.ms();
        ran = true;
    }
    if (ran) {
        auto show = [&](int p) { return p < (int)ri.order.size() ? fmt("%s (%d seats)", a.ds.rooms[ri.order[p]].name.c_str(), ri.caps[p]) : std::string("no room is big enough"); };
        Result("Iterative result", show(iterPos));
        Result("Recursive result", show(recPos));
        Result("200k lookups, iterative", fmt("%.2f ms", tI));
        Result("200k lookups, recursive", fmt("%.2f ms", tR));
        ui::Muted("Same answer, same O(log n) steps; the recursive version pays for function calls and O(log n) stack.");
    }
    ImGui::Separator();
    ImGui::Text("Sorted capacity index:");
    std::string s; for (size_t i = 0; i < ri.caps.size() && i < 40; i++) s += fmt("%d ", ri.caps[i]);
    ui::Muted("%s%s", s.c_str(), ri.caps.size() > 40 ? "..." : "");
}

static void pMaxSub(App& a) {
    static std::vector<long long> v; static SubRes r; static long long calls = 0; static bool ran = false;
    ui::Muted("Series = sessions scheduled in each weekly slot minus the average. The maximum subarray is the busiest continuous stretch of the week -> where extra rooms/staff are needed.");
    if (RunButton("Analyse week")) {
        v.assign(a.ds.totalSlots(), 0);
        if (auto* t = a.cur()) for (auto& p : t->placements) v[p.slot]++;
        else for (auto& x : v) x = rnd(0, (int)a.ds.rooms.size());
        long long sum = 0; for (auto x : v) sum += x;
        long long avg = v.empty() ? 0 : sum / (long long)v.size();
        for (auto& x : v) x -= avg;
        calls = 0; r = maxSubarrayDC(v, 0, (int)v.size() - 1, &calls); ran = true;
    }
    if (ran && !v.empty()) {
        MiniBars("ms", v, r.lo, r.hi);
        int P_ = a.ds.slotsPerDay;
        Result("Busiest window", fmt("%s %s  ->  %s %s", dayName(r.lo / P_), slotTime(r.lo % P_).c_str(), dayName(r.hi / P_), slotTime(r.hi % P_).c_str()));
        Result("Excess sessions in window", fmt("%lld", r.sum));
        Result("Recursive calls", fmt("%lld  (2n - 1 = %d)", calls, 2 * (int)v.size() - 1));
        Result("Brute-force check", maxSubarrayBrute(v).sum == r.sum ? "matches O(n^2) oracle" : "MISMATCH");
        if (!a.cur()) ui::Muted("(No timetable yet, random demand used. Generate one on the Timetable page for real data.)");
    }
}

static void pPow(App& a) {
    static long long fast = 0, naive = 0, mf = 0, mn = 0; static bool ran = false;
    long long R = (long long)a.ds.rooms.size() * a.ds.totalSlots(), S = a.ds.totalSessions();
    ui::Muted("Search-space size of the timetable problem = (rooms x slots)^sessions. We compute it mod 1,000,000,007.");
    Result("Base (room-slots)", fmt("%lld", R)); Result("Exponent (sessions)", fmt("%lld", S));
    if (RunButton()) { mf = mn = 0; fast = fastPowRec(R, S, 1000000007LL, &mf); naive = naivePow(R, S, 1000000007LL, &mn); ran = true; }
    if (ran) {
        Result("Fast power result", fmt("%lld", fast)); Result("Naive result", fmt("%lld", naive));
        ui::CompareBars("pw", {"Multiplications"}, {(double)mf}, {(double)mn}, "Fast (divide & conquer)", "Naive loop", "");
        Result("Size in decimal digits", fmt("about %.0f digits", S * std::log10((double)std::max(2LL, R))));
        ui::Muted("This is why exhaustive search is hopeless and we need greedy / bounded search.");
    }
}

static void pCeleb(App& a) {
    static int n = 12; static bool plant = true; static int res = -2; static long long q = 0; static std::vector<std::vector<int>> K;
    ui::Muted("knows[i][j] = faculty i defers to j. The 'celebrity' (everyone defers to them, they defer to nobody) is the natural timetable coordinator.");
    ImGui::SetNextItemWidth(200); ImGui::SliderInt("faculty", &n, 2, std::max(2, std::min(40, (int)a.ds.faculty.size())));
    ImGui::Checkbox("plant a coordinator", &plant);
    if (RunButton()) {
        K.assign(n, std::vector<int>(n, 0));
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) if (i != j) K[i][j] = rnd(0, 1);
        if (plant) { int c = rnd(0, n - 1); for (int i = 0; i < n; i++) if (i != c) { K[i][c] = 1; K[c][i] = 0; } }
        q = 0; res = findCelebrity(K, &q);
    }
    if (res != -2) {
        Result("Coordinator", res >= 0 ? a.ds.faculty[res % a.ds.faculty.size()].name : std::string("none exists"));
        Result("Questions asked", fmt("%lld  (vs n(n-1) = %d brute force)", q, n * (n - 1)));
    }
}

static void pStrassen(App&) {
    static int n = 128, leaf = 32; static double tc = 0, ts = 0; static long long oc = 0, os = 0; static bool same = false, ran = false;
    ui::Muted("Co-enrolment matrix = A^T x A where A[student][course] = 1 if enrolled. Entry (i,j) = students taking both courses -> courses that must not clash.");
    ImGui::SetNextItemWidth(220); ImGui::SliderInt("matrix size n", &n, 16, 384);
    ImGui::SetNextItemWidth(220); ImGui::SliderInt("leaf size", &leaf, 1, 128);
    if (RunButton()) {
        Mat A = matZero(n, n), At = matZero(n, n);
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) A[i][j] = rnd(0, 5) == 0;
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) At[i][j] = A[j][i];
        oc = os = 0;
        Timer t1; Mat C1 = multiplyClassical(At, A, &oc); tc = t1.ms();
        Timer t2; Mat C2 = multiplyStrassen(At, A, leaf, &os); ts = t2.ms();
        same = C1 == C2; ran = true;
    }
    if (ran) {
        ui::CompareBars("st", {"Time (ms)", "Scalar ops (M)"}, {tc, oc / 1e6}, {ts, os / 1e6}, "Classical O(n^3)", "Strassen O(n^2.81)", "");
        Result("Results identical", same ? "yes" : "NO");
        ui::Muted("Strassen wins only for large n; the leaf size (switch to classical) is the practical cross-over knob.");
    }
}

static std::vector<Interval> makeEvents(int k) {
    std::vector<Interval> v;
    for (int i = 0; i < k; i++) { int s = rnd(8, 18); v.push_back({s, std::min(21, s + rnd(1, 3)), i}); }
    return v;
}
static void pActivity(App&) {
    static int k = 14; static std::vector<Interval> ev; static std::vector<int> pick;
    ui::Muted("One seminar hall, many event requests (start-end hours). Greedy by earliest finish time maximises the number of events hosted.");
    ImGui::SetNextItemWidth(200); ImGui::SliderInt("requests", &k, 3, 30);
    if (RunButton("Generate & select")) { ev = makeEvents(k); pick = activitySelection(ev); }
    if (!ev.empty()) {
        Result("Events hosted", fmt("%zu of %zu", pick.size(), ev.size()));
        std::vector<Interval> sel; for (auto& e : ev) if (std::find(pick.begin(), pick.end(), e.id) != pick.end()) sel.push_back(e);
        ui::Muted("Selected (highlighted):"); Timeline("as", sel, {}, 1, {});
        ui::Muted("All requests:");
        std::vector<int> lane(ev.size()); int lanes = intervalPartitioning(ev, lane);
        Timeline("all", ev, lane, lanes, pick);
    }
}
static void pPartition(App&) {
    static int k = 16; static std::vector<Interval> ev; static std::vector<int> lane; static int lanes = 0;
    ui::Muted("Same requests, but now every event must happen: minimum number of halls = maximum overlap depth (greedy by start time + min-heap).");
    ImGui::SetNextItemWidth(200); ImGui::SliderInt("events", &k, 3, 40);
    if (RunButton("Generate & partition")) { ev = makeEvents(k); lanes = intervalPartitioning(ev, lane); }
    if (!ev.empty()) { Result("Halls needed", fmt("%d", lanes)); Timeline("ip", ev, lane, lanes, {}); }
}

static void pHuffman(App& a) {
    static HuffmanResult H; static bool ok = false, ran = false; static size_t len = 0;
    ui::Muted("Compress the exported timetable log before sending it to students' phones.");
    if (RunButton("Compress log")) {
        std::string s = a.cur() ? timetableLog(a.ds, *a.cur()) : std::string("Mon 09:00 CSE100 CSE-A LT-101 Dr. Mehta;\nMon 10:00 CSE101 CSE-A CR-102 Dr. Rao;\n");
        H = huffmanEncode(s); ok = huffmanDecode(H.encoded, H.codes) == s; len = s.size(); ran = true;
    }
    if (ran) {
        Result("Original", fmt("%lld bits (%zu chars)", H.originalBits, len));
        Result("Huffman", fmt("%lld bits  ->  %.1f%% of original", H.encodedBits, 100.0 * H.encodedBits / std::max(1LL, H.originalBits)));
        Result("Decode round-trip", ok ? "lossless" : "FAILED");
        std::vector<std::pair<long long, unsigned char>> f; for (auto& [c, x] : H.freq) f.push_back({x, c});
        std::sort(f.rbegin(), f.rend());
        if (ImGui::BeginTable("hc", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH, ImVec2(420, 0))) {
            ImGui::TableSetupColumn("Symbol"); ImGui::TableSetupColumn("Frequency"); ImGui::TableSetupColumn("Code"); ImGui::TableHeadersRow();
            for (size_t i = 0; i < f.size() && i < 10; i++) {
                unsigned char c = f[i].second;
                ImGui::TableNextRow(); ImGui::TableNextColumn();
                if (c == ' ') ImGui::TextUnformatted("space"); else if (c == '\n') ImGui::TextUnformatted("newline"); else ImGui::Text("%c", c);
                ImGui::TableNextColumn(); ImGui::Text("%lld", f[i].first);
                ImGui::TableNextColumn(); ImGui::TextUnformatted(H.codes[c].c_str());
            }
            ImGui::EndTable();
        }
    }
}

static void pDijkstra(App&) {
    static int src = 0, dst = 7; static std::vector<int> path; static std::vector<long long> d;
    ui::Muted("Walking minutes between campus buildings. Shortest route for a faculty member moving between back-to-back classes.");
    const char* names[] = {"Main Gate", "Block A", "Block B", "Library", "Block C", "Labs", "Block D", "Hostel"};
    ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("From"); ImGui::SameLine();
    ImGui::SetNextItemWidth(180); ImGui::Combo("##from", &src, names, 8); ImGui::SameLine();
    ImGui::TextUnformatted("to"); ImGui::SameLine();
    ImGui::SetNextItemWidth(180); ImGui::Combo("##to", &dst, names, 8);
    { std::vector<int> par; d = dijkstra(toAdj(8, CAMPUS_E), src, &par); path = buildPath(par, dst); }   // updates live
    std::vector<int> he; for (size_t i = 0; i + 1 < path.size(); i++) he.push_back(edgeIndex(CAMPUS_E, path[i], path[i + 1]));
    ui::GraphCanvas("dj", CAMPUS, toG(CAMPUS_E), he, path);
    if (!d.empty()) {
        std::string r; for (size_t i = 0; i < path.size(); i++) r += std::string(i ? " -> " : "") + names[path[i]];
        Result("Route", r); Result("Walking time", fmt("%lld min", d[dst]));
    }
}

static void pMST(App&) {
    static long long wp = -1, wk = -1; static std::vector<Edge> ep, ek; static double tp, tk;
    ui::Muted("Lay the campus Wi-Fi fibre backbone connecting all buildings with minimum cable (weights = cable length units).");
    if (RunButton("Build backbone")) {
        ep.clear(); ek.clear();
        Timer a1; wp = primMST(toAdj(8, CAMPUS_E), &ep); tp = a1.ms();
        Timer a2; wk = kruskalMST(8, CAMPUS_E, &ek); tk = a2.ms();
    }
    std::vector<int> he; for (auto& e : ek) he.push_back(edgeIndex(CAMPUS_E, e.u, e.v));
    ui::GraphCanvas("mst", CAMPUS, toG(CAMPUS_E), he, {});
    if (wp >= 0) {
        Result("Prim total", fmt("%lld  (%.3f ms, grows one tree with a heap)", wp, tp));
        Result("Kruskal total", fmt("%lld  (%.3f ms, sorted edges + union-find)", wk, tk));
        std::string o; for (auto& e : ek) o += fmt("(%d-%d:%lld) ", e.u, e.v, e.w);
        Result("Kruskal pick order", o);
    }
}

static void pKnap(App& a) {
    static int budget = 12; static std::vector<int> w; static std::vector<long long> v; static std::vector<std::string> nm; static std::vector<int> pick; static long long best = -1;
    int freeHours = 0; if (auto* t = a.cur()) freeHours = (int)a.ds.rooms.size() * a.ds.totalSlots() - t->m.placed;
    ui::Muted("Electives compete for spare room-hours. Weight = room-hours per week, value = students who requested it. 0/1: run it fully or not at all.");
    if (freeHours) ui::Muted("Spare room-hours in current timetable: %d", freeHours);
    if (w.empty()) {
        const char* E[] = {"Blockchain", "Quantum Computing", "Game Dev", "NLP", "Robotics", "Cyber Security", "UI/UX", "IoT", "AR/VR", "FinTech"};
        for (int i = 0; i < 10; i++) { nm.push_back(E[i]); w.push_back(rnd(2, 6)); v.push_back(rnd(20, 120)); }
    }
    ImGui::SetNextItemWidth(220); ImGui::SliderInt("room-hour budget", &budget, 1, 40);
    if (RunButton("Choose electives")) best = knapsack01(w, v, budget, &pick);
    if (ImGui::BeginTable("kn", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH, ImVec2(520, 0))) {
        ImGui::TableSetupColumn("Elective"); ImGui::TableSetupColumn("Room-hours"); ImGui::TableSetupColumn("Demand"); ImGui::TableSetupColumn("Chosen");
        ImGui::TableHeadersRow();
        for (int i = 0; i < 10; i++) {
            bool on = std::find(pick.begin(), pick.end(), i) != pick.end();
            ImGui::TableNextRow(); if (on) ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, P.goodSoft);
            ImGui::TableNextColumn(); ImGui::TextUnformatted(nm[i].c_str());
            ImGui::TableNextColumn(); ImGui::Text("%d", w[i]); ImGui::TableNextColumn(); ImGui::Text("%lld", v[i]);
            ImGui::TableNextColumn(); if (on) ui::Chip("YES", P.good, P.goodSoft);
        }
        ImGui::EndTable();
    }
    if (best >= 0) Result("Students served", fmt("%lld  (DP table %d x %d)", best, 11, budget + 1));
}

static void pMCM(App&) {
    static char dims[128] = "120,40,216,30,48,5"; static long long cost = -1, naive = 0; static std::string par;
    ui::Muted("Conflict-analysis pipeline multiplies a chain of matrices (students x courses x slots x rooms ...). The order changes the cost dramatically.");
    ImGui::SetNextItemWidth(320); ImGui::InputText("dimensions", dims, sizeof dims);
    if (RunButton("Optimise order")) {
        std::vector<int> d; char buf[128]; strncpy(buf, dims, 127); buf[127] = 0;
        for (char* t = strtok(buf, ", "); t; t = strtok(nullptr, ", ")) d.push_back(std::max(1, atoi(t)));
        if (d.size() >= 2) {
            cost = matrixChain(d, &par);
            naive = 0; long long rows = d[0];
            for (size_t i = 1; i + 1 < d.size(); i++) naive += rows * d[i] * d[i + 1];
        }
    }
    if (cost >= 0) {
        Result("Optimal order", par);
        ui::CompareBars("mc", {"Scalar multiplications"}, {(double)cost}, {(double)naive}, "DP optimal", "Left-to-right", "");
    }
}

static void pLCS(App& a) {
    static double stab = -1; static int room = 0; static std::vector<std::string> s1, s2, common;
    ui::Muted("After a re-schedule (alternative timetable), how much of each room's weekly sequence stayed the same? LCS = longest common subsequence of course codes.");
    if (!a.cur()) { ui::Muted("Generate a timetable first (Timetable page)."); return; }
    if (RunButton("Compare with an alternative")) {
        SchedOptions o; o.seed = 99; Timetable alt = schedule(a.ds, o);
        auto seq = [&](const Timetable& t, int r) {
            std::vector<std::string> s(a.ds.totalSlots(), "-");
            for (auto& p : t.placements) if (p.room == r) s[p.slot] = a.ds.courses[p.course].code;
            std::vector<std::string> out; for (auto& x : s) if (x != "-") out.push_back(x); return out;
        };
        long long tot = 0, same = 0;
        for (int r = 0; r < (int)a.ds.rooms.size(); r++) {
            auto x = seq(*a.cur(), r), y = seq(alt, r);
            tot += std::max(x.size(), y.size()); same += lcs(x, y);
        }
        stab = tot ? 100.0 * same / tot : 100;
        s1 = seq(*a.cur(), room); s2 = seq(alt, room); lcs(s1, s2, &common);
    }
    if (stab >= 0) {
        Result("Timetable stability", fmt("%.1f%% of room sequences preserved", stab));
        auto j = [](const std::vector<std::string>& v) { std::string s; for (auto& x : v) s += x + " "; return s; };
        Result(fmt("Room %s before", a.ds.rooms[room].name.c_str()).c_str(), j(s1));
        Result("after", j(s2));
        Result("LCS", j(common));
    }
}

static void pOBST(App& a) {
    static OBSTResult R; static long long balanced = 0; static std::vector<std::string> keys; static std::vector<long long> f;
    ui::Muted("Course-code lookup tree where popular courses (high lookup frequency = enrolment) sit near the root.");
    if (RunButton("Build tree")) {
        keys.clear(); f.clear();
        std::vector<int> idx; for (int i = 0; i < (int)a.ds.courses.size() && i < 9; i++) idx.push_back(i);
        std::sort(idx.begin(), idx.end(), [&](int x, int y) { return a.ds.courses[x].code < a.ds.courses[y].code; });
        for (int i : idx) { keys.push_back(a.ds.courses[i].code); f.push_back(rnd(1, 60)); }
        R = optimalBST(keys, f);
        // cost of a perfectly balanced BST for comparison
        std::function<long long(int, int, int)> bal = [&](int l, int r, int dep) -> long long {
            if (l > r) return 0;
            int m = (l + r) / 2;
            return f[m] * dep + bal(l, m - 1, dep + 1) + bal(m + 1, r, dep + 1);
        };
        balanced = bal(0, (int)keys.size() - 1, 1);
    }
    if (!keys.empty()) {
        std::string k; for (size_t i = 0; i < keys.size(); i++) k += fmt("%s:%lld  ", keys[i].c_str(), f[i]);
        Result("Keys : frequency", k);
        Result("Tree", R.shape);
        ui::CompareBars("ob", {"Expected comparisons x freq"}, {(double)R.cost}, {(double)balanced}, "Optimal BST", "Balanced BST", "");
    }
}

static void pBellman(App&) {
    static bool cycle = false; static std::vector<long long> d; static bool neg = false, ran = false;
    ui::Muted("Directed shuttle network. A negative weight = time credit (e.g. a priority shuttle). Bellman-Ford handles it and detects negative cycles; Dijkstra cannot.");
    ImGui::Checkbox("add a faulty credit loop (negative cycle)", &cycle);
    std::vector<Edge> E = {{0, 1, 4}, {0, 2, 5}, {1, 3, 3}, {2, 3, 2}, {3, 4, 4}, {3, 5, 5}, {4, 6, 3}, {5, 6, 6}, {6, 7, 5}, {5, 7, 4}, {2, 5, -3}};
    if (cycle) E.push_back({6, 3, -9});
    if (RunButton()) { d = bellmanFord(8, E, 0, neg); ran = true; }
    ui::GraphCanvas("bf", CAMPUS, toG(E), {}, {}, 240, true);
    if (ran) {
        if (neg) ui::Chip("NEGATIVE CYCLE DETECTED - distances undefined", P.bad, P.badSoft);
        else {
            std::string s; for (int i = 0; i < 8; i++) s += fmt("%s:%lld  ", CAMPUS[i].name, d[i]);
            Result("From Main Gate", s);
        }
    }
}

static void pFloyd(App&) {
    static std::vector<std::vector<long long>> D;
    ui::Muted("All-pairs walking times: used to penalise back-to-back classes in far-apart buildings.");
    if (RunButton()) {
        D.assign(8, std::vector<long long>(8, INF));
        for (int i = 0; i < 8; i++) D[i][i] = 0;
        for (auto& e : CAMPUS_E) D[e.u][e.v] = D[e.v][e.u] = e.w;
        D = floydWarshall(D);
    }
    if (!D.empty() && ImGui::BeginTable("fw", 9, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn(""); for (int i = 0; i < 8; i++) ImGui::TableSetupColumn(CAMPUS[i].name);
        ImGui::TableHeadersRow();
        long long mx = 1; for (auto& r : D) for (auto x : r) mx = std::max(mx, x);
        for (int i = 0; i < 8; i++) {
            ImGui::TableNextRow(); ImGui::TableNextColumn(); ImGui::TextUnformatted(CAMPUS[i].name);
            for (int j = 0; j < 8; j++) {
                ImGui::TableNextColumn();
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ui::WithAlpha(P.accent, 0.05f + 0.35f * D[i][j] / mx));
                ImGui::Text("%lld", D[i][j]);
            }
        }
        ImGui::EndTable();
    }
}

static void pTSP(App&) {
    static int k = 9; static std::vector<ui::GNode> nodes; static std::vector<std::string> names; static std::vector<int> tour; static long long cost = -1, nn = 0; static double tm = 0;
    ui::Muted("Exam invigilation round: start at the exam cell, visit every exam hall exactly once, return. Held-Karp DP is exact for small n.");
    ImGui::SetNextItemWidth(200); ImGui::SliderInt("exam halls", &k, 3, 13);
    if (RunButton("Plan route")) {
        nodes.clear(); names.clear();
        for (int i = 0; i < k; i++) { names.push_back(i == 0 ? "Exam Cell" : fmt("Hall %d", i)); nodes.push_back({nullptr, rnd(0, 100) / 100.f, rnd(0, 100) / 100.f}); }
        for (int i = 0; i < k; i++) nodes[i].name = names[i].c_str();
        std::vector<std::vector<long long>> d(k, std::vector<long long>(k));
        for (int i = 0; i < k; i++) for (int j = 0; j < k; j++)
            d[i][j] = (long long)std::lround(100 * std::hypot(nodes[i].x - nodes[j].x, nodes[i].y - nodes[j].y));
        Timer t; cost = tspHeldKarp(d, &tour); tm = t.ms();
        // nearest-neighbour heuristic for comparison
        std::vector<char> vis(k, 0); int cur = 0; vis[0] = 1; nn = 0;
        for (int s = 1; s < k; s++) { int b = -1; for (int j = 0; j < k; j++) if (!vis[j] && (b < 0 || d[cur][j] < d[cur][b])) b = j; nn += d[cur][b]; vis[b] = 1; cur = b; }
        nn += d[cur][0];
    }
    if (cost >= 0) {
        for (int i = 0; i < (int)nodes.size(); i++) nodes[i].name = names[i].c_str();
        std::vector<ui::GEdge> e; std::vector<int> he;
        for (size_t i = 0; i + 1 < tour.size(); i++) { e.push_back({tour[i], tour[i + 1], 0}); he.push_back((int)i); }
        for (auto& x : e) x.w = (long long)std::lround(100 * std::hypot(nodes[x.u].x - nodes[x.v].x, nodes[x.u].y - nodes[x.v].y));
        ui::GraphCanvas("tsp", nodes, e, he, {0}, 260);
        ui::CompareBars("ts", {"Tour length"}, {(double)cost}, {(double)nn}, "Held-Karp (optimal)", "Nearest neighbour", "");
        Result("DP time", fmt("%.2f ms for n = %d  (O(n^2 2^n))", tm, (int)nodes.size()));
    }
}

static void pNQ(App&) {
    static int n = 8; static NQueensResult R; static double tm = 0; static bool ran = false;
    ui::Muted("Validation of our backtracking framework: same prune-on-conflict idea as placing sessions without clashes.");
    ImGui::SetNextItemWidth(200); ImGui::SliderInt("n", &n, 4, 13);
    if (RunButton("Solve")) { Timer t; R = nQueens(n, true); tm = t.ms(); ran = true; }
    if (ran && !R.first.empty()) {
        int N = (int)R.first.size();
        Result("Solutions", fmt("%lld", R.solutions)); Result("Nodes visited", fmt("%lld  (n^n = %.2g)", R.nodes, std::pow((double)N, N)));
        Result("Time", fmt("%.2f ms", tm));
        float cell = std::min(34.f, 300.f / N); ImVec2 o = ImGui::GetCursorScreenPos(); ImGui::Dummy(ImVec2(cell * N, cell * N));
        ImDrawList* dl = ImGui::GetWindowDrawList();
        for (int r = 0; r <= N; r++) {
            dl->AddLine(ImVec2(o.x, o.y + r * cell), ImVec2(o.x + N * cell, o.y + r * cell), P.border);
            dl->AddLine(ImVec2(o.x + r * cell, o.y), ImVec2(o.x + r * cell, o.y + N * cell), P.border);
        }
        for (int r = 0; r < N; r++) dl->AddCircleFilled(ImVec2(o.x + (R.first[r] + 0.5f) * cell, o.y + (r + 0.5f) * cell), cell * 0.32f, P.accent);
    }
}

static void pSubset(App& a) {
    static int hall = 300; static SubsetResult R; static bool ran = false; static std::vector<long long> sizes; static std::vector<std::string> names;
    ui::Muted("Exam seating: pick whole batches whose sizes add up exactly to the hall capacity (no empty seats, no split batch).");
    ImGui::SetNextItemWidth(200); ImGui::InputInt("hall capacity", &hall);
    if (RunButton("Search")) {
        sizes.clear(); names.clear();
        std::map<int, int> g; for (auto& c : a.ds.courses) g[c.group] = c.students;
        for (auto& [k, v] : g) { if (sizes.size() >= 16) break; sizes.push_back(v); names.push_back(a.ds.groupNames[k]); }
        R = subsetSum(sizes, hall, false); ran = true;
    }
    if (ran) {
        std::string s; for (size_t i = 0; i < sizes.size(); i++) s += fmt("%s:%lld  ", names[i].c_str(), sizes[i]);
        Result("Batches", s);
        if (R.found) { std::string p; long long t = 0; for (int i : R.pick) { p += names[i] + " "; t += sizes[i]; } Result("Fill exactly with", fmt("%s = %lld", p.c_str(), t)); }
        else Result("Result", "no exact combination exists");
        Result("Nodes explored", fmt("%lld  (2^n = %lld)", R.nodes, 1LL << sizes.size()));
    }
}

static void pBB(App& a) {
    static int n = 7; static BBResult r[3]; static long long brute = -1; static bool ran = false; static double tm[3];
    ui::Muted("Exact decision: assign n faculty to n new courses (one each) minimising total preference penalty. Bound = cost so far + cheapest remaining choice per row.");
    ImGui::SetNextItemWidth(200); ImGui::SliderInt("faculty / courses", &n, 3, 10);
    if (RunButton("Solve with all three")) {
        std::vector<std::vector<long long>> c(n, std::vector<long long>(n));
        for (auto& row : c) for (auto& x : row) x = rnd(1, 40);
        for (int m = 0; m < 3; m++) { Timer t; r[m] = branchAndBoundAssign(c, (BBMode)m); tm[m] = t.ms(); }
        brute = n <= 9 ? assignBrute(c) : -1; ran = true;
    }
    if (ran) {
        if (ImGui::BeginTable("bb", 6, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH)) {
            ImGui::TableSetupColumn("Live-node order"); ImGui::TableSetupColumn("Best cost"); ImGui::TableSetupColumn("Expanded");
            ImGui::TableSetupColumn("Generated"); ImGui::TableSetupColumn("Max live"); ImGui::TableSetupColumn("Time ms");
            ImGui::TableHeadersRow();
            for (int m = 0; m < 3; m++) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn(); ImGui::TextUnformatted(bbName((BBMode)m));
                ImGui::TableNextColumn(); ImGui::Text("%lld", r[m].best);
                ImGui::TableNextColumn(); ImGui::Text("%lld", r[m].expanded);
                ImGui::TableNextColumn(); ImGui::Text("%lld", r[m].generated);
                ImGui::TableNextColumn(); ImGui::Text("%zu", r[m].maxLive);
                ImGui::TableNextColumn(); ImGui::Text("%.3f", tm[m]);
            }
            ImGui::EndTable();
        }
        if (brute >= 0) Result("Brute force (n!) check", fmt("%lld  %s", brute, brute == r[2].best ? "- all three optimal" : "- MISMATCH"));
        std::string asg; for (size_t i = 0; i < r[2].assign.size(); i++) asg += fmt("%s->C%d  ", a.ds.faculty[i % a.ds.faculty.size()].name.c_str(), r[2].assign[i] + 1);
        Result("Assignment", asg);
        ui::Muted("Least-cost explores the fewest nodes; FIFO keeps the most live nodes (memory); LIFO finds incumbents early.");
    }
}

static void pFlow(App& a) {
    static long long flow = -1, aug = 0; static std::vector<std::pair<std::string, std::pair<long long, long long>>> dept;
    ui::Muted("Network: source -> course (weekly hours) -> every compatible room (size & type) -> sink (slots per week). Max flow = most sessions any timetable can place.");
    if (RunButton("Compute max flow")) {
        int C = (int)a.ds.courses.size(), R = (int)a.ds.rooms.size(), T = a.ds.totalSlots();
        FlowNetwork F(C + R + 2); int s = C + R, t = s + 1;
        std::vector<int> se(C);
        for (int c = 0; c < C; c++) {
            se[c] = F.addEdge(s, c, a.ds.courses[c].hoursPerWeek);
            for (int r = 0; r < R; r++) if (a.ds.rooms[r].isLab == a.ds.courses[c].needsLab && a.ds.rooms[r].capacity >= a.ds.courses[c].students) F.addEdge(c, C + r, T);
        }
        for (int r = 0; r < R; r++) F.addEdge(C + r, t, T);
        flow = F.maxFlow(s, t); aug = F.augmentations;
        std::map<std::string, std::pair<long long, long long>> m;
        for (int c = 0; c < C; c++) { auto d = deptOf(a.ds.groupNames[a.ds.courses[c].group]); m[d].first += a.ds.courses[c].hoursPerWeek; m[d].second += F.flowOn(s, se[c]); }
        dept.assign(m.begin(), m.end());
    }
    if (flow >= 0) {
        Result("Max flow", fmt("%lld of %d required sessions", flow, a.ds.totalSessions()));
        Result("Augmenting paths", fmt("%lld", aug));
        for (auto& [d, v] : dept) {
            ImGui::Text("%s", d.c_str()); ImGui::SameLine(120);
            ui::Meter((float)v.second / std::max(1LL, v.first), v.second == v.first ? P.good : P.warn, 280);
            ImGui::SameLine(); ui::Muted("%lld / %lld hrs", v.second, v.first);
        }
        ui::Muted("This is an upper bound used on the Dashboard: if a strategy reaches it, its coverage is provably optimal.");
    }
}

static void pMatch(App& a) {
    static int k = 7; static std::vector<std::vector<int>> adj; static std::vector<int> mL; static int cnt = -1;
    static std::vector<std::string> nm; static std::vector<ui::GNode> nodes;
    ui::Muted("Two-sided assignment: teaching assistants <-> lab sessions. Edge = TA is qualified for that lab. Maximum matching staffs the most labs.");
    ImGui::SetNextItemWidth(200); ImGui::SliderInt("TAs / labs", &k, 3, 10);
    if (RunButton("Match")) {
        adj.assign(k, {});
        for (int u = 0; u < k; u++) for (int v = 0; v < k; v++) if (rnd(0, 3) == 0) adj[u].push_back(v);
        Matching M(k, k); M.adj = adj; cnt = M.solve(); mL = M.mL;
        nm.clear(); nodes.clear();
        std::vector<std::string> labs; for (auto& c : a.ds.courses) if (c.needsLab) labs.push_back(c.code);
        for (int i = 0; i < k; i++) nm.push_back(fmt("TA %c", 'A' + i));
        for (int i = 0; i < k; i++) nm.push_back(i < (int)labs.size() ? labs[i] : fmt("Lab %d", i + 1));
        for (int i = 0; i < 2 * k; i++) nodes.push_back({nullptr, i < k ? 0.f : 1.f, k > 1 ? (i % k) / (float)(k - 1) : 0.5f});
    }
    if (cnt >= 0) {
        for (int i = 0; i < 2 * k && i < (int)nodes.size(); i++) nodes[i].name = nm[i].c_str();
        std::vector<ui::GEdge> e; std::vector<int> he;
        for (int u = 0; u < (int)adj.size(); u++) for (int v : adj[u]) { if (mL[u] == v) he.push_back((int)e.size()); e.push_back({u, (int)adj.size() + v, 1}); }
        Result("Labs staffed", fmt("%d of %d  (verified equal to max-flow: %d)", cnt, (int)adj.size(), matchingViaFlow((int)adj.size(), (int)adj.size(), adj)));
        ui::GraphCanvas("bm", nodes, e, he, {}, 40.f * adj.size() + 40);
    }
}

static void pCRT(App&) {
    static int per[3] = {3, 4, 5}, off[3] = {2, 3, 1}; static CRTResult R; static bool ran = false;
    ui::Muted("Recurring events: e.g. lab maintenance every 3 days (day 2, 5, 8 ...), guest lecture every 4 days ... On which day do they all coincide?");
    for (int i = 0; i < 3; i++) {
        ImGui::PushID(i);
        ImGui::SetNextItemWidth(120); ImGui::InputInt("every (days)", &per[i]); ImGui::SameLine();
        ImGui::SetNextItemWidth(120); ImGui::InputInt("first on day", &off[i]);
        per[i] = std::max(1, per[i]); off[i] = std::max(0, off[i]);
        ImGui::PopID();
    }
    if (RunButton("Solve")) { R = crt({off[0], off[1], off[2]}, {per[0], per[1], per[2]}); ran = true; }
    if (ran) {
        if (R.ok) {
            Result("First common day", fmt("day %lld  (then every %lld days)", R.x, R.mod));
            long long check = R.x;
            Result("Check", fmt("%lld mod %d = %lld, mod %d = %lld, mod %d = %lld", check, per[0], check % per[0], per[1], check % per[1], per[2], check % per[2]));
        } else ui::Chip("NEVER COINCIDE (inconsistent congruences)", P.bad, P.badSoft);
    }
}

static void pStr(App& a) {
    static char pat[64] = "LAB-1"; static MatchResult R[4]; static double tm[4]; static size_t n = 0; static bool ran = false;
    ui::Muted("Search the timetable event log (e.g. every booking of a room, a faculty name or a course code).");
    ImGui::SetNextItemWidth(260); ImGui::InputText("pattern", pat, sizeof pat);
    if (RunButton("Search")) {
        std::string base = a.cur() ? timetableLog(a.ds, *a.cur()) : std::string("Mon 09:00 CSE100 CSE-A LAB-1 Dr. Mehta;\n");
        std::string text; while (text.size() < 400000) text += base;
        n = text.size(); std::string p = pat;
        Timer t0; R[0] = matchNaive(text, p); tm[0] = t0.ms();
        Timer t1; R[1] = matchRabinKarp(text, p); tm[1] = t1.ms();
        Timer t2; R[2] = matchAutomaton(text, p); tm[2] = t2.ms();
        Timer t3; R[3] = matchKMP(text, p); tm[3] = t3.ms();
        ran = true;
    }
    if (ran) {
        const char* nm[] = {"Naive", "Rabin-Karp", "Finite automaton", "KMP"};
        Result("Text length", fmt("%zu characters (log repeated)", n));
        if (ImGui::BeginTable("sm", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH, ImVec2(620, 0))) {
            ImGui::TableSetupColumn("Algorithm"); ImGui::TableSetupColumn("Matches"); ImGui::TableSetupColumn("Comparisons"); ImGui::TableSetupColumn("Time ms");
            ImGui::TableHeadersRow();
            for (int i = 0; i < 4; i++) {
                ImGui::TableNextRow(); ImGui::TableNextColumn(); ImGui::TextUnformatted(nm[i]);
                ImGui::TableNextColumn(); ImGui::Text("%zu", R[i].pos.size());
                ImGui::TableNextColumn(); ImGui::Text("%lld", R[i].comparisons);
                ImGui::TableNextColumn(); ImGui::Text("%.3f", tm[i]);
            }
            ImGui::EndTable();
        }
        bool agree = R[0].pos == R[1].pos && R[1].pos == R[2].pos && R[2].pos == R[3].pos;
        Result("All four agree", agree ? "yes" : "NO");
    }
}

// --------------------------------------------------------------- registry
struct AlgoItem { const char* unit; const char* name; const char* use; const char* cx; void (*fn)(App&); };
static const AlgoItem ITEMS[] = {
    {"Sorting & Searching", "Merge sort vs Quick sort", "Order sessions / enrolment records", "O(n log n) | avg O(n log n), worst O(n^2)", pSort},
    {"Sorting & Searching", "Binary search (iter & rec)", "Best-fit room by capacity", "O(log n)", pSearch},
    {"Divide & Conquer", "Maximum subarray", "Busiest stretch of the week", "T(n)=2T(n/2)+n = O(n log n)", pMaxSub},
    {"Divide & Conquer", "Fast powering", "Size of the search space", "T(n)=T(n/2)+1 = O(log n)", pPow},
    {"Divide & Conquer", "Celebrity discovery", "Find the timetable coordinator", "O(n) questions", pCeleb},
    {"Divide & Conquer", "Classical vs Strassen", "Course co-enrolment matrix", "O(n^3) vs O(n^2.807)", pStrassen},
    {"Greedy", "Activity selection", "Max events in one seminar hall", "O(n log n)", pActivity},
    {"Greedy", "Interval partitioning", "Min halls for all events", "O(n log n)", pPartition},
    {"Greedy", "Huffman coding", "Compress timetable export", "O(n + k log k)", pHuffman},
    {"Greedy", "Dijkstra", "Faculty walking route", "O((V+E) log V)", pDijkstra},
    {"Greedy", "Prim & Kruskal", "Campus network backbone", "O(E log V)", pMST},
    {"Dynamic Programming", "0/1 Knapsack", "Electives within spare room-hours", "O(nW)", pKnap},
    {"Dynamic Programming", "Matrix chain", "Order of matrix pipeline", "O(n^3)", pMCM},
    {"Dynamic Programming", "LCS", "Timetable stability after re-schedule", "O(nm)", pLCS},
    {"Dynamic Programming", "Optimal BST", "Course-code lookup tree", "O(n^3)", pOBST},
    {"Dynamic Programming", "Bellman-Ford", "Shuttle network with credits", "O(VE)", pBellman},
    {"Dynamic Programming", "Floyd-Warshall", "All-pairs building distances", "O(V^3)", pFloyd},
    {"Dynamic Programming", "TSP (Held-Karp)", "Exam invigilation round", "O(n^2 2^n)", pTSP},
    {"Backtracking & B&B", "N-Queens", "Validate backtracking engine", "O(n!) pruned", pNQ},
    {"Backtracking & B&B", "Subset sum", "Fill exam hall with whole batches", "O(2^n) pruned", pSubset},
    {"Backtracking & B&B", "Branch & bound (FIFO/LIFO/LC)", "Exact faculty-course assignment", "O(n!) worst, bounded", pBB},
    {"Flow & Matching", "Ford-Fulkerson", "Max placeable sessions (upper bound)", "O(E * f)", pFlow},
    {"Flow & Matching", "Bipartite matching", "TAs <-> lab sessions", "O(VE)", pMatch},
    {"Number Theory & Strings", "Chinese Remainder Theorem", "When recurring events coincide", "O(k log M)", pCRT},
    {"Number Theory & Strings", "Naive / RK / FA / KMP", "Search the event log", "O(nm) | O(n+m) | O(n) | O(n+m)", pStr},
};

int g_labSelect = -1;        // headless screenshot tool can pick a panel
void App::pageLab() {
    ui::PageHeader("Algorithm Lab", "Every mandatory syllabus algorithm, with a timetable or campus problem it solves. Pick one on the left, set inputs, press Run.");
    static int sel = 0;
    if (g_labSelect >= 0) sel = g_labSelect;
    int N = (int)(sizeof ITEMS / sizeof ITEMS[0]);
    ui::BeginCard("lablist", ImVec2(290, -1));
    const char* lastUnit = "";
    ImGui::BeginChild("ll", ImVec2(0, ImGui::GetContentRegionAvail().y));
    for (int i = 0; i < N; i++) {
        if (strcmp(lastUnit, ITEMS[i].unit) != 0) {
            lastUnit = ITEMS[i].unit;
            ImGui::Dummy(ImVec2(0, 4));
            ImGui::PushFont(ui::fSmall); ImGui::PushStyleColor(ImGuiCol_Text, P.muted); ImGui::TextUnformatted(lastUnit); ImGui::PopStyleColor(); ImGui::PopFont();
        }
        if (ImGui::Selectable(ITEMS[i].name, sel == i, 0, ImVec2(0, 26))) sel = i;
    }
    ImGui::EndChild();
    ui::EndCard();
    ImGui::SameLine();
    ui::BeginCard("labbody", ImVec2(0, -1));
    ImGui::BeginChild("lb", ImVec2(0, ImGui::GetContentRegionAvail().y));
    ui::Chip(ITEMS[sel].unit, P.accent, P.accentSoft);
    ImGui::PushFont(ui::fBig); ImGui::TextUnformatted(ITEMS[sel].name); ImGui::PopFont();
    ImGui::Text("Used for: %s", ITEMS[sel].use);
    ui::Chip(ITEMS[sel].cx, P.series[1], P.goodSoft);
    ImGui::Separator();
    ImGui::PushID(sel);
    ITEMS[sel].fn(*this);
    ImGui::PopID();
    ImGui::EndChild();
    ui::EndCard();
}
