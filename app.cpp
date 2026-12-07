// app.cpp - main pages: dashboard, data, timetable, compare (+ layout & navigation)
#include "app.h"
#include "ui.h"
#include "searching.h"
#include "sorting.h"
#include "imgui.h"
#include <algorithm>
#include <map>
#include <cstring>
#include <cmath>

using namespace tt;
using ui::P;
using ui::fmt;

static const char* STRATS[] = {"Greedy Best-Fit", "Backtracking (MRV + B&B)", "Slot-wise Bipartite Matching"};

void App::init() { loadScenario(Scenario::Normal); }

void App::notify(const std::string& m) { toast = m; toastUntil = ImGui::GetTime() + 3.0; }

void App::loadScenario(Scenario s) {
    scenario = s; params = presetFor(s);
    ds = generateDataset(params, s);
    onDatasetChanged(std::string("Loaded scenario: ") + scenarioName(s));
}

void App::onDatasetChanged(const std::string& msg) {
    warnings = precheck(ds);
    flowBound = capacityUpperBound(ds);
    runs.clear(); current = -1; cmpReady = false; viewIdx = 0;
    notify(msg);
}

void App::run(Strategy s, unsigned seed) {
    SchedOptions o; o.strategy = s; o.seed = seed;
    runs.push_back(schedule(ds, o));
    current = (int)runs.size() - 1;
    auto& t = runs.back();
    // if the batch on screen has nothing scheduled (e.g. it was blocked by a shock), jump to one that does
    if (viewMode == 0 && !t.placements.empty()) {
        bool any = false;
        for (auto& p : t.placements) if (ds.courses[p.course].group == viewIdx) { any = true; break; }
        if (!any) viewIdx = ds.courses[t.placements[0].course].group;
    }
    notify(fmt("%s placed %d/%d sessions in %.2f ms", t.strategy.c_str(), t.m.placed, t.m.totalSessions, t.m.timeMs));
}

// ======================================================= layout
void App::draw() {
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("##root", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                 ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoSavedSettings);
    ImGui::PopStyleVar();
    drawSidebar();
    ImGui::SameLine(0, 0);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, P.canvas);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(30, 24));
    ImGui::BeginChild("##content", ImVec2(0, 0), ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
    switch (page) {
        case 0: pageDashboard(); break;
        case 1: pageData(); break;
        case 2: pageTimetable(); break;
        case 3: pageCompare(); break;
        case 4: pageLab(); break;
        case 5: pageBenchmarks(); break;
        case 6: pageTheory(); break;
    }
    ImGui::EndChild();

    // toast
    if (ImGui::GetTime() < toastUntil) {
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        ImVec2 ts = ImGui::CalcTextSize(toast.c_str());
        ImVec2 br(vp->WorkPos.x + vp->WorkSize.x - 24, vp->WorkPos.y + vp->WorkSize.y - 24);
        ImVec2 tl(br.x - ts.x - 36, br.y - ts.y - 22);
        float a = (float)std::min(1.0, (toastUntil - ImGui::GetTime()) * 2.0);
        dl->AddRectFilled(tl, br, ui::WithAlpha(ui::dark ? IM_COL32(40, 42, 50, 255) : IM_COL32(28, 32, 36, 255), 0.94f * a), 12);
        dl->AddCircleFilled(ImVec2(tl.x + 16, (tl.y + br.y) / 2), 4, ui::WithAlpha(P.good, a));
        dl->AddText(ImVec2(tl.x + 26, tl.y + 11), ui::WithAlpha(IM_COL32_WHITE, a), toast.c_str());
    }
    ImGui::End();
}

