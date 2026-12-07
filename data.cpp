// data.cpp - generator, CSV I/O and exports
#include "data.h"
#include <random>
#include <fstream>
#include <sstream>
#include <map>
#include <filesystem>
#include <algorithm>

namespace tt {

static const char* DEPTS[] = {"CSE", "AIML", "ECE", "ME", "CIVIL", "DS"};
static const char* SUBJECTS[] = {"Data Structures", "Algorithms", "Discrete Maths", "Operating Systems", "DBMS",
                                 "Computer Networks", "Machine Learning", "Linear Algebra", "Probability",
                                 "Digital Logic", "Python Lab", "Physics", "Communication Skills", "Compiler Design",
                                 "Deep Learning", "Cloud Computing", "Signals & Systems", "Thermodynamics",
                                 "Web Technologies", "Software Engineering"};
static const char* FIRST[] = {"Dr. Mehta", "Dr. Rao", "Dr. Iyer", "Prof. Kapoor", "Dr. Sharma", "Prof. Nair", "Dr. Gupta",
                              "Dr. Verma", "Prof. Bose", "Dr. Khan", "Dr. Pillai", "Prof. Joshi", "Dr. Reddy", "Dr. Das",
                              "Prof. Sen", "Dr. Malik", "Dr. Bhatt", "Prof. Arora", "Dr. Chauhan", "Dr. Negi"};

GenParams presetFor(Scenario s) {
    GenParams p;
    switch (s) {
        case Scenario::Normal: break;
        case Scenario::CapacityShock: break; // same base, shock applied after generation
        case Scenario::LargeStress:
            p.groups = 36; p.coursesPerGroup = 6; p.lectureRooms = 38; p.labRooms = 10; p.faculty = 64; p.maxPerDay = 4; break;
        case Scenario::Adversarial:
            // few big rooms, big batches, few faculty -> heavy contention for the 90+ seat rooms
            p.groups = 12; p.coursesPerGroup = 6; p.lectureRooms = 7; p.labRooms = 2; p.faculty = 9; p.maxPerDay = 5;
            p.minGroup = 78; p.maxGroup = 95; break;
    }
    return p;
}

Dataset generateDataset(const GenParams& p, Scenario sc) {
    std::mt19937 rng(p.seed);
    auto rnd = [&](int a, int b) { return std::uniform_int_distribution<int>(a, b)(rng); };
    Dataset ds;
    ds.name = scenarioName(sc);
    ds.days = p.days; ds.slotsPerDay = p.slotsPerDay;

    // rooms: lecture halls with mixed capacities + labs
    static const int caps[] = {60, 60, 72, 72, 90, 90, 100, 120, 150};
    for (int i = 0; i < p.lectureRooms; i++) {
        Room r; r.id = i; r.capacity = caps[i % 9] + (i / 9) * 6; r.isLab = false; r.block = i % 4;
        r.name = std::string(r.capacity >= 100 ? "LT-" : "CR-") + std::to_string(101 + i);
        ds.rooms.push_back(r);
    }
    for (int i = 0; i < p.labRooms; i++) {
        Room r; r.id = p.lectureRooms + i; r.capacity = 70 + 25 * (i % 3); r.isLab = true; r.block = (i + 1) % 4;
        r.name = "LAB-" + std::to_string(1 + i);
        ds.rooms.push_back(r);
    }
    // faculty
    for (int i = 0; i < p.faculty; i++) {
        Faculty f; f.id = i; f.maxPerDay = p.maxPerDay;
        f.name = std::string(FIRST[i % 20]) + (i >= 20 ? " " + std::to_string(i / 20 + 1) : "");
        if (rnd(0, 4) == 0) { int d = rnd(0, p.days - 1); f.unavailable.push_back(d * p.slotsPerDay + rnd(0, p.slotsPerDay - 1)); }
        ds.faculty.push_back(f);
    }
    // groups + courses (faculty chosen = least loaded so far, random tie-break)
    std::vector<int> load(p.faculty, 0);
    int cid = 0;
    for (int g = 0; g < p.groups; g++) {
        std::string gname = std::string(DEPTS[g % 6]) + "-" + char('A' + (g / 6) % 26) + (g >= 156 ? std::to_string(g) : "");
        ds.groupNames.push_back(gname);
        int size = rnd(p.minGroup, p.maxGroup);
        for (int k = 0; k < p.coursesPerGroup; k++) {
            Course c; c.id = cid;
            int subj = (g * 3 + k * 7) % 20;
            c.title = SUBJECTS[subj];
            c.code = std::string(DEPTS[g % 6]) + std::to_string(100 + g * 10 + k);
            c.group = g;
            c.students = size;
            c.needsLab = (k == p.coursesPerGroup - 1) || c.title.find("Lab") != std::string::npos;
            c.hoursPerWeek = c.needsLab ? 2 : rnd(2, 4);
            int bestF = 0, bestKey = 1 << 30;
            for (int f = 0; f < p.faculty; f++) { int key = load[f] * 16 + rnd(0, 15); if (key < bestKey) { bestKey = key; bestF = f; } }
            c.facultyId = bestF; load[bestF] += c.hoursPerWeek;
            ds.courses.push_back(c);
            cid++;
        }
    }

    if (sc == Scenario::CapacityShock) {
        ds.name = "Capacity Shock";
        // 1) two largest lecture theatres closed for renovation
        std::vector<int> idx;
        for (int i = 0; i < (int)ds.rooms.size(); i++) if (!ds.rooms[i].isLab) idx.push_back(i);
        std::sort(idx.begin(), idx.end(), [&](int a, int b) { return ds.rooms[a].capacity > ds.rooms[b].capacity; });
        std::vector<int> drop(idx.begin(), idx.begin() + std::min<size_t>(2, idx.size()));
        std::vector<Room> keep;
        for (int i = 0; i < (int)ds.rooms.size(); i++)
            if (std::find(drop.begin(), drop.end(), i) == drop.end()) keep.push_back(ds.rooms[i]);
        for (int i = 0; i < (int)keep.size(); i++) keep[i].id = i;
        ds.rooms = keep;
        // 2) one lab down
        for (int i = 0; i < (int)ds.rooms.size(); i++) if (ds.rooms[i].isLab) { ds.rooms.erase(ds.rooms.begin() + i); break; }
        for (int i = 0; i < (int)ds.rooms.size(); i++) ds.rooms[i].id = i;
        // 3) three faculty on leave Monday + Tuesday morning
        for (int f = 0; f < std::min(3, (int)ds.faculty.size()); f++)
            for (int s = 0; s < ds.slotsPerDay + 3; s++) ds.faculty[f].unavailable.push_back(s);
        // 4) enrolment surge in two groups
        for (auto& c : ds.courses) if (c.group < 2) c.students = c.students * 5 / 4;
    }
    return ds;
}

// ---------------- CSV ----------------
static std::vector<std::string> splitCSV(const std::string& line) {
    std::vector<std::string> out; std::string cur; bool q = false;
    for (char ch : line) {
        if (ch == '"') q = !q;
        else if (ch == ',' && !q) { out.push_back(cur); cur.clear(); }
        else if (ch != '\r') cur += ch;
    }
    out.push_back(cur);
    for (auto& s : out) { while (!s.empty() && s.front() == ' ') s.erase(s.begin()); while (!s.empty() && s.back() == ' ') s.pop_back(); }
    return out;
}
static bool toInt(const std::string& s, int& v) {
    try { size_t p; v = std::stoi(s, &p); return p == s.size(); } catch (...) { return false; }
}

bool loadCSVFolder(const std::string& dir, Dataset& out, std::string& err) {
    namespace fs = std::filesystem;
    Dataset ds; ds.name = fs::path(dir).filename().string();
    auto open = [&](const std::string& f, std::ifstream& in) {
        in.open((fs::path(dir) / f).string());
        if (!in) { err = "Cannot open " + (fs::path(dir) / f).string(); return false; }
        std::string header; std::getline(in, header); return true;
    };
    std::string line; int ln;
    std::ifstream in;
    if (!open("rooms.csv", in)) return false;
    ln = 1;
    while (std::getline(in, line)) {
        ln++; if (line.find_first_not_of(" \r\t") == std::string::npos) continue;
        auto f = splitCSV(line);
        Room r; int lab = 0;
        if (f.size() < 5 || !toInt(f[0], r.id) || !toInt(f[2], r.capacity) || !toInt(f[3], lab) || !toInt(f[4], r.block)) {
            err = "rooms.csv line " + std::to_string(ln) + ": expected id,name,capacity,is_lab,block"; return false;
        }
        if (r.capacity <= 0) { err = "rooms.csv line " + std::to_string(ln) + ": capacity must be > 0"; return false; }
        r.name = f[1]; r.isLab = lab != 0; r.id = (int)ds.rooms.size();
        ds.rooms.push_back(r);
    }
    in.close(); in.clear();
    if (!open("faculty.csv", in)) return false;
    std::map<int, int> facIdx; ln = 1;
    while (std::getline(in, line)) {
        ln++; if (line.find_first_not_of(" \r\t") == std::string::npos) continue;
        auto f = splitCSV(line);
        Faculty fa; int id;
        if (f.size() < 3 || !toInt(f[0], id) || !toInt(f[2], fa.maxPerDay)) {
            err = "faculty.csv line " + std::to_string(ln) + ": expected id,name,max_per_day,unavailable"; return false;
        }
        if (fa.maxPerDay <= 0) { err = "faculty.csv line " + std::to_string(ln) + ": max_per_day must be > 0"; return false; }
        fa.name = f[1];
        if (f.size() > 3 && !f[3].empty()) {
            std::stringstream ss(f[3]); std::string tok;
            while (std::getline(ss, tok, ';')) { int s; if (toInt(tok, s)) fa.unavailable.push_back(s); }
        }
        fa.id = (int)ds.faculty.size(); facIdx[id] = fa.id;
        ds.faculty.push_back(fa);
    }
    in.close(); in.clear();
    if (!open("courses.csv", in)) return false;
    std::map<std::string, int> gIdx; ln = 1;
    while (std::getline(in, line)) {
        ln++; if (line.find_first_not_of(" \r\t") == std::string::npos) continue;
        auto f = splitCSV(line);
        Course c; int fid, lab;
        if (f.size() < 8 || !toInt(f[3], fid) || !toInt(f[5], c.students) || !toInt(f[6], c.hoursPerWeek) || !toInt(f[7], lab)) {
            err = "courses.csv line " + std::to_string(ln) + ": expected id,code,title,faculty_id,group,students,hours,needs_lab"; return false;
        }
        if (!facIdx.count(fid)) { err = "courses.csv line " + std::to_string(ln) + ": unknown faculty_id " + f[3]; return false; }
        if (c.students <= 0 || c.hoursPerWeek <= 0) { err = "courses.csv line " + std::to_string(ln) + ": students/hours must be > 0"; return false; }
        c.code = f[1]; c.title = f[2]; c.facultyId = facIdx[fid]; c.needsLab = lab != 0;
        if (!gIdx.count(f[4])) { gIdx[f[4]] = (int)ds.groupNames.size(); ds.groupNames.push_back(f[4]); }
        c.group = gIdx[f[4]]; c.id = (int)ds.courses.size();
        ds.courses.push_back(c);
    }
    if (ds.rooms.empty() || ds.courses.empty()) { err = "Dataset needs at least one room and one course"; return false; }
    out = ds; err.clear();
    return true;
}

bool saveCSVFolder(const std::string& dir, const Dataset& ds, std::string& err) {
    namespace fs = std::filesystem;
    std::error_code ec; fs::create_directories(dir, ec);
    std::ofstream r((fs::path(dir) / "rooms.csv").string()), f((fs::path(dir) / "faculty.csv").string()), c((fs::path(dir) / "courses.csv").string());
    if (!r || !f || !c) { err = "Cannot write into " + dir; return false; }
    r << "id,name,capacity,is_lab,block\n";
    for (auto& x : ds.rooms) r << x.id << "," << x.name << "," << x.capacity << "," << (x.isLab ? 1 : 0) << "," << x.block << "\n";
    f << "id,name,max_per_day,unavailable\n";
    for (auto& x : ds.faculty) {
        f << x.id << "," << x.name << "," << x.maxPerDay << ",";
        for (size_t i = 0; i < x.unavailable.size(); i++) f << (i ? ";" : "") << x.unavailable[i];
        f << "\n";
    }
    c << "id,code,title,faculty_id,group,students,hours,needs_lab\n";
    for (auto& x : ds.courses)
        c << x.id << "," << x.code << ",\"" << x.title << "\"," << x.facultyId << "," << ds.groupNames[x.group] << ","
          << x.students << "," << x.hoursPerWeek << "," << (x.needsLab ? 1 : 0) << "\n";
    return true;
}

static std::string jsonEsc(const std::string& s) {
    std::string o; for (char ch : s) { if (ch == '"' || ch == '\\') o += '\\'; o += ch; } return o;
}

bool exportTimetableCSV(const std::string& path, const Dataset& ds, const Timetable& t, std::string& err) {
    std::error_code ec; std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
    std::ofstream o(path);
    if (!o) { err = "Cannot write " + path; return false; }
    o << "day,time,course,title,group,faculty,room,students,capacity\n";
    auto P = t.placements;
    std::sort(P.begin(), P.end(), [](const Placement& a, const Placement& b) { return a.slot != b.slot ? a.slot < b.slot : a.room < b.room; });
    for (auto& p : P) {
        auto& c = ds.courses[p.course]; auto& r = ds.rooms[p.room];
        o << dayName(p.slot / ds.slotsPerDay) << "," << slotTime(p.slot % ds.slotsPerDay) << "," << c.code << ",\"" << c.title << "\","
          << ds.groupNames[c.group] << "," << ds.faculty[c.facultyId].name << "," << r.name << "," << c.students << "," << r.capacity << "\n";
    }
    return true;
}

bool exportTimetableJSON(const std::string& path, const Dataset& ds, const Timetable& t, std::string& err) {
    std::error_code ec; std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
    std::ofstream o(path);
    if (!o) { err = "Cannot write " + path; return false; }
    o << "{\n  \"dataset\": \"" << jsonEsc(ds.name) << "\",\n  \"strategy\": \"" << jsonEsc(t.strategy) << "\",\n";
    o << "  \"metrics\": {\"sessions\": " << t.m.totalSessions << ", \"placed\": " << t.m.placed << ", \"hard_violations\": "
      << t.m.hardViolations << ", \"soft_penalty\": " << t.m.softPenalty << ", \"room_utilization\": " << t.m.roomUtil
      << ", \"seat_fill\": " << t.m.seatFill << ", \"time_ms\": " << t.m.timeMs << "},\n  \"schedule\": [\n";
    for (size_t i = 0; i < t.placements.size(); i++) {
        auto& p = t.placements[i]; auto& c = ds.courses[p.course];
        o << "    {\"day\": \"" << dayName(p.slot / ds.slotsPerDay) << "\", \"time\": \"" << slotTime(p.slot % ds.slotsPerDay)
          << "\", \"course\": \"" << jsonEsc(c.code) << "\", \"group\": \"" << jsonEsc(ds.groupNames[c.group])
          << "\", \"faculty\": \"" << jsonEsc(ds.faculty[c.facultyId].name) << "\", \"room\": \"" << jsonEsc(ds.rooms[p.room].name) << "\"}"
          << (i + 1 < t.placements.size() ? "," : "") << "\n";
    }
    o << "  ],\n  \"unplaced\": [\n";
    for (size_t i = 0; i < t.diagnostics.size(); i++)
        o << "    {\"course\": \"" << jsonEsc(ds.courses[t.diagnostics[i].course].code) << "\", \"reason\": \"" << jsonEsc(t.diagnostics[i].reason) << "\"}"
          << (i + 1 < t.diagnostics.size() ? "," : "") << "\n";
    o << "  ]\n}\n";
    return true;
}

std::string timetableLog(const Dataset& ds, const Timetable& t) {
    auto P = t.placements;
    std::sort(P.begin(), P.end(), [](const Placement& a, const Placement& b) { return a.slot < b.slot; });
    std::string s;
    for (auto& p : P) {
        auto& c = ds.courses[p.course];
        s += std::string(dayName(p.slot / ds.slotsPerDay)) + " " + slotTime(p.slot % ds.slotsPerDay) + " " + c.code + " " +
             ds.groupNames[c.group] + " " + ds.rooms[p.room].name + " " + ds.faculty[c.facultyId].name + ";\n";
    }
    return s;
}

std::string deptOf(const std::string& g) { auto p = g.find('-'); return p == std::string::npos ? g : g.substr(0, p); }

} // namespace tt
