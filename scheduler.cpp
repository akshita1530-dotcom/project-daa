// scheduler.cpp - three timetable strategies built on the syllabus algorithms
//
//  1. Greedy Best-Fit        : merge-sort sessions by difficulty, then for each session pick the
//                              best-scoring (slot, room); room found by binary search on capacity.
//                              O(S * T * log R + S * T * k)
//  2. Backtracking (MRV+B&B) : depth-first search, most-constrained-session first, ordered values,
//                              bound on "unplaced" count, node budget with greedy completion.
//  3. Slot-wise Matching     : for every time slot pick a clash-free set of sessions, then assign
//                              rooms with maximum bipartite matching (Kuhn). O(T * (S + V*E))
#include "scheduler.h"
#include "searching.h"
#include "sorting.h"
#include "flow_np.h"
#include <random>
#include <cmath>
#include <algorithm>
#include <climits>

namespace tt {

namespace {

struct State {
    const Dataset& ds;
    int T, P, D, R, G, F, C;
    std::vector<char> roomBusy, groupBusy, facBusy, facUnavail;
    std::vector<int> facDay, courseDay, groupDay, dayLoad, placedCount;
    RoomIndex ri;
    std::vector<Placement> placements;
    std::vector<char> hasRoom;   // course has at least one room of right type & size