void App::drawSidebar() {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, P.card);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 22));
    ImGui::BeginChild("##side", ImVec2(236, 0), ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 wp = ImGui::GetWindowPos(), ws = ImGui::GetWindowSize();
    dl->AddLine(ImVec2(wp.x + ws.x - 1, wp.y), ImVec2(wp.x + ws.x - 1, wp.y + ws.y), P.border);

    // brand
    ImVec2 p = ImGui::GetCursorScreenPos();
    dl->AddCircleFilled(ImVec2(p.x + 16, p.y + 16), 16, P.accent);
    dl->AddText(ui::fTitle, ui::fTitle->FontSize, ImVec2(p.x + 10, p.y + 6), IM_COL32_WHITE, "T");
    ImGui::SetCursorScreenPos(ImVec2(p.x + 42, p.y - 1));
    ImGui::BeginGroup();
    ImGui::PushFont(ui::fTitle); ImGui::TextUnformatted("Timetable Engine"); ImGui::PopFont();
    ImGui::PushFont(ui::fSmall); ImGui::PushStyleColor(ImGuiCol_Text, P.muted); ImGui::TextUnformatted("Project 11  |  DAA"); ImGui::PopStyleColor(); ImGui::PopFont();
    ImGui::EndGroup();
    ImGui::Dummy(ImVec2(0, 18));

    static const char* items[] = {"Dashboard", "Data & Inputs", "Timetable", "Compare Strategies", "Algorithm Lab", "Benchmarks", "Theory & Report"};
    static const char* hints[] = {"overview", "courses, rooms, faculty", "generate & view", "A vs B", "all syllabus algorithms", "time / memory / quality", "complexity, reduction"};
    ImGui::PushFont(ui::fSmall); ImGui::PushStyleColor(ImGuiCol_Text, P.muted); ImGui::TextUnformatted("MENU"); ImGui::PopStyleColor(); ImGui::PopFont();
    for (int i = 0; i < 7; i++) {
        ImGui::PushID(i);
        ImVec2 q = ImGui::GetCursorScreenPos();
        float w = ImGui::GetContentRegionAvail().x;
        bool sel = page == i;
        if (ImGui::InvisibleButton("nav", ImVec2(w, 46))) page = i;
        bool hov = ImGui::IsItemHovered();
        if (sel || hov) dl->AddRectFilled(q, ImVec2(q.x + w, q.y + 46), sel ? P.accentSoft : ui::WithAlpha(P.muted, 0.06f), 10);
        if (sel) dl->AddRectFilled(ImVec2(q.x, q.y + 12), ImVec2(q.x + 3, q.y + 34), P.accent, 2);
        dl->AddCircleFilled(ImVec2(q.x + 18, q.y + 23), 4, sel ? P.accent : ui::WithAlpha(P.muted, 0.5f));
        dl->AddText(ImVec2(q.x + 32, q.y + 5), sel ? P.accent : P.text, items[i]);
        dl->AddText(ui::fSmall, ui::fSmall->FontSize, ImVec2(q.x + 32, q.y + 25), P.muted, hints[i]);
        ImGui::PopID();
    }

    // footer
    float footerH = 120;
    if (ImGui::GetContentRegionAvail().y > footerH + 10) ImGui::SetCursorPosY(ImGui::GetWindowHeight() - footerH - 14);
    ImGui::Separator();
    ImGui::PushFont(ui::fSmall); ImGui::PushStyleColor(ImGuiCol_Text, P.muted); ImGui::TextUnformatted("ACTIVE DATASET"); ImGui::PopStyleColor(); ImGui::PopFont();
    ImGui::TextWrapped("%s", ds.name.c_str());
    ui::Muted("%zu courses  |  %zu rooms", ds.courses.size(), ds.rooms.size());
    if (ImGui::Checkbox("Dark mode", &darkMode)) ui::ApplyStyle(darkMode);
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
}

