// ui.h - small design system on top of Dear ImGui: theme, cards, chips, charts
#pragma once
#include "imgui.h"
#include <string>
#include <vector>

namespace ui {

struct Palette {
    ImU32 accent, accentSoft, good, goodSoft, warn, warnSoft, bad, badSoft, text, muted, card, border, canvas;
    ImU32 series[4];
};
extern Palette P;
extern ImFont *fBody, *fTitle, *fSmall, *fBig;
extern bool dark;

void ApplyStyle(bool darkMode);
std::string fmt(const char* f, ...);

void PageHeader(const char* title, const char* subtitle);
void SectionTitle(const char* t);
bool PrimaryButton(const char* label, ImVec2 size = ImVec2(0, 0));
bool GhostButton(const char* label, ImVec2 size = ImVec2(0, 0));
void Chip(const char* text, ImU32 fg, ImU32 bg);
void Muted(const char* fmt, ...);
void StatCard(const char* id, const char* label, const std::string& value, const std::string& hint, ImU32 color, float width);
void BeginCard(const char* id, ImVec2 size = ImVec2(0, 0));
void EndCard();
void Meter(float frac, ImU32 color, float width, float height = 8.f);
ImU32 CourseColor(int id, float alpha = 1.f);
ImU32 CourseText(int id);   // darker, readable variant for text
ImU32 WithAlpha(ImU32 c, float a);

// grouped horizontal bars: each label shows value of A and B
void CompareBars(const char* id, const std::vector<std::string>& labels, const std::vector<double>& a,
                 const std::vector<double>& b, const char* nameA, const char* nameB, const char* unit);
// multi-series line chart
void LineChart(const char* id, const std::vector<std::string>& x, const std::vector<std::vector<double>>& ys,
               const std::vector<std::string>& names, const char* yLabel, float height = 240.f);

// node-link drawing for campus graphs
struct GNode { const char* name; float x, y; };   // x,y in [0,1]
struct GEdge { int u, v; long long w; };
void GraphCanvas(const char* id, const std::vector<GNode>& nodes, const std::vector<GEdge>& edges,
                 const std::vector<int>& hiEdges, const std::vector<int>& hiNodes, float height = 260.f, bool directed = false);

} // namespace ui
