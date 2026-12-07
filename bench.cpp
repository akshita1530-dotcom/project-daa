// bench.cpp - benchmark runner page + theory / report page
#include "app.h"
#include "ui.h"
#include "sorting.h"
#include "string_match.h"
#include "imgui.h"
#include <random>
#include <algorithm>
#include <fstream>
#include <filesystem>

using namespace tt;
using ui::P;
using ui::fmt;

static const char* SNAMES[] = {"Greedy", "Backtracking", "Matching"};

void runSchedBench(App& a) {
    a.schedBench.clear();
    struct Case { const char* name; GenParams p; Scenario s; };
    GenParams small = presetFor(Scenario::Normal); small.groups = 4; small.lectureRooms = 6; small.labRooms = 2; small.faculty = 8; small.minGroup = 40; small.maxGroup = 70;
    GenParams medium = presetFor(Scenario::Normal);
    GenParams mid2 = presetFor(Scenario::Normal); mid2.groups = 18; mid2.lectureRooms = 20; mid2.labRooms = 5; mid2.faculty = 32;
    GenParams large = presetFor(Scenario::LargeStress);
    GenParams adv = presetFor(Scenario::Adversarial);
    std::vector<Case> cases = {{"Small", small, Scenario::Normal}, {"Medium", medium, Scenario::Normal}, {"Med-Large", mid2, Scenario::Normal},
                               {"Large", large, Scenario::LargeStress}, {"Adversarial", adv, Scenario::Adversarial}};
    for (auto& c : cases) {
        Dataset ds = generateDataset(c.p, c.s);
        for (int s = 0; s < 3; s++) {
            SchedOptions o; o.strategy = (Strategy)s;
            Timetable t = schedule(ds, o);
            a.schedBench.push_back({c.name, SNAMES[s], t.m.totalSessions, t.m.placed, t.m.timeMs, t.m.roomUtil, t.m.seatFill, t.m.memBytes, t.m.softPenalty});
        }
    }
}

void runSortBench(App& a) {
    a.sortX.clear(); a.sortY.assign(3, {});
    std::mt19937 rng(1);
    for (int n : {1000, 5000, 20000, 50000, 100000, 200000}) {
        std::vector<int> base(n); for (auto& x : base) x = (int)(rng() % 1000);
        auto m = base, q = base, s = base;
        Timer t1; mergeSort(m, std::less<int>()); double a1 = t1.ms();
        Timer t2; quickSort(q, std::less<int>()); double a2 = t2.ms();
        Timer t3; std::sort(s.begin(), s.end()); double a3 = t3.ms();
        a.sortX.push_back(n >= 1000 ? fmt("%dk", n / 1000) : fmt("%d", n));
        a.sortY[0].push_back(a1); a.sortY[1].push_back(a2); a.sortY[2].push_back(a3);
    }
}

void runStrBench(App& a) {
    a.strX.clear(); a.strY.assign(4, {});
    std::string pat = std::string(24, 'a') + "b";              // adversarial for naive
    for (int n : {50000, 100000, 200000, 400000, 800000}) {
        std::string text(n, 'a');
        Timer t0; matchNaive(text, pat); double x0 = t0.ms();
        Timer t1; matchRabinKarp(text, pat); double x1 = t1.ms();
        Timer t2; matchAutomaton(text, pat); double x2 = t2.ms();
        Timer t3; matchKMP(text, pat); double x3 = t3.ms();
        a.strX.push_back(fmt("%dk", n / 1000));
        a.strY[0].push_back(x0); a.strY[1].push_back(x1); a.strY[2].push_back(x2); a.strY[3].push_back(x3);
    }
}