// ======================================================= dashboard
void App::pageDashboard() {
    ui::PageHeader("Dashboard", "Generate clash-free university timetables with balanced room utilisation. Pick a scenario, check the constraint diagnostics, then run a strategy.");

    ui::SectionTitle("1. Choose a scenario");
    for (int s = 0; s < 4; s++) {
        if (s) ImGui::SameLine();
        bool on = (int)scenario == s;
        if (on ? ui::PrimaryButton(scenarioName((Scenario)s), ImVec2(190, 40)) : ui::GhostButton(scenarioName((Scenario)s), ImVec2(190, 40)))
            loadScenario((Scenario)s);
    }
    static const char* desc[] = {
        "A regular semester: 8 batches, 12 rooms, balanced faculty load. Every strategy should place 100%.",
        "Two biggest lecture theatres + one lab closed, 3 faculty on leave Mon/Tue, 25% enrolment surge in two batches.",
        "36 batches, 216 courses, ~600 weekly sessions, 48 rooms. Tests scalability of each strategy.",
        "Large batches compete for only three 90+ seat rooms and few faculty: heavy contention, worst case for search."};
    ui::Muted("%s", desc[(int)scenario]);

    ImGui::Dummy(ImVec2(0, 4));
    float W = ImGui::GetContentRegionAvail().x, cw = (W - 5 * 10) / 6;
    int lab = 0; for (auto& r : ds.rooms) lab += r.isLab;
    ui::StatCard("c1", "COURSES", fmt("%zu", ds.courses.size()), fmt("%zu student batches", ds.groupNames.size()), P.series[0], cw); ImGui::SameLine();
    ui::StatCard("c2", "WEEKLY SESSIONS", fmt("%d", ds.totalSessions()), "lecture + lab hours", P.series[1], cw); ImGui::SameLine();
    ui::StatCard("c3", "ROOMS", fmt("%zu", ds.rooms.size()), fmt("%d lecture  |  %d labs", (int)ds.rooms.size() - lab, lab), P.series[2], cw); ImGui::SameLine();
    ui::StatCard("c4", "FACULTY", fmt("%zu", ds.faculty.size()), "with daily load caps", P.series[3], cw); ImGui::SameLine();
    ui::StatCard("c5", "ROOM-SLOT SUPPLY", fmt("%d", (int)ds.rooms.size() * ds.totalSlots()), fmt("%d days x %d periods", ds.days, ds.slotsPerDay), P.series[0], cw); ImGui::SameLine();
    ui::StatCard("c6", "MAX PLACEABLE", fmt("%d", flowBound), "Ford-Fulkerson upper bound", flowBound == ds.totalSessions() ? P.good : P.warn, cw);

    ImGui::Dummy(ImVec2(0, 4));
    float half = (W - 12) / 2;
    ui::BeginCard("diag", ImVec2(half, 360));
    ui::SectionTitle("2. Constraint diagnostics");
    if (warnings.empty()) {
        ui::Chip("ALL CHECKS PASSED", P.good, P.goodSoft);
        ui::Muted("Capacity, lab supply, faculty workload and batch hours are all within limits.");
    } else {
        ui::Chip(fmt("%zu ISSUES FOUND", warnings.size()).c_str(), P.warn, P.warnSoft);
        ImGui::BeginChild("wl", ImVec2(0, 0));
        for (auto& w : warnings) {
            auto colon = w.find(':');
            std::string kind = w.substr(0, colon), rest = colon == std::string::npos ? w : w.substr(colon + 2);
            ImU32 col = kind == "CAPACITY" ? P.bad : kind == "WORKLOAD" ? P.warn : P.accent;
            ui::Chip(kind.c_str(), col, ui::WithAlpha(col, 0.12f)); ImGui::SameLine();
            ImGui::TextWrapped("%s", rest.c_str());
        }
        ImGui::EndChild();
    }
    ui::EndCard();
    ImGui::SameLine();
    ui::BeginCard("run", ImVec2(half, 360));
    ui::SectionTitle("3. Run a strategy");
    for (int s = 0; s < 3; s++) {
        if (ui::PrimaryButton(fmt("Run %s", STRATS[s]).c_str(), ImVec2(-1, 36))) { run((Strategy)s); page = 2; }
    }
    ImGui::Dummy(ImVec2(0, 6));
    if (auto* t = cur()) {
        ui::Muted("Latest run");
        ImGui::Text("%s", t->strategy.c_str());
        ImGui::Text("Placed %d / %d", t->m.placed, t->m.totalSessions); ImGui::SameLine(200);
        ui::Meter((float)t->m.placed / std::max(1, t->m.totalSessions), P.good, 200);
        ImGui::Text("Room utilisation %.1f%%", 100 * t->m.roomUtil); ImGui::SameLine(200);
        ui::Meter((float)t->m.roomUtil, P.accent, 200);
        if (t->m.hardViolations == 0) ui::Chip("CLASH-FREE (verified by independent checker)", P.good, P.goodSoft);
        else ui::Chip(fmt("%d HARD VIOLATIONS", t->m.hardViolations).c_str(), P.bad, P.badSoft);
    } else {
        ui::Muted("No run yet. Pick a strategy above - you will be taken to the timetable view.");
    }
    ui::EndCard();

    ImGui::Dummy(ImVec2(0, 4));
    ui::BeginCard("pipeline");
    ui::SectionTitle("How the engine works");
    const char* steps[] = {"Load / generate", "Precheck + flow bound", "Order sessions (merge sort)", "Place (greedy / backtracking / matching)", "Validate (oracle)", "Export CSV / JSON"};
    for (int i = 0; i < 6; i++) {
        if (i) { ImGui::SameLine(); ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(P.muted), ">"); ImGui::SameLine(); }
        ui::Chip(fmt("%d  %s", i + 1, steps[i]).c_str(), P.accent, P.accentSoft);
    }
    ui::EndCard();
}