    explicit State(const Dataset& d) : ds(d) {
        P = d.slotsPerDay; D = d.days; T = P * D;
        R = (int)d.rooms.size(); F = (int)d.faculty.size(); C = (int)d.courses.size();
        G = (int)d.groupNames.size();
        for (auto& c : d.courses) G = std::max(G, c.group + 1);
        roomBusy.assign(R * T, 0); groupBusy.assign(G * T, 0); facBusy.assign(F * T, 0); facUnavail.assign(F * T, 0);
        for (auto& f : d.faculty) for (int s : f.unavailable) if (s >= 0 && s < T) facUnavail[f.id * T + s] = 1;
        facDay.assign(F * D, 0); courseDay.assign(C * D, 0); groupDay.assign(G * D, 0); dayLoad.assign(D, 0);
        placedCount.assign(C, 0);
        ri.build(d);
        hasRoom.assign(C, 0);
        for (auto& c : d.courses) for (auto& r : d.rooms) if (r.isLab == c.needsLab && r.capacity >= c.students) hasRoom[c.id] = 1;
    }
    size_t bytes() const {
        return roomBusy.size() + groupBusy.size() + facBusy.size() + facUnavail.size() +
               sizeof(int) * (facDay.size() + courseDay.size() + groupDay.size() + dayLoad.size() + placedCount.size()) +
               sizeof(int) * 2 * ri.order.size() + sizeof(Placement) * placements.capacity();
    }
    // time-slot feasibility for course c (group, faculty, availability, daily load)
    bool canSlot(int c, int t) const {
        const Course& co = ds.courses[c];
        if (groupBusy[co.group * T + t]) return false;
        int f = co.facultyId;
        if (facBusy[f * T + t] || facUnavail[f * T + t]) return false;
        if (facDay[f * D + t / P] >= ds.faculty[f].maxPerDay) return false;
        return true;
    }
    bool roomOk(int c, int r, int t) const {
        const Course& co = ds.courses[c]; const Room& rm = ds.rooms[r];
        return !roomBusy[r * T + t] && rm.capacity >= co.students && rm.isLab == co.needsLab;
    }
    // best-fit room via binary search on capacity, then scan upward for a free one of right type
    int bestRoom(int c, int t) const {
        int start = ri.firstFit(ds.courses[c].students);
        for (int k = start; k < (int)ri.order.size(); k++) { int r = ri.order[k]; if (roomOk(c, r, t)) return r; }
        return -1;
    }
    void place(int c, int t, int r) {
        const Course& co = ds.courses[c]; int d = t / P;
        roomBusy[r * T + t] = 1; groupBusy[co.group * T + t] = 1; facBusy[co.facultyId * T + t] = 1;
        facDay[co.facultyId * D + d]++; courseDay[c * D + d]++; groupDay[co.group * D + d]++; dayLoad[d]++; placedCount[c]++;
        placements.push_back({c, t, r});
    }
    void unplace(int c, int t, int r) {
        const Course& co = ds.courses[c]; int d = t / P;
        roomBusy[r * T + t] = 0; groupBusy[co.group * T + t] = 0; facBusy[co.facultyId * T + t] = 0;
        facDay[co.facultyId * D + d]--; courseDay[c * D + d]--; groupDay[co.group * D + d]--; dayLoad[d]--; placedCount[c]--;
        placements.pop_back();
    }
    // lower = better. same-course-same-day is a soft constraint, heavily penalised
    int score(int c, int t, int r) const {
        const Course& co = ds.courses[c]; int d = t / P, p = t % P;
        return courseDay[c * D + d] * 1000 + groupDay[co.group * D + d] * 25 + dayLoad[d] +
               (ds.rooms[r].capacity - co.students) / 5 + (p == P - 1 ? 6 : 0);
    }
};

std::vector<Session> expandSessions(const Dataset& ds) {
    std::vector<Session> s;
    for (auto& c : ds.courses) for (int k = 0; k < c.hoursPerWeek; k++) s.push_back({c.id, k});
    return s;
}

// most difficult first: labs, big classes, busy faculty
std::vector<Session> orderByDifficulty(const Dataset& ds, unsigned seed) {
    std::vector<int> facLoad(ds.faculty.size(), 0);
    for (auto& c : ds.courses) facLoad[c.facultyId] += c.hoursPerWeek;
    auto S = expandSessions(ds);
    std::vector<std::pair<long long, Session>> keyed;
    std::mt19937 rng(seed);
    for (auto& s : S) {
        auto& c = ds.courses[s.course];
        long long key = (c.needsLab ? 100000 : 0) + c.students * 10 + facLoad[c.facultyId] * 30;
        if (seed) key += std::uniform_int_distribution<int>(0, 400)(rng);
        keyed.push_back({key, s});
    }
    mergeSort(keyed, [](const std::pair<long long, Session>& a, const std::pair<long long, Session>& b) { return a.first > b.first; });
    std::vector<Session> out;
    for (auto& k : keyed) out.push_back(k.second);
    return out;
}

std::string explain(const State& st, int c) {
    const Dataset& ds = st.ds; const Course& co = ds.courses[c];
    int maxCap = -1;
    for (auto& r : ds.rooms) if (r.isLab == co.needsLab) maxCap = std::max(maxCap, r.capacity);
    if (maxCap < 0) return co.needsLab ? "No lab room exists" : "No lecture room exists";
    if (maxCap < co.students)
        return "Needs " + std::to_string(co.students) + " seats; largest " + (co.needsLab ? "lab" : "room") + " has " + std::to_string(maxCap);
    const Faculty& f = ds.faculty[co.facultyId];
    int load = 0; for (auto& x : ds.courses) if (x.facultyId == f.id) load += x.hoursPerWeek;
    int avail = 0;
    for (int d = 0; d < st.D; d++) {
        int free = 0; for (int p = 0; p < st.P; p++) if (!st.facUnavail[f.id * st.T + d * st.P + p]) free++;
        avail += std::min(free, f.maxPerDay);
    }
    if (load > avail) return f.name + " overloaded: " + std::to_string(load) + " hrs needed, " + std::to_string(avail) + " teachable";
    int fit = 0, freeSlots = 0;
    for (int r = 0; r < st.R; r++) if (ds.rooms[r].isLab == co.needsLab && ds.rooms[r].capacity >= co.students) {
        fit++; for (int t = 0; t < st.T; t++) if (!st.roomBusy[r * st.T + t]) freeSlots++;
    }
    if (freeSlots == 0) return "All " + std::to_string(fit) + " rooms with >= " + std::to_string(co.students) + " seats are fully booked";
    int gl = 0; for (auto& x : ds.courses) if (x.group == co.group) gl += x.hoursPerWeek;
    if (gl > st.T) return "Group " + ds.groupNames[co.group] + " has " + std::to_string(gl) + " hrs > " + std::to_string(st.T) + " slots";
    return "Every feasible slot blocked by group/faculty/room clashes";
}

void finishDiagnostics(State& st, Timetable& t) {
    for (int c = 0; c < st.C; c++) {
        int miss = st.ds.courses[c].hoursPerWeek - st.placedCount[c];
        for (int k = 0; k < miss; k++) t.diagnostics.push_back({c, explain(st, c)});
    }
}

// ---------------- Strategy 1: greedy ----------------
long long greedyPlace(State& st, const std::vector<Session>& order, unsigned seed) {
    long long nodes = 0;
    std::mt19937 rng(seed);
    for (auto& s : order) {
        int c = s.course, bestT = -1, bestR = -1, best = INT_MAX;
        for (int t = 0; t < st.T; t++) {
            if (!st.canSlot(c, t)) continue;
            int r = st.bestRoom(c, t); nodes++;
            if (r < 0) continue;
            int sc = st.score(c, t, r) + (seed ? std::uniform_int_distribution<int>(0, 8)(rng) : 0);
            if (sc < best) { best = sc; bestT = t; bestR = r; }
        }
        if (bestT >= 0) st.place(c, bestT, bestR);
    }
    return nodes;
}

// ---------------- Strategy 2: backtracking ----------------
struct BT {
    State& st;
    std::vector<Session> pending;   // unassigned sessions (static difficulty order)
    long long nodes = 0, limit;
    double timeLimit; Timer clock;
    int unplaced = 0, bestUnplaced = INT_MAX;
    std::vector<Placement> best;
    bool stop = false, hitLimit = false;
    BT(State& s, std::vector<Session> p, long long lim, double tl) : st(s), pending(std::move(p)), limit(lim), timeLimit(tl) {}