void App::pageBenchmarks() {
    ui::PageHeader("Benchmarks", "Time, memory, solution quality and scalability on small, medium, large and adversarial datasets.");
    if (ui::PrimaryButton("Run full benchmark suite", ImVec2(240, 38))) { runSchedBench(*this); runSortBench(*this); runStrBench(*this); notify("Benchmark suite finished"); }
    ImGui::SameLine();
    if (ui::GhostButton("Export results CSV", ImVec2(200, 38))) {
        std::filesystem::create_directories(exportDir);
        std::string path = std::string(exportDir) + "/benchmark.csv";
        std::ofstream o(path);
        o << "dataset,strategy,sessions,placed,time_ms,room_util,seat_fill,mem_bytes,soft_penalty\n";
        for (auto& r : schedBench) o << r.dataset << "," << r.strategy << "," << r.sessions << "," << r.placed << "," << r.timeMs << ","
                                     << r.util << "," << r.fill << "," << r.mem << "," << r.soft << "\n";
        o << "\nsort_n,merge_ms,quick_ms,std_ms\n";
        for (size_t i = 0; i < sortX.size(); i++) o << sortX[i] << "," << sortY[0][i] << "," << sortY[1][i] << "," << sortY[2][i] << "\n";
        o << "\ntext_n,naive_ms,rabin_karp_ms,automaton_ms,kmp_ms\n";
        for (size_t i = 0; i < strX.size(); i++) o << strX[i] << "," << strY[0][i] << "," << strY[1][i] << "," << strY[2][i] << "," << strY[3][i] << "\n";
        notify(o ? "Saved " + path : "Could not write " + path);
    }
    if (schedBench.empty()) { ui::Muted("Press the button to run (takes a few seconds; backtracking has a 1.5 s budget per run)."); return; }

    ui::BeginCard("sb");
    ui::SectionTitle("Timetable strategies");
    if (ImGui::BeginTable("sbt", 9, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH)) {
        for (const char* h : {"Dataset", "Strategy", "Sessions", "Placed", "Coverage", "Time ms", "Seat fill", "Memory KB", "Soft"}) ImGui::TableSetupColumn(h);
        ImGui::TableHeadersRow();
        for (auto& r : schedBench) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::TextUnformatted(r.dataset.c_str());
            ImGui::TableNextColumn(); ImGui::TextUnformatted(r.strategy.c_str());
            ImGui::TableNextColumn(); ImGui::Text("%d", r.sessions);
            ImGui::TableNextColumn(); ImGui::Text("%d", r.placed);
            ImGui::TableNextColumn(); ui::Meter((float)r.placed / std::max(1, r.sessions), r.placed == r.sessions ? P.good : P.warn, 90);
            ImGui::TableNextColumn(); ImGui::Text("%.3f", r.timeMs);
            ImGui::TableNextColumn(); ImGui::Text("%.1f%%", 100 * r.fill);
            ImGui::TableNextColumn(); ImGui::Text("%.1f", r.mem / 1024.0);
            ImGui::TableNextColumn(); ImGui::Text("%d", r.soft);
        }
        ImGui::EndTable();
    }
    ui::EndCard();

    float half = (ImGui::GetContentRegionAvail().x - 12) / 2;
    std::vector<std::string> xs; std::vector<std::vector<double>> tY(3), mY(3);
    for (size_t i = 0; i < schedBench.size(); i += 3) {
        xs.push_back(schedBench[i].dataset);
        for (int s = 0; s < 3; s++) { tY[s].push_back(schedBench[i + s].timeMs); mY[s].push_back(schedBench[i + s].mem / 1024.0); }
    }
    ui::BeginCard("tc", ImVec2(half, 0)); ui::SectionTitle("Running time per dataset");
    ui::LineChart("t", xs, tY, {"Greedy", "Backtracking", "Matching"}, "ms"); ui::EndCard();
    ImGui::SameLine();
    ui::BeginCard("mc", ImVec2(half, 0)); ui::SectionTitle("Working memory per dataset");
    ui::LineChart("m", xs, mY, {"Greedy", "Backtracking", "Matching"}, "KB"); ui::EndCard();

    ui::BeginCard("so", ImVec2(half, 0)); ui::SectionTitle("Sorting scalability (random input)");
    ui::LineChart("s", sortX, sortY, {"Merge sort", "Quick sort", "std::sort"}, "ms"); ui::EndCard();
    ImGui::SameLine();
    ui::BeginCard("st", ImVec2(half, 0)); ui::SectionTitle("String matching, adversarial text a...a / a^24 b");
    ui::LineChart("x", strX, strY, {"Naive", "Rabin-Karp", "Automaton", "KMP"}, "ms"); ui::EndCard();
}