// ======================================================= data
void App::pageData() {
    ui::PageHeader("Data & Inputs", "Typed records for courses, rooms and faculty. Tables are sorted with our merge sort; lookups use iterative / recursive binary search.");
    static CourseIndex cidx; static RoomIndex ridx; static const Dataset* indexed = nullptr; static size_t indexedN = 0;
    if (indexed != &ds || indexedN != ds.courses.size() + ds.rooms.size() * 1000) { cidx.build(ds); ridx.build(ds); indexed = &ds; indexedN = ds.courses.size() + ds.rooms.size() * 1000; }

    if (ImGui::BeginTabBar("datatabs")) {
        if (ImGui::BeginTabItem("Courses")) {
            static int found = -1; static long long steps = 0; static bool rec = false;
            ImGui::SetNextItemWidth(220);
            ImGui::InputTextWithHint("##code", "course code e.g. CSE102", searchCode, sizeof searchCode);
            ImGui::SameLine(); ImGui::Checkbox("recursive", &rec);
            ImGui::SameLine();
            if (ui::PrimaryButton("Binary search")) { steps = 0; found = cidx.find(searchCode, rec, &steps); }
            if (found >= 0) { ImGui::SameLine(); ui::Chip(fmt("found in %lld steps (log2 n = %.1f)", steps, std::log2((double)ds.courses.size())).c_str(), P.good, P.goodSoft); }
            else if (steps) { ImGui::SameLine(); ui::Chip(fmt("not found after %lld steps", steps).c_str(), P.bad, P.badSoft); }

            static std::vector<int> order;
            if (order.size() != ds.courses.size()) { order.clear(); for (int i = 0; i < (int)ds.courses.size(); i++) order.push_back(i); }
            if (ImGui::BeginTable("courses", 7, ImGuiTableFlags_Sortable | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_Resizable, ImVec2(0, 0))) {
                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableSetupColumn("Code"); ImGui::TableSetupColumn("Title", ImGuiTableColumnFlags_WidthStretch, 2.f);
                ImGui::TableSetupColumn("Batch"); ImGui::TableSetupColumn("Faculty", ImGuiTableColumnFlags_WidthStretch, 1.5f);
                ImGui::TableSetupColumn("Students"); ImGui::TableSetupColumn("Hours/wk"); ImGui::TableSetupColumn("Type");
                ImGui::TableHeadersRow();
                if (ImGuiTableSortSpecs* sp = ImGui::TableGetSortSpecs()) if (sp->SpecsDirty && sp->SpecsCount > 0) {
                    int col = sp->Specs[0].ColumnIndex; bool asc = sp->Specs[0].SortDirection == ImGuiSortDirection_Ascending;
                    auto key = [&](int i) -> std::string {
                        auto& c = ds.courses[i];
                        switch (col) {
                            case 0: return c.code; case 1: return c.title; case 2: return ds.groupNames[c.group];
                            case 3: return ds.faculty[c.facultyId].name; case 4: return fmt("%06d", c.students);
                            case 5: return fmt("%03d", c.hoursPerWeek); default: return c.needsLab ? "Lab" : "Lecture";
                        }
                    };
                    mergeSort(order, [&](int a, int b) { return asc ? key(a) < key(b) : key(b) < key(a); });
                    sp->SpecsDirty = false;
                }
                for (int i : order) {
                    auto& c = ds.courses[i];
                    ImGui::TableNextRow();
                    if (i == found) ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, P.goodSoft);
                    ImGui::TableNextColumn(); ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::CourseText(c.id)), "%s", c.code.c_str());
                    ImGui::TableNextColumn(); ImGui::TextUnformatted(c.title.c_str());
                    ImGui::TableNextColumn(); ImGui::TextUnformatted(ds.groupNames[c.group].c_str());
                    ImGui::TableNextColumn(); ImGui::TextUnformatted(ds.faculty[c.facultyId].name.c_str());
                    ImGui::TableNextColumn(); ImGui::Text("%d", c.students);
                    ImGui::TableNextColumn(); ImGui::Text("%d", c.hoursPerWeek);
                    ImGui::TableNextColumn(); if (c.needsLab) ui::Chip("LAB", P.series[2], P.warnSoft); else ui::Muted("Lecture");
                }
                ImGui::EndTable();
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Rooms")) {
            static int seats = 75, hit = -1;
            ImGui::SetNextItemWidth(160); ImGui::InputInt("seats needed", &seats);
            ImGui::SameLine();
            if (ui::PrimaryButton("Find best-fit room")) {
                int k = ridx.firstFit(seats); hit = k < (int)ridx.order.size() ? ridx.order[k] : -1;
            }
            if (hit >= 0) { ImGui::SameLine(); ui::Chip(fmt("smallest room with >= %d seats: %s (%d)", seats, ds.rooms[hit].name.c_str(), ds.rooms[hit].capacity).c_str(), P.good, P.goodSoft); }
            if (ImGui::BeginTable("rooms", 5, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY)) {
                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableSetupColumn("Room"); ImGui::TableSetupColumn("Capacity"); ImGui::TableSetupColumn("Type");
                ImGui::TableSetupColumn("Block"); ImGui::TableSetupColumn("Usage in current timetable", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableHeadersRow();
                std::vector<int> used(ds.rooms.size(), 0);
                if (auto* t = cur()) for (auto& p : t->placements) used[p.room]++;
                for (int k : ridx.order) {
                    auto& r = ds.rooms[k];
                    ImGui::TableNextRow();
                    if (k == hit) ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, P.goodSoft);
                    ImGui::TableNextColumn(); ImGui::TextUnformatted(r.name.c_str());
                    ImGui::TableNextColumn(); ImGui::Text("%d", r.capacity);
                    ImGui::TableNextColumn(); if (r.isLab) ui::Chip("LAB", P.series[2], P.warnSoft); else ui::Muted("Lecture");
                    ImGui::TableNextColumn(); ImGui::Text("Block %c", 'A' + r.block);
                    ImGui::TableNextColumn();
                    float f = (float)used[k] / ds.totalSlots();
                    ui::Meter(f, P.accent, 220); ImGui::SameLine(); ui::Muted("%d/%d", used[k], ds.totalSlots());
                }
                ImGui::EndTable();
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Faculty")) {
            if (ImGui::BeginTable("fac", 5, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY)) {
                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableSetupColumn("Name"); ImGui::TableSetupColumn("Max/day"); ImGui::TableSetupColumn("Unavailable slots");
                ImGui::TableSetupColumn("Weekly load"); ImGui::TableSetupColumn("Load vs capacity", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableHeadersRow();
                for (auto& f : ds.faculty) {
                    int load = 0; for (auto& c : ds.courses) if (c.facultyId == f.id) load += c.hoursPerWeek;
                    int cap = std::min(ds.totalSlots() - (int)f.unavailable.size(), f.maxPerDay * ds.days);
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn(); ImGui::TextUnformatted(f.name.c_str());
                    ImGui::TableNextColumn(); ImGui::Text("%d", f.maxPerDay);
                    ImGui::TableNextColumn(); ImGui::Text("%zu", f.unavailable.size());
                    ImGui::TableNextColumn(); ImGui::Text("%d hrs", load);
                    ImGui::TableNextColumn(); ui::Meter((float)load / std::max(1, cap), load > cap ? P.bad : P.good, 220);
                    ImGui::SameLine(); ui::Muted("%d / %d", load, cap);
                }
                ImGui::EndTable();
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Generator & Files")) {
            float half = (ImGui::GetContentRegionAvail().x - 12) / 2;
            ui::BeginCard("gen", ImVec2(half, 0));
            ui::SectionTitle("Synthetic data generator");
            static int sc = 0; sc = (int)scenario;
            ImGui::SetNextItemWidth(260);
            if (ImGui::Combo("scenario", &sc, "Normal Semester\0Capacity Shock\0Large-Data Stress\0Adversarial\0")) { scenario = (Scenario)sc; params = presetFor(scenario); }
            ImGui::SetNextItemWidth(260); ImGui::SliderInt("batches", &params.groups, 1, 60);
            ImGui::SetNextItemWidth(260); ImGui::SliderInt("courses / batch", &params.coursesPerGroup, 1, 8);
            ImGui::SetNextItemWidth(260); ImGui::SliderInt("lecture rooms", &params.lectureRooms, 1, 80);
            ImGui::SetNextItemWidth(260); ImGui::SliderInt("lab rooms", &params.labRooms, 0, 20);
            ImGui::SetNextItemWidth(260); ImGui::SliderInt("faculty", &params.faculty, 1, 120);
            ImGui::SetNextItemWidth(260); ImGui::SliderInt("max classes / day", &params.maxPerDay, 1, 6);
            ImGui::SetNextItemWidth(260); ImGui::SliderInt("days", &params.days, 1, 6);
            ImGui::SetNextItemWidth(260); ImGui::SliderInt("periods / day", &params.slotsPerDay, 2, 8);
            int seed = (int)params.seed; ImGui::SetNextItemWidth(260);
            if (ImGui::InputInt("seed", &seed)) params.seed = (unsigned)std::max(0, seed);
            if (ui::PrimaryButton("Generate dataset", ImVec2(260, 36))) {
                ds = generateDataset(params, scenario);
                onDatasetChanged(fmt("Generated %zu courses", ds.courses.size()));
            }
            ui::EndCard();
            ImGui::SameLine();
            ui::BeginCard("files", ImVec2(half, 0));
            ui::SectionTitle("CSV import / export");
            ui::Muted("Folder must contain rooms.csv, faculty.csv, courses.csv (see data/sample). Invalid rows are rejected with the line number.");
            ImGui::SetNextItemWidth(-1); ImGui::InputText("##dir", csvDir, sizeof csvDir);
            if (ui::PrimaryButton("Load folder", ImVec2(160, 34))) {
                Dataset nd; std::string err;
                if (loadCSVFolder(csvDir, nd, err)) { ds = nd; onDatasetChanged("Loaded " + std::string(csvDir)); }
                else notify("Error: " + err);
            }
            ImGui::SameLine();
            if (ui::GhostButton("Save current dataset", ImVec2(200, 34))) {
                std::string err;
                if (saveCSVFolder(csvDir, ds, err)) notify("Saved CSVs to " + std::string(csvDir)); else notify("Error: " + err);
            }
            ui::EndCard();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}

// ======================================================= timetable
void App::pageTimetable() {
    ui::PageHeader("Timetable", "Generate a schedule, browse it by batch, room or faculty, and inspect why anything could not be placed.");

    ImGui::SetNextItemWidth(280);
    ImGui::Combo("##strat", &strategySel, STRATS, 3);
    ImGui::SameLine();
    if (ui::PrimaryButton("Generate timetable")) run((Strategy)strategySel);
    ImGui::SameLine();
    if (ui::GhostButton("Alternative schedule")) run((Strategy)strategySel, altSeed++);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Same strategy with randomised tie-breaking -> a different valid timetable");
    if (!runs.empty()) {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(260);
        if (ImGui::BeginCombo("##hist", fmt("Run %d: %s", current + 1, runs[current].strategy.c_str()).c_str())) {
            for (int i = 0; i < (int)runs.size(); i++)
                if (ImGui::Selectable(fmt("Run %d: %s  (%d placed)", i + 1, runs[i].strategy.c_str(), runs[i].m.placed).c_str(), i == current)) current = i;
            ImGui::EndCombo();
        }
    }
    Timetable* t = cur();
    if (!t) {
        ImGui::Dummy(ImVec2(0, 30));
        ui::BeginCard("empty");
        ui::SectionTitle("No timetable yet");
        ui::Muted("Choose a strategy and press Generate timetable.");
        ui::EndCard();
        return;
    }
    ImGui::SameLine(); ImGui::Dummy(ImVec2(10, 0)); ImGui::SameLine();
    if (ui::GhostButton("Export CSV")) {
        std::string err, path = std::string(exportDir) + "/timetable.csv";
        notify(exportTimetableCSV(path, ds, *t, err) ? "Saved " + path : "Error: " + err);
    }
    ImGui::SameLine();
    if (ui::GhostButton("Export JSON")) {
        std::string err, path = std::string(exportDir) + "/timetable.json";
        notify(exportTimetableJSON(path, ds, *t, err) ? "Saved " + path : "Error: " + err);
    }

    // metrics
    float W = ImGui::GetContentRegionAvail().x, cw = (W - 5 * 10) / 6;
    ui::StatCard("m1", "PLACED", fmt("%d / %d", t->m.placed, t->m.totalSessions), fmt("flow bound %d", flowBound), t->m.placed == flowBound ? P.good : P.warn, cw); ImGui::SameLine();
    ui::StatCard("m2", "HARD VIOLATIONS", fmt("%d", t->m.hardViolations), t->m.hardViolations ? "check failed" : "clash-free, verified", t->m.hardViolations ? P.bad : P.good, cw); ImGui::SameLine();
    ui::StatCard("m3", "ROOM UTILISATION", fmt("%.1f%%", 100 * t->m.roomUtil), "of all room-slots", P.series[0], cw); ImGui::SameLine();
    ui::StatCard("m4", "SEAT FILL", fmt("%.1f%%", 100 * t->m.seatFill), "students / capacity", P.series[1], cw); ImGui::SameLine();
    ui::StatCard("m5", "SOFT PENALTY", fmt("%d", t->m.softPenalty), fmt("day balance sd %.1f", t->m.dayBalance), P.series[2], cw); ImGui::SameLine();
    ui::StatCard("m6", "RUN TIME", fmt("%.2f ms", t->m.timeMs), fmt("%lld steps%s", t->m.nodes, t->hitLimit ? ", budget hit" : ""), P.series[3], cw);

    // view selector
    ImGui::Dummy(ImVec2(0, 2));
    ImGui::RadioButton("By batch", &viewMode, 0); ImGui::SameLine();
    ImGui::RadioButton("By room", &viewMode, 1); ImGui::SameLine();
    ImGui::RadioButton("By faculty", &viewMode, 2); ImGui::SameLine();
    int n = viewMode == 0 ? (int)ds.groupNames.size() : viewMode == 1 ? (int)ds.rooms.size() : (int)ds.faculty.size();
    if (viewIdx >= n) viewIdx = 0;
    auto nameOf = [&](int i) { return viewMode == 0 ? ds.groupNames[i] : viewMode == 1 ? ds.rooms[i].name + fmt(" (%d)", ds.rooms[i].capacity) : ds.faculty[i].name; };
    ImGui::SetNextItemWidth(240);
    if (n > 0 && ImGui::BeginCombo("##ent", nameOf(viewIdx).c_str())) {
        for (int i = 0; i < n; i++) if (ImGui::Selectable(nameOf(i).c_str(), i == viewIdx)) viewIdx = i;
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    if (ImGui::ArrowButton("prev", ImGuiDir_Left) && n) viewIdx = (viewIdx + n - 1) % n;
    ImGui::SameLine();
    if (ImGui::ArrowButton("next", ImGuiDir_Right) && n) viewIdx = (viewIdx + 1) % n;

    std::vector<int> cell(ds.totalSlots(), -1);
    for (int i = 0; i < (int)t->placements.size(); i++) {
        auto& p = t->placements[i]; auto& c = ds.courses[p.course];
        bool match = viewMode == 0 ? c.group == viewIdx : viewMode == 1 ? p.room == viewIdx : c.facultyId == viewIdx;
        if (match) cell[p.slot] = i;
    }
    float gridH = std::max(260.f, ImGui::GetContentRegionAvail().y - (t->diagnostics.empty() ? 10.f : 170.f));
    if (ImGui::BeginTable("grid", ds.days + 1, ImGuiTableFlags_BordersInner | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchSame, ImVec2(0, gridH))) {
        ImGui::TableSetupScrollFreeze(1, 1);
        ImGui::TableSetupColumn("Time", ImGuiTableColumnFlags_WidthFixed, 70);
        for (int d = 0; d < ds.days; d++) ImGui::TableSetupColumn(dayName(d));
        ImGui::TableHeadersRow();
        float rowH = std::max(64.f, (gridH - 40) / std::max(1, ds.slotsPerDay));
        for (int p = 0; p < ds.slotsPerDay; p++) {
            ImGui::TableNextRow(0, rowH);
            ImGui::TableNextColumn();
            ImGui::PushStyleColor(ImGuiCol_Text, P.muted); ImGui::Text("%s", slotTime(p).c_str()); ImGui::PopStyleColor();
            for (int d = 0; d < ds.days; d++) {
                ImGui::TableNextColumn();
                int idx = cell[d * ds.slotsPerDay + p];
                if (idx < 0) continue;
                auto& pl = t->placements[idx]; auto& c = ds.courses[pl.course]; auto& r = ds.rooms[pl.room];
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ui::CourseColor(c.id, ui::dark ? 0.22f : 0.16f));
                ImGui::BeginGroup();
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::CourseText(c.id)), "%s", c.code.c_str());
                ImGui::PushFont(ui::fSmall);
                ImGui::TextUnformatted(c.title.c_str());
                ImGui::PushStyleColor(ImGuiCol_Text, P.muted);
                if (viewMode == 0) ImGui::Text("%s  |  %s", r.name.c_str(), ds.faculty[c.facultyId].name.c_str());
                else if (viewMode == 1) ImGui::Text("%s  |  %s", ds.groupNames[c.group].c_str(), ds.faculty[c.facultyId].name.c_str());
                else ImGui::Text("%s  |  %s", ds.groupNames[c.group].c_str(), r.name.c_str());
                ImGui::PopStyleColor(); ImGui::PopFont();
                ImGui::EndGroup();
                if (ImGui::IsItemHovered()) {
                    ImGui::BeginTooltip();
                    ImGui::Text("%s - %s", c.code.c_str(), c.title.c_str());
                    ImGui::Text("Batch %s, %d students%s", ds.groupNames[c.group].c_str(), c.students, c.needsLab ? " (lab)" : "");
                    ImGui::Text("Room %s, %d seats (fill %.0f%%)", r.name.c_str(), r.capacity, 100.0 * c.students / r.capacity);
                    ImGui::Text("Faculty %s", ds.faculty[c.facultyId].name.c_str());
                    ImGui::EndTooltip();
                }
            }
        }
        ImGui::EndTable();
    }

    if (!t->diagnostics.empty()) {
        ui::BeginCard("unplaced", ImVec2(0, 150));
        std::map<int, std::pair<int, std::string>> agg;
        for (auto& d : t->diagnostics) { agg[d.course].first++; agg[d.course].second = d.reason; }
        ui::Chip(fmt("%zu SESSIONS UNPLACED", t->diagnostics.size()).c_str(), P.warn, P.warnSoft);
        ImGui::SameLine(); ui::Muted("Diagnostics explain the binding constraint for each course.");
        for (auto& [c, v] : agg) {
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::CourseText(c)), "%s", ds.courses[c].code.c_str());
            ImGui::SameLine(110); ui::Muted("x%d", v.first); ImGui::SameLine(150); ImGui::TextUnformatted(v.second.c_str());
        }
        ui::EndCard();
    }
}

