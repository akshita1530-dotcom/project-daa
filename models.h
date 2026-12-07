// models.h - typed records for the University Timetable & Classroom Allocation Engine
#pragma once
#include <string>
#include <vector>
#include <chrono>
#include <cstdio>

namespace tt {

struct Room {
    int id = 0;
    std::string name;
    int capacity = 0;
    bool isLab = false;
    int block = 0;               // building block (used by campus graph algorithms)
};

struct Faculty {
    int id = 0;
    std::string name;
    int maxPerDay = 4;            // workload cap per day
    std::vector<int> unavailable; // global slot indices where faculty can't teach
};

struct Course {
    int id = 0;
    std::string code;
    std::string title;
    int facultyId = 0;
    int group = 0;                // student batch: two courses of same group can't clash
    int students = 0;
    int hoursPerWeek = 3;
    bool needsLab = false;
};

struct Dataset {
    std::string name = "Empty";
    int days = 5;
    int slotsPerDay = 6;
    std::vector<Room> rooms;
    std::vector<Faculty> faculty;
    std::vector<Course> courses;
    std::vector<std::string> groupNames;

    int totalSlots() const { return days * slotsPerDay; }
    int totalSessions() const {
        int s = 0;
        for (auto& c : courses) s += c.hoursPerWeek;
        return s;
    }
};

// one weekly lecture hour of a course
struct Session { int course; int k; };

// the decision: course session -> (slot, room)
struct Placement { int course; int slot; int room; };

struct Diagnostic { int course; std::string reason; };

struct Metrics {
    int totalSessions = 0;
    int placed = 0;
    int hardViolations = 0;
    int softPenalty = 0;          // same course twice on the same day
    double roomUtil = 0;          // placed / (rooms * slots)
    double seatFill = 0;          // avg students / capacity of used room
    double dayBalance = 0;        // std-dev of sessions per day (lower = better)
    double timeMs = 0;
    long long nodes = 0;          // search nodes / decisions explored
    size_t memBytes = 0;          // approx working memory
};

struct Timetable {
    std::string strategy;
    std::vector<Placement> placements;
    std::vector<Diagnostic> diagnostics;
    Metrics m;
    bool hitLimit = false;
};

enum class Strategy { Greedy = 0, Backtracking = 1, Matching = 2 };
inline const char* strategyName(Strategy s) {
    switch (s) {
        case Strategy::Greedy: return "Greedy Best-Fit";
        case Strategy::Backtracking: return "Backtracking (MRV + B&B)";
        case Strategy::Matching: return "Slot-wise Bipartite Matching";
    }
    return "?";
}

struct Timer {
    std::chrono::high_resolution_clock::time_point t0 = std::chrono::high_resolution_clock::now();
    double ms() const {
        return std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now() - t0).count();
    }
};

inline const char* dayName(int d) {
    static const char* n[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    return n[d % 7];
}
inline std::string slotTime(int p) { // period -> "09:00"
    int h = 9 + p + (p >= 3 ? 1 : 0); // lunch break after 3rd period
    char buf[16];
    snprintf(buf, sizeof buf, "%02d:00", h);
    return buf;
}

} // namespace tt
