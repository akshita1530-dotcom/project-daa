// scheduler.h - timetable generation strategies, validation, metrics and diagnostics
#pragma once
#include <string>
#include <vector>
#include "models.h"

namespace tt {

struct SchedOptions {
    Strategy strategy = Strategy::Greedy;
    unsigned seed = 0;          // >0 -> randomised tie-breaking (used for "alternative schedules")
    long long nodeLimit = 200000; // backtracking node budget
    double timeLimitMs = 1500;    // backtracking time budget (then greedy completion)
};

// run one strategy and fill metrics + diagnostics
Timetable schedule(const Dataset& ds, const SchedOptions& opt);

// independent checker (the "oracle"): counts hard-constraint violations
int countHardViolations(const Dataset& ds, const std::vector<Placement>& P, std::vector<std::string>* details = nullptr);

// recompute every metric from scratch
void evaluate(const Dataset& ds, Timetable& t);

// Ford-Fulkerson upper bound on placeable sessions (rooms x slots supply, clashes ignored)
int capacityUpperBound(const Dataset& ds, long long* augmentations = nullptr);

// dataset-level constraint diagnostics before scheduling (capacity, labs, workload ...)
std::vector<std::string> precheck(const Dataset& ds);

} // namespace tt