    int domainSize(int c, int cap) {
        int n = 0;
        for (int t = 0; t < st.T && n < cap; t++) if (st.canSlot(c, t) && st.bestRoom(c, t) >= 0) n++;
        return n;
    }
    void record() {
        int u = unplaced;
        if (u < bestUnplaced) { bestUnplaced = u; best = st.placements; }
        if (bestUnplaced == 0) stop = true;
    }
    void completeGreedily() {
        size_t before = st.placements.size();
        std::vector<Session> rest = pending;
        greedyPlace(st, rest, 0);
        int added = (int)(st.placements.size() - before);
        int save = unplaced; unplaced += (int)rest.size() - added;
        record();
        unplaced = save;
        while (st.placements.size() > before) { auto p = st.placements.back(); st.unplace(p.course, p.slot, p.room); }
    }
    void rec() {
        if (stop) return;
        if (++nodes > limit || ((nodes & 63) == 0 && clock.ms() > timeLimit)) { hitLimit = true; completeGreedily(); stop = true; return; }
        if (unplaced >= bestUnplaced) return;           // bound
        if (pending.empty()) { record(); return; }
        // MRV: most constrained among the first W pending sessions
        int W = std::min<int>(24, (int)pending.size()), pick = 0, bestDom = INT_MAX;
        for (int i = 0; i < W; i++) {
            int dsz = domainSize(pending[i].course, bestDom);
            if (dsz < bestDom) { bestDom = dsz; pick = i; if (dsz <= 1) break; }
        }
        Session s = pending[pick];
        pending.erase(pending.begin() + pick);
        int c = s.course;
        // value ordering: candidate (slot, best-fit room) sorted by soft score
        std::vector<std::pair<int, std::pair<int, int>>> cand;
        for (int t = 0; t < st.T; t++) if (st.canSlot(c, t)) { int r = st.bestRoom(c, t); if (r >= 0) cand.push_back({st.score(c, t, r), {t, r}}); }
        mergeSort(cand, [](const auto& a, const auto& b) { return a.first < b.first; });
        if (cand.size() > 6) cand.resize(6);           // beam on value ordering keeps the tree bounded
        for (auto& [sc, tr] : cand) {
            st.place(c, tr.first, tr.second);
            rec();
            st.unplace(c, tr.first, tr.second);
            if (stop) break;
        }
        if (!stop && cand.empty()) { unplaced++; rec(); unplaced--; } // dead end: leave session unplaced
        pending.insert(pending.begin() + pick, s);
    }
};

// ---------------- Strategy 3: slot-wise bipartite matching ----------------
long long matchingPlace(State& st, std::vector<Session> order) {
    long long work = 0;
    std::vector<char> done(order.size(), 0);
    std::vector<int> slotOrder;                       // interleave days to balance the week
    for (int p = 0; p < st.P; p++) for (int d = 0; d < st.D; d++) slotOrder.push_back(d * st.P + p);
    for (int pass = 0; pass < 2; pass++) {
        for (int t : slotOrder) {
            int d = t / st.P;
            std::vector<int> chosen;
            std::vector<char> gUsed(st.G, 0), fUsed(st.F, 0);
            for (int i = 0; i < (int)order.size(); i++) {
                if (done[i]) continue;
                int c = order[i].course; const Course& co = st.ds.courses[c];
                if (gUsed[co.group] || fUsed[co.facultyId] || !st.canSlot(c, t)) continue;
                if (pass == 0 && st.courseDay[c * st.D + d] > 0) continue;
                if (st.bestRoom(c, t) < 0) continue;      // no compatible free room in this slot
                chosen.push_back(i); gUsed[co.group] = 1; fUsed[co.facultyId] = 1;
            }
            if (chosen.empty()) continue;
            Matching M((int)chosen.size(), st.R);
            for (int a = 0; a < (int)chosen.size(); a++) {
                int c = order[chosen[a]].course;
                for (int k = st.ri.firstFit(st.ds.courses[c].students); k < (int)st.ri.order.size(); k++) {
                    int r = st.ri.order[k];
                    if (st.roomOk(c, r, t)) { M.adj[a].push_back(r); work++; }
                }
            }
            M.solve();
            for (int a = 0; a < (int)chosen.size(); a++) if (M.mL[a] >= 0) {
                st.place(order[chosen[a]].course, t, M.mL[a]); done[chosen[a]] = 1;
            }
        }
    }
    return work;
}

} // namespace

Timetable schedule(const Dataset& ds, const SchedOptions& opt) {
    Timetable t; t.strategy = strategyName(opt.strategy);
    if (opt.seed) t.strategy += " #" + std::to_string(opt.seed);
    Timer timer;
    State st(ds);
    auto order = orderByDifficulty(ds, opt.seed);
    size_t extra = sizeof(Session) * order.size();
    if (opt.strategy == Strategy::Greedy) {
        t.m.nodes = greedyPlace(st, order, opt.seed);
    } else if (opt.strategy == Strategy::Matching) {
        t.m.nodes = matchingPlace(st, order);
        extra += sizeof(int) * st.R * 8;
    } else {
        // sessions that can never fit any room are unplaced up front -> search focuses on real choices
        std::vector<Session> live; int dead = 0;
        for (auto& s : order) { if (st.hasRoom[s.course]) live.push_back(s); else dead++; }
        BT bt(st, live, opt.nodeLimit, opt.timeLimitMs);
        bt.unplaced = dead;
        bt.rec();
        t.m.nodes = bt.nodes; t.hitLimit = bt.hitLimit;
        // replay best solution into the state
        State fresh(ds);
        for (auto& p : bt.best) fresh.place(p.course, p.slot, p.room);
        extra += sizeof(Session) * order.size() + sizeof(Placement) * bt.best.size() * 2 + 64 * order.size(); // stack frames
        t.placements = fresh.placements;
        finishDiagnostics(fresh, t);
        t.m.timeMs = timer.ms();
        t.m.memBytes = fresh.bytes() + extra;
        evaluate(ds, t);
        return t;
    }
    t.placements = st.placements;
    finishDiagnostics(st, t);
    t.m.timeMs = timer.ms();
    t.m.memBytes = st.bytes() + extra;
    evaluate(ds, t);
    return t;
}

int countHardViolations(const Dataset& ds, const std::vector<Placement>& P, std::vector<std::string>* det) {
    int T = ds.totalSlots(), v = 0, G = (int)ds.groupNames.size();
    for (auto& c : ds.courses) G = std::max(G, c.group + 1);
    std::vector<int> room(ds.rooms.size() * T, 0), grp(G * T, 0), fac(ds.faculty.size() * T, 0);
    std::vector<int> facDay(ds.faculty.size() * ds.days, 0), perCourse(ds.courses.size(), 0);
    auto bad = [&](const std::string& s) { v++; if (det) det->push_back(s); };
    for (auto& p : P) {
        if (p.course < 0 || p.course >= (int)ds.courses.size() || p.room < 0 || p.room >= (int)ds.rooms.size() || p.slot < 0 || p.slot >= T) {
            bad("Placement out of range"); continue;
        }
        auto& c = ds.courses[p.course]; auto& r = ds.rooms[p.room];
        if (room[p.room * T + p.slot]++) bad(r.name + " double-booked");
        if (grp[c.group * T + p.slot]++) bad("Group " + ds.groupNames[c.group] + " clash");
        if (fac[c.facultyId * T + p.slot]++) bad(ds.faculty[c.facultyId].name + " clash");
        if (++facDay[c.facultyId * ds.days + p.slot / ds.slotsPerDay] > ds.faculty[c.facultyId].maxPerDay) bad(ds.faculty[c.facultyId].name + " over daily cap");
        for (int u : ds.faculty[c.facultyId].unavailable) if (u == p.slot) bad(ds.faculty[c.facultyId].name + " unavailable");
        if (r.capacity < c.students) bad(c.code + " exceeds " + r.name + " capacity");
        if (r.isLab != c.needsLab) bad(c.code + " room type mismatch");
        if (++perCourse[p.course] > c.hoursPerWeek) bad(c.code + " over-scheduled");
    }
    return v;
}

void evaluate(const Dataset& ds, Timetable& t) {
    Metrics& m = t.m;
    m.totalSessions = ds.totalSessions();
    m.placed = (int)t.placements.size();
    m.hardViolations = countHardViolations(ds, t.placements);
    int T = ds.totalSlots();
    m.roomUtil = ds.rooms.empty() ? 0 : (double)m.placed / (double)(ds.rooms.size() * T);
    double fill = 0;
    std::vector<int> perDay(ds.days, 0), cd(ds.courses.size() * ds.days, 0);
    for (auto& p : t.placements) {
        fill += (double)ds.courses[p.course].students / ds.rooms[p.room].capacity;
        perDay[p.slot / ds.slotsPerDay]++;
        cd[p.course * ds.days + p.slot / ds.slotsPerDay]++;
    }
    m.seatFill = m.placed ? fill / m.placed : 0;
    double mean = (double)m.placed / ds.days, var = 0;
    for (int x : perDay) var += (x - mean) * (x - mean);
    m.dayBalance = std::sqrt(var / ds.days);
    m.softPenalty = 0;
    for (int x : cd) if (x > 1) m.softPenalty += x - 1;
}

int capacityUpperBound(const Dataset& ds, long long* augmentations) {
    // source -> course (hours) -> compatible room (T) -> sink (T)
    int C = (int)ds.courses.size(), R = (int)ds.rooms.size(), T = ds.totalSlots();
    FlowNetwork F(C + R + 2); int s = C + R, t = s + 1;
    for (int c = 0; c < C; c++) {
        F.addEdge(s, c, ds.courses[c].hoursPerWeek);
        for (int r = 0; r < R; r++)
            if (ds.rooms[r].isLab == ds.courses[c].needsLab && ds.rooms[r].capacity >= ds.courses[c].students) F.addEdge(c, C + r, T);
    }
    for (int r = 0; r < R; r++) F.addEdge(C + r, t, T);
    long long f = F.maxFlow(s, t);
    if (augmentations) *augmentations = F.augmentations;
    return (int)f;
}

std::vector<std::string> precheck(const Dataset& ds) {
    std::vector<std::string> out;
    int T = ds.totalSlots();
    if (ds.rooms.empty()) out.push_back("ERROR: no rooms defined");
    if (ds.courses.empty()) out.push_back("ERROR: no courses defined");
    int lec = 0, lab = 0, maxLec = 0, maxLab = 0;
    for (auto& r : ds.rooms) { if (r.isLab) { lab++; maxLab = std::max(maxLab, r.capacity); } else { lec++; maxLec = std::max(maxLec, r.capacity); } }
    int needLec = 0, needLab = 0;
    for (auto& c : ds.courses) {
        (c.needsLab ? needLab : needLec) += c.hoursPerWeek;
        int cap = c.needsLab ? maxLab : maxLec;
        if (c.students > cap) out.push_back("CAPACITY: " + c.code + " has " + std::to_string(c.students) + " students, largest " + (c.needsLab ? "lab" : "room") + " seats " + std::to_string(cap));
        if (c.facultyId < 0 || c.facultyId >= (int)ds.faculty.size()) out.push_back("INVALID: " + c.code + " has no faculty");
    }
    if (needLec > lec * T) out.push_back("SUPPLY: lecture hours " + std::to_string(needLec) + " > lecture room-slots " + std::to_string(lec * T));
    if (needLab > lab * T) out.push_back("SUPPLY: lab hours " + std::to_string(needLab) + " > lab room-slots " + std::to_string(lab * T));
    for (auto& f : ds.faculty) {
        int load = 0; for (auto& c : ds.courses) if (c.facultyId == f.id) load += c.hoursPerWeek;
        int cap = std::min(T - (int)f.unavailable.size(), f.maxPerDay * ds.days);
        if (load > cap) out.push_back("WORKLOAD: " + f.name + " needs " + std::to_string(load) + " hrs, can teach " + std::to_string(cap));
    }
    for (int g = 0; g < (int)ds.groupNames.size(); g++) {
        int h = 0; for (auto& c : ds.courses) if (c.group == g) h += c.hoursPerWeek;
        if (h > T) out.push_back("GROUP: " + ds.groupNames[g] + " needs " + std::to_string(h) + " hrs > " + std::to_string(T) + " slots");
    }
    return out;
}

} // namespace tt