// ================================================================ theory
static void table2(const char* id, std::initializer_list<const char*> head, const std::vector<std::vector<std::string>>& rows) {
    if (ImGui::BeginTable(id, (int)head.size(), ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH)) {
        for (auto h : head) ImGui::TableSetupColumn(h, ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();
        for (auto& r : rows) { ImGui::TableNextRow(); for (auto& c : r) { ImGui::TableNextColumn(); ImGui::TextWrapped("%s", c.c_str()); } }
        ImGui::EndTable();
    }
}

void App::pageTheory() {
    ui::PageHeader("Theory & Report", "Recurrences, asymptotic costs, complexity class of timetabling, the reduction, and the recommended production strategy.");

    ui::BeginCard("rec");
    ui::SectionTitle("Recurrence solutions (Master theorem)");
    table2("r", {"Algorithm", "Recurrence", "Case", "Solution"}, {
        {"Merge sort", "T(n) = 2T(n/2) + O(n)", "a=2, b=2, f=n = n^log_b a  (case 2)", "O(n log n)"},
        {"Quick sort", "avg 2T(n/2)+n | worst T(n-1)+n", "case 2 | arithmetic series", "O(n log n) | O(n^2)"},
        {"Binary search", "T(n) = T(n/2) + O(1)", "case 2", "O(log n)"},
        {"Maximum subarray (D&C)", "T(n) = 2T(n/2) + O(n)", "case 2", "O(n log n)"},
        {"Fast powering", "T(e) = T(e/2) + O(1)", "case 2", "O(log e)"},
        {"Classical (recursive) matmul", "T(n) = 8T(n/2) + O(n^2)", "case 1: n^3 dominates", "O(n^3)"},
        {"Strassen", "T(n) = 7T(n/2) + O(n^2)", "case 1: n^log2 7", "O(n^2.807)"},
    });
    ui::EndCard();

    ui::BeginCard("eng");
    ui::SectionTitle("Engine strategies (S sessions, T slots, R rooms, G batches, F faculty)");
    table2("e", {"Strategy", "Time", "Space", "Guarantee"}, {
        {"Greedy best-fit", "O(S log S + S T (log R + R))", "O((R+G+F) T)", "Always valid; fast; not always maximal"},
        {"Backtracking (MRV + B&B)", "O(b^S) worst, capped by node / time budget", "O((R+G+F) T + S) stack", "Exact when it finishes; greedy completion otherwise"},
        {"Slot-wise matching", "O(T (S + V E)) with Kuhn", "O((R+G+F) T + S R)", "Optimal room assignment inside each slot"},
        {"Validator (oracle)", "O(S + (R+G+F) T)", "O((R+G+F) T)", "Independent hard-constraint check"},
        {"Max-flow upper bound", "O(E * f)", "O(C R)", "No timetable can place more sessions"},
    });
    ui::EndCard();

    ui::BeginCard("np");
    ui::SectionTitle("Complexity class and reduction");
    ImGui::TextWrapped("Decision problem TIMETABLE: given courses, batches, faculty, rooms and k time slots, is there a clash-free schedule placing every session?");
    ImGui::BulletText("TIMETABLE is in NP: a proposed schedule is a certificate; our validator checks it in polynomial time.");
    ImGui::BulletText("Graph k-COLOURING <=p TIMETABLE (so TIMETABLE is NP-complete):");
    ImGui::Indent();
    ImGui::TextWrapped("vertex v -> course with one session;  edge (u,v) -> u and v share a batch (or a faculty member);  colour -> time slot, k colours -> k slots;  enough rooms of unlimited capacity.");
    ImGui::TextWrapped("A k-colouring gives a clash-free timetable (same colour = same slot = no shared batch). Conversely a timetable gives a colouring. The construction is O(V + E).");
    ImGui::Unindent();
    ImGui::BulletText("Consequence: no polynomial exact algorithm is known, so we use greedy heuristics, bounded backtracking and branch-and-bound.");
    ImGui::BulletText("Polynomial sub-problems we exploit: room assignment within one slot = bipartite matching (P); coverage upper bound = max flow (P).");
    ui::EndCard();

    ui::BeginCard("recm");
    ui::SectionTitle("Recommended production strategy");
    ImGui::BulletText("1. Precheck + Ford-Fulkerson bound: report impossible demand before scheduling.");
    ImGui::BulletText("2. Greedy best-fit (milliseconds even at 600+ sessions) produces the first timetable.");
    ImGui::BulletText("3. If placed < flow bound, run backtracking with a time budget to close the gap.");
    ImGui::BulletText("4. Re-optimise rooms per slot with bipartite matching when room supply changes.");
    ImGui::BulletText("5. Always validate with the independent checker; use LCS stability to keep re-schedules close to the old one.");
    if (!schedBench.empty()) {
        double g = 0, b = 0; for (auto& r : schedBench) { if (r.strategy == std::string("Greedy")) g += r.timeMs; if (r.strategy == std::string("Backtracking")) b += r.timeMs; }
        ui::Muted("From the latest benchmark: greedy total %.2f ms vs backtracking %.2f ms across all datasets.", g, b);
    }
    ui::EndCard();
}
