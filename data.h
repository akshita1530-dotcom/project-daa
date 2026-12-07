// data.h - scenario generator, CSV load/save, timetable export (CSV / JSON)
#pragma once
#include <string>
#include <vector>
#include "models.h"

namespace tt {

enum class Scenario { Normal = 0, CapacityShock = 1, LargeStress = 2, Adversarial = 3 };
inline const char* scenarioName(Scenario s) {
    switch (s) {
        case Scenario::Normal: return "Normal Semester";
        case Scenario::CapacityShock: return "Capacity Shock";
        case Scenario::LargeStress: return "Large-Data Stress";
        case Scenario::Adversarial: return "Adversarial";
    }
    return "?";
}

struct GenParams {
    int groups = 8, coursesPerGroup = 5, lectureRooms = 9, labRooms = 3, faculty = 14;
    int days = 5, slotsPerDay = 6, maxPerDay = 3;
    int minGroup = 45, maxGroup = 110;
    unsigned seed = 42;
};

GenParams presetFor(Scenario s);
Dataset generateDataset(const GenParams& p, Scenario s);

// CSV folder layout: rooms.csv, faculty.csv, courses.csv  (see data/sample)
bool loadCSVFolder(const std::string& dir, Dataset& ds, std::string& err);
bool saveCSVFolder(const std::string& dir, const Dataset& ds, std::string& err);

bool exportTimetableCSV(const std::string& path, const Dataset& ds, const Timetable& t, std::string& err);
bool exportTimetableJSON(const std::string& path, const Dataset& ds, const Timetable& t, std::string& err);

// plain-text event log of a timetable (used by string matching + Huffman demos)
std::string timetableLog(const Dataset& ds, const Timetable& t);

// department prefix of a group name, e.g. "CSE-A" -> "CSE"
std::string deptOf(const std::string& group);

} // namespace tt
