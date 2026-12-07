// app.h - application state shared by all GUI pages
#pragma once
#include "models.h"
#include "data.h"
#include "scheduler.h"
#include <string>
#include <vector>

struct BenchRow { std::string dataset, strategy; int sessions, placed; double timeMs, util, fill; size_t mem; int soft; };

struct App {
    // ---- data ----
    tt::Dataset ds;
    tt::Scenario scenario = tt::Scenario::Normal;
    tt::GenParams params;
    std::vector<std::string> warnings;
    int flowBound = 0;

    // ---- timetable runs (history + alternatives) ----
    std::vector<tt::Timetable> runs;
    int current = -1;
    int strategySel = 0;
    int viewMode = 0;      // 0 group, 1 room, 2 faculty
    int viewIdx = 0;
    unsigned altSeed = 1;

    // ---- compare ----
    int cmpA = 0, cmpB = 2;
    tt::Timetable ca, cb;
    bool cmpReady = false;

    // ---- benchmark ----
    std::vector<BenchRow> schedBench;
    std::vector<std::string> sortX; std::vector<std::vector<double>> sortY;
    std::vector<std::string> strX; std::vector<std::vector<double>> strY;

    // ---- ui ----
    int page = 0;
    bool darkMode = false;
    std::string toast; double toastUntil = 0;
    char csvDir[256] = "data/sample";
    char exportDir[256] = "exports";
    char searchCode[64] = "";

    void init();
    void loadScenario(tt::Scenario s);
    void onDatasetChanged(const std::string& msg);
    void run(tt::Strategy s, unsigned seed = 0);
    tt::Timetable* cur() { return current >= 0 && current < (int)runs.size() ? &runs[current] : nullptr; }
    void notify(const std::string& m);

    void draw();
    void drawSidebar();
    void pageDashboard();
    void pageData();
    void pageTimetable();
    void pageCompare();
    void pageLab();          // lab.cpp
    void pageBenchmarks();   // bench.cpp
    void pageTheory();       // bench.cpp
};