// ======================================================= compare
void App::pageCompare() {
    ui::PageHeader("Compare Strategies", "Run two strategies on exactly the same input and compare correctness, running time, memory and solution quality.");
    ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("A"); ImGui::SameLine();
    ImGui::SetNextItemWidth(280); ImGui::Combo("##A", &cmpA, STRATS, 3);
    ImGui::SameLine(); ImGui::TextUnformatted("  vs  B"); ImGui::SameLine();
    ImGui::SetNextItemWidth(280); ImGui::Combo("##B", &cmpB, STRATS, 3);
    ImGui::SameLine();
    if (ui::PrimaryButton("Run both")) {
        SchedOptions a; a.strategy = (Strategy)cmpA; ca = schedule(ds, a);
        SchedOptions b; b.strategy = (Strategy)cmpB; cb = schedule(ds, b);
        cmpReady = true;
        notify("Comparison ready");
    }
    ui::Muted("Dataset: %s  |  %d sessions  |  Ford-Fulkerson upper bound on placeable sessions = %d", ds.name.c_str(), ds.totalSessions(), flowBound);
    if (!cmpReady) return;

    float W = ImGui::GetContentRegionAvail().x, half = (W - 12) / 2;
    ui::BeginCard("tbl", ImVec2(half, 0));
    ui::SectionTitle("Side by side");
    if (ImGui::BeginTable("cmp", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH)) {
        ImGui::TableSetupColumn("Metric", ImGuiTableColumnFlags_WidthStretch, 1.4f);
        ImGui::TableSetupColumn("A"); ImGui::TableSetupColumn("B"); ImGui::TableSetupColumn("Better");
        ImGui::TableHeadersRow();
        auto row = [&](const char* name, double a, double b, bool higherBetter, const char* f) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::TextUnformatted(name);
            ImGui::TableNextColumn(); ImGui::Text(f, a);
            ImGui::TableNextColumn(); ImGui::Text(f, b);
            ImGui::TableNextColumn();
            if (std::abs(a - b) < 1e-9) ui::Muted("tie");
            else { bool aw = higherBetter ? a > b : a < b; ui::Chip(aw ? "A" : "B", P.good, P.goodSoft); }
        };
        row("Sessions placed", ca.m.placed, cb.m.placed, true, "%.0f");
        row("Hard violations", ca.m.hardViolations, cb.m.hardViolations, false, "%.0f");
        row("Soft penalty (same-day repeats)", ca.m.softPenalty, cb.m.softPenalty, false, "%.0f");
        row("Seat fill %", 100 * ca.m.seatFill, 100 * cb.m.seatFill, true, "%.1f");
        row("Day balance (std-dev)", ca.m.dayBalance, cb.m.dayBalance, false, "%.2f");
        row("Running time (ms)", ca.m.timeMs, cb.m.timeMs, false, "%.3f");
        row("Steps explored", (double)ca.m.nodes, (double)cb.m.nodes, false, "%.0f");
        row("Working memory (KB)", ca.m.memBytes / 1024.0, cb.m.memBytes / 1024.0, false, "%.1f");
        ImGui::EndTable();
    }
    ui::EndCard();
    ImGui::SameLine();
    ui::BeginCard("bars", ImVec2(half, 0));
    ui::SectionTitle("Visual comparison");
    ui::CompareBars("cb", {"Placed", "Seat fill %", "Time (ms)", "Memory (KB)", "Soft penalty"},
                    {(double)ca.m.placed, 100 * ca.m.seatFill, ca.m.timeMs, ca.m.memBytes / 1024.0, (double)ca.m.softPenalty},
                    {(double)cb.m.placed, 100 * cb.m.seatFill, cb.m.timeMs, cb.m.memBytes / 1024.0, (double)cb.m.softPenalty},
                    fmt("A: %s", STRATS[cmpA]).c_str(), fmt("B: %s", STRATS[cmpB]).c_str(), "");
    ui::EndCard();

    ui::BeginCard("verdict");
    ui::SectionTitle("Verdict");
    auto optimal = [&](const Timetable& t) { return t.m.placed == flowBound; };
    ImGui::BulletText("Correctness: both schedules were re-checked by the independent validator -> %d and %d hard violations.", ca.m.hardViolations, cb.m.hardViolations);
    ImGui::BulletText("Coverage: A placed %d, B placed %d. Max-flow bound is %d, so %s.", ca.m.placed, cb.m.placed, flowBound,
                      optimal(ca) && optimal(cb) ? "both are provably optimal on coverage"
                      : optimal(ca) ? "only A reaches the bound" : optimal(cb) ? "only B reaches the bound" : "the remaining gap is caused by clashes, not room supply");
    ImGui::BulletText("Speed: %s was %.1fx faster (%.3f ms vs %.3f ms).", ca.m.timeMs <= cb.m.timeMs ? "A" : "B",
                      std::max(ca.m.timeMs, cb.m.timeMs) / std::max(1e-6, std::min(ca.m.timeMs, cb.m.timeMs)), std::min(ca.m.timeMs, cb.m.timeMs), std::max(ca.m.timeMs, cb.m.timeMs));
    ImGui::BulletText("Quality: seat fill %.1f%% vs %.1f%%, soft penalty %d vs %d.", 100 * ca.m.seatFill, 100 * cb.m.seatFill, ca.m.softPenalty, cb.m.softPenalty);
    if (ca.hitLimit || cb.hitLimit) ImGui::BulletText("Backtracking hit its search budget and finished greedily (bounded exact search).");
    if (ui::GhostButton("Open A in timetable view")) { runs.push_back(ca); current = (int)runs.size() - 1; page = 2; }
    ImGui::SameLine();
    if (ui::GhostButton("Open B in timetable view")) { runs.push_back(cb); current = (int)runs.size() - 1; page = 2; }
    ui::EndCard();
}
