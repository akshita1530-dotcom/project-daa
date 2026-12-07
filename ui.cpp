// ui.cpp - theme + reusable widgets (cards, chips, charts, graph canvas)
#include "ui.h"
#include "imgui_internal.h"
#include <cstdarg>
#include <cstdio>
#include <cmath>
#include <algorithm>

namespace ui {

Palette P;
ImFont *fBody = nullptr, *fTitle = nullptr, *fSmall = nullptr, *fBig = nullptr;
bool dark = false;

static ImU32 hex(unsigned v, float a = 1.f) {
    return IM_COL32((v >> 16) & 255, (v >> 8) & 255, v & 255, (int)(a * 255));
}
ImU32 WithAlpha(ImU32 c, float a) { return (c & 0x00FFFFFF) | ((ImU32)(a * 255) << 24); }

void ApplyStyle(bool d) {
    dark = d;
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 0; s.ChildRounding = 12; s.FrameRounding = 8; s.PopupRounding = 10; s.GrabRounding = 8;
    s.TabRounding = 8; s.ScrollbarRounding = 10; s.ScrollbarSize = 11;
    s.WindowPadding = ImVec2(22, 18); s.FramePadding = ImVec2(12, 7); s.ItemSpacing = ImVec2(10, 10);
    s.ItemInnerSpacing = ImVec2(8, 6); s.CellPadding = ImVec2(10, 7); s.WindowBorderSize = 0; s.ChildBorderSize = 1;
    s.FrameBorderSize = 0; s.PopupBorderSize = 1; s.SeparatorTextBorderSize = 1; s.SelectableTextAlign = ImVec2(0, 0.5f);

    P.accent = hex(0x5B5BD6); P.good = hex(0x12A594); P.warn = hex(0xE5A000); P.bad = hex(0xE5484D);
    P.series[0] = hex(0x5B5BD6); P.series[1] = hex(0x12A594); P.series[2] = hex(0xE5A000); P.series[3] = hex(0xE5484D);
    ImVec4* c = s.Colors;
    if (!d) {
        P.text = hex(0x1C2024); P.muted = hex(0x6B7280); P.card = hex(0xFFFFFF); P.border = hex(0xE6E8EF); P.canvas = hex(0xF5F6FA);
        P.accentSoft = hex(0x5B5BD6, 0.10f); P.goodSoft = hex(0x12A594, 0.12f); P.warnSoft = hex(0xE5A000, 0.14f); P.badSoft = hex(0xE5484D, 0.12f);
        c[ImGuiCol_Text] = ImVec4(0.11f, 0.13f, 0.14f, 1); c[ImGuiCol_TextDisabled] = ImVec4(0.42f, 0.45f, 0.50f, 1);
        c[ImGuiCol_WindowBg] = ImVec4(0.961f, 0.965f, 0.980f, 1); c[ImGuiCol_ChildBg] = ImVec4(1, 1, 1, 1);
        c[ImGuiCol_PopupBg] = ImVec4(1, 1, 1, 0.98f); c[ImGuiCol_Border] = ImVec4(0.90f, 0.91f, 0.94f, 1);
        c[ImGuiCol_FrameBg] = ImVec4(0.915f, 0.925f, 0.955f, 1); c[ImGuiCol_FrameBgHovered] = ImVec4(0.91f, 0.92f, 0.96f, 1);
        c[ImGuiCol_FrameBgActive] = ImVec4(0.88f, 0.89f, 0.96f, 1);
        c[ImGuiCol_Button] = ImVec4(0.94f, 0.95f, 0.97f, 1); c[ImGuiCol_ButtonHovered] = ImVec4(0.89f, 0.90f, 0.97f, 1);
        c[ImGuiCol_ButtonActive] = ImVec4(0.84f, 0.85f, 0.96f, 1);
        c[ImGuiCol_Header] = ImVec4(0.357f, 0.357f, 0.839f, 0.10f); c[ImGuiCol_HeaderHovered] = ImVec4(0.357f, 0.357f, 0.839f, 0.08f);
        c[ImGuiCol_HeaderActive] = ImVec4(0.357f, 0.357f, 0.839f, 0.16f);
        c[ImGuiCol_TableHeaderBg] = ImVec4(0.965f, 0.969f, 0.984f, 1); c[ImGuiCol_TableRowBgAlt] = ImVec4(0.98f, 0.98f, 0.99f, 1);
        c[ImGuiCol_TableBorderLight] = ImVec4(0.92f, 0.93f, 0.95f, 1); c[ImGuiCol_TableBorderStrong] = ImVec4(0.90f, 0.91f, 0.94f, 1);
        c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0); c[ImGuiCol_ScrollbarGrab] = ImVec4(0.80f, 0.82f, 0.86f, 1);
        c[ImGuiCol_Separator] = ImVec4(0.90f, 0.91f, 0.94f, 1); c[ImGuiCol_Tab] = ImVec4(0.94f, 0.95f, 0.97f, 1);
        c[ImGuiCol_TabHovered] = ImVec4(0.89f, 0.90f, 0.97f, 1); c[ImGuiCol_TabSelected] = ImVec4(1, 1, 1, 1);
        c[ImGuiCol_TabSelectedOverline] = ImVec4(0.357f, 0.357f, 0.839f, 1);
    } else {
        P.text = hex(0xEDEEF0); P.muted = hex(0x9BA1A6); P.card = hex(0x1B1D22); P.border = hex(0x2B2E35); P.canvas = hex(0x111214);
        P.accent = hex(0x8B8EF5); P.series[0] = P.accent;
        P.accentSoft = hex(0x8B8EF5, 0.16f); P.goodSoft = hex(0x12A594, 0.20f); P.warnSoft = hex(0xE5A000, 0.20f); P.badSoft = hex(0xE5484D, 0.20f);
        c[ImGuiCol_Text] = ImVec4(0.93f, 0.93f, 0.94f, 1); c[ImGuiCol_TextDisabled] = ImVec4(0.61f, 0.63f, 0.65f, 1);
        c[ImGuiCol_WindowBg] = ImVec4(0.067f, 0.071f, 0.078f, 1); c[ImGuiCol_ChildBg] = ImVec4(0.106f, 0.114f, 0.133f, 1);
        c[ImGuiCol_PopupBg] = ImVec4(0.12f, 0.13f, 0.15f, 0.98f); c[ImGuiCol_Border] = ImVec4(0.17f, 0.18f, 0.21f, 1);
        c[ImGuiCol_FrameBg] = ImVec4(0.15f, 0.16f, 0.19f, 1); c[ImGuiCol_FrameBgHovered] = ImVec4(0.18f, 0.19f, 0.23f, 1);
        c[ImGuiCol_FrameBgActive] = ImVec4(0.21f, 0.22f, 0.28f, 1);
        c[ImGuiCol_Button] = ImVec4(0.15f, 0.16f, 0.19f, 1); c[ImGuiCol_ButtonHovered] = ImVec4(0.20f, 0.21f, 0.27f, 1);
        c[ImGuiCol_ButtonActive] = ImVec4(0.25f, 0.26f, 0.34f, 1);
        c[ImGuiCol_Header] = ImVec4(0.545f, 0.557f, 0.961f, 0.16f); c[ImGuiCol_HeaderHovered] = ImVec4(0.545f, 0.557f, 0.961f, 0.12f);
        c[ImGuiCol_HeaderActive] = ImVec4(0.545f, 0.557f, 0.961f, 0.22f);
        c[ImGuiCol_TableHeaderBg] = ImVec4(0.13f, 0.14f, 0.16f, 1); c[ImGuiCol_TableRowBgAlt] = ImVec4(0.12f, 0.125f, 0.145f, 1);
        c[ImGuiCol_TableBorderLight] = ImVec4(0.17f, 0.18f, 0.21f, 1); c[ImGuiCol_TableBorderStrong] = ImVec4(0.19f, 0.20f, 0.23f, 1);
        c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0); c[ImGuiCol_ScrollbarGrab] = ImVec4(0.25f, 0.26f, 0.30f, 1);
        c[ImGuiCol_Separator] = ImVec4(0.17f, 0.18f, 0.21f, 1); c[ImGuiCol_Tab] = ImVec4(0.15f, 0.16f, 0.19f, 1);
        c[ImGuiCol_TabHovered] = ImVec4(0.20f, 0.21f, 0.27f, 1); c[ImGuiCol_TabSelected] = ImVec4(0.106f, 0.114f, 0.133f, 1);
        c[ImGuiCol_TabSelectedOverline] = ImVec4(0.545f, 0.557f, 0.961f, 1);
    }
    ImVec4 acc = ImGui::ColorConvertU32ToFloat4(P.accent);
    c[ImGuiCol_CheckMark] = acc; c[ImGuiCol_SliderGrab] = acc; c[ImGuiCol_SliderGrabActive] = acc;
    c[ImGuiCol_PlotHistogram] = acc; c[ImGuiCol_PlotLines] = acc;
    c[ImGuiCol_TextSelectedBg] = ImVec4(acc.x, acc.y, acc.z, 0.25f);
}

std::string fmt(const char* f, ...) {
    char buf[1024]; va_list a; va_start(a, f); vsnprintf(buf, sizeof buf, f, a); va_end(a); return buf;
}

void PageHeader(const char* title, const char* subtitle) {
    ImGui::PushFont(fBig); ImGui::TextUnformatted(title); ImGui::PopFont();
    ImGui::PushStyleColor(ImGuiCol_Text, P.muted); ImGui::TextWrapped("%s", subtitle); ImGui::PopStyleColor();
    ImGui::Dummy(ImVec2(0, 6));
}
void SectionTitle(const char* t) {
    ImGui::Dummy(ImVec2(0, 2));
    ImGui::PushFont(fTitle); ImGui::TextUnformatted(t); ImGui::PopFont();
}
bool PrimaryButton(const char* label, ImVec2 size) {
    ImVec4 a = ImGui::ColorConvertU32ToFloat4(P.accent);
    ImGui::PushStyleColor(ImGuiCol_Button, a);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(a.x * 0.92f, a.y * 0.92f, a.z * 0.95f, 1));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(a.x * 0.82f, a.y * 0.82f, a.z * 0.88f, 1));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 1, 1, 1));
    bool r = ImGui::Button(label, size);
    ImGui::PopStyleColor(4);
    return r;
}
bool GhostButton(const char* label, ImVec2 size) {
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.f);
    ImGui::PushStyleColor(ImGuiCol_Border, P.border);
    ImGui::PushStyleColor(ImGuiCol_Button, P.card);
    bool r = ImGui::Button(label, size);
    ImGui::PopStyleColor(2); ImGui::PopStyleVar();
    return r;
}
void Chip(const char* text, ImU32 fg, ImU32 bg) {
    ImGui::PushFont(fSmall);
    ImVec2 ts = ImGui::CalcTextSize(text), p = ImGui::GetCursorScreenPos();
    ImVec2 pad(8, 3);
    float y = p.y + (ImGui::GetTextLineHeight() > 0 ? 1.f : 0.f);
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(p.x, y), ImVec2(p.x + ts.x + pad.x * 2, y + ts.y + pad.y * 2), bg, 20.f);
    ImGui::GetWindowDrawList()->AddText(ImVec2(p.x + pad.x, y + pad.y), fg, text);
    ImGui::Dummy(ImVec2(ts.x + pad.x * 2, ts.y + pad.y * 2));
    ImGui::PopFont();
}
void Muted(const char* f, ...) {
    char buf[1024]; va_list a; va_start(a, f); vsnprintf(buf, sizeof buf, f, a); va_end(a);
    ImGui::PushStyleColor(ImGuiCol_Text, P.muted); ImGui::TextWrapped("%s", buf); ImGui::PopStyleColor();
}
void BeginCard(const char* id, ImVec2 size) {
    ImGui::PushStyleColor(ImGuiCol_Border, P.border);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 14));
    ImGui::BeginChild(id, size, ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding |
                      (size.y == 0 ? ImGuiChildFlags_AutoResizeY : 0));
}
void EndCard() { ImGui::EndChild(); ImGui::PopStyleVar(); ImGui::PopStyleColor(); }

void StatCard(const char* id, const char* label, const std::string& value, const std::string& hint, ImU32 color, float width) {
    BeginCard(id, ImVec2(width, 104));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 wp = ImGui::GetWindowPos();
    dl->AddCircleFilled(ImVec2(wp.x + width - 22, wp.y + 22), 5.f, color);
    ImGui::PushStyleColor(ImGuiCol_Text, P.muted); ImGui::PushFont(fSmall); ImGui::TextUnformatted(label); ImGui::PopFont(); ImGui::PopStyleColor();
    ImGui::PushFont(fBig); ImGui::TextUnformatted(value.c_str()); ImGui::PopFont();
    ImGui::PushStyleColor(ImGuiCol_Text, P.muted); ImGui::PushFont(fSmall); ImGui::TextUnformatted(hint.c_str()); ImGui::PopFont(); ImGui::PopStyleColor();
    EndCard();
}

void Meter(float f, ImU32 color, float w, float h) {
    f = std::clamp(f, 0.f, 1.f);
    ImVec2 p = ImGui::GetCursorScreenPos();
    float y = p.y + (ImGui::GetTextLineHeight() - h) * 0.5f;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(ImVec2(p.x, y), ImVec2(p.x + w, y + h), WithAlpha(color, 0.15f), h);
    if (f > 0) dl->AddRectFilled(ImVec2(p.x, y), ImVec2(p.x + std::max(h, w * f), y + h), color, h);
    ImGui::Dummy(ImVec2(w, ImGui::GetTextLineHeight()));
}

ImU32 CourseColor(int id, float alpha) {
    float h = std::fmod(id * 0.61803398875f, 1.0f);
    ImVec4 c; ImGui::ColorConvertHSVtoRGB(h, dark ? 0.45f : 0.55f, dark ? 0.85f : 0.80f, c.x, c.y, c.z);
    return ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, alpha));
}

ImU32 CourseText(int id) {
    float h = std::fmod(id * 0.61803398875f, 1.0f);
    ImVec4 c; ImGui::ColorConvertHSVtoRGB(h, dark ? 0.40f : 0.75f, dark ? 0.95f : 0.55f, c.x, c.y, c.z);
    return ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, 1));
}

void CompareBars(const char* id, const std::vector<std::string>& labels, const std::vector<double>& a,
                 const std::vector<double>& b, const char* nameA, const char* nameB, const char* unit) {
    ImGui::PushID(id);
    float W = ImGui::GetContentRegionAvail().x, labelW = 150;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    // legend
    ImVec2 p = ImGui::GetCursorScreenPos();
    dl->AddCircleFilled(ImVec2(p.x + 6, p.y + 9), 5, P.series[0]);
    dl->AddText(ImVec2(p.x + 16, p.y), P.text, nameA);
    float off = 30 + ImGui::CalcTextSize(nameA).x;
    dl->AddCircleFilled(ImVec2(p.x + off + 6, p.y + 9), 5, P.series[1]);
    dl->AddText(ImVec2(p.x + off + 16, p.y), P.text, nameB);
    ImGui::Dummy(ImVec2(W, 24));
    for (size_t i = 0; i < labels.size(); i++) {
        double mx = std::max(std::max(a[i], b[i]), 1e-9);
        ImVec2 q = ImGui::GetCursorScreenPos();
        dl->AddText(q, P.muted, labels[i].c_str());
        float bw = W - labelW - 110;
        for (int k = 0; k < 2; k++) {
            double v = k == 0 ? a[i] : b[i];
            float y = q.y + k * 14 + 2;
            dl->AddRectFilled(ImVec2(q.x + labelW, y), ImVec2(q.x + labelW + bw, y + 10), WithAlpha(P.series[k], 0.10f), 5);
            dl->AddRectFilled(ImVec2(q.x + labelW, y), ImVec2(q.x + labelW + std::max(10.f, (float)(bw * v / mx)), y + 10), P.series[k], 5);
            std::string t = fmt("%.4g %s", v, unit);
            ImGui::PushFont(fSmall);
            dl->AddText(fSmall, fSmall->FontSize, ImVec2(q.x + labelW + bw + 8, y - 2), P.text, t.c_str());
            ImGui::PopFont();
        }
        ImGui::Dummy(ImVec2(W, 34));
    }
    ImGui::PopID();
}

void LineChart(const char* id, const std::vector<std::string>& x, const std::vector<std::vector<double>>& ys,
               const std::vector<std::string>& names, const char* yLabel, float height) {
    ImGui::PushID(id);
    float W = ImGui::GetContentRegionAvail().x;
    ImVec2 o = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("chart", ImVec2(W, height));
    bool hovered = ImGui::IsItemHovered();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    float L = o.x + 56, R = o.x + W - 12, T = o.y + 30, B = o.y + height - 26;
    double mx = 0; for (auto& s : ys) for (double v : s) mx = std::max(mx, v);
    if (mx <= 0) mx = 1;
    // nice max
    double mag = std::pow(10.0, std::floor(std::log10(mx))), nm = std::ceil(mx / mag) * mag;
    for (int g = 0; g <= 4; g++) {
        float y = B - (B - T) * g / 4.f;
        dl->AddLine(ImVec2(L, y), ImVec2(R, y), P.border);
        std::string t = fmt("%.3g", nm * g / 4);
        dl->AddText(fSmall, fSmall->FontSize, ImVec2(o.x, y - 7), P.muted, t.c_str());
    }
    dl->AddText(fSmall, fSmall->FontSize, ImVec2(o.x, o.y + 4), P.muted, yLabel);
    int n = (int)x.size();
    auto X = [&](int i) { return n <= 1 ? (L + R) / 2 : L + (R - L) * i / (float)(n - 1); };
    for (int i = 0; i < n; i++)
        dl->AddText(fSmall, fSmall->FontSize, ImVec2(X(i) - ImGui::CalcTextSize(x[i].c_str()).x * 0.4f, B + 6), P.muted, x[i].c_str());
    for (size_t s = 0; s < ys.size(); s++) {
        ImU32 col = P.series[s % 4];
        for (int i = 0; i + 1 < (int)ys[s].size(); i++)
            dl->AddLine(ImVec2(X(i), B - (float)(ys[s][i] / nm) * (B - T)), ImVec2(X(i + 1), B - (float)(ys[s][i + 1] / nm) * (B - T)), col, 2.5f);
        for (int i = 0; i < (int)ys[s].size(); i++)
            dl->AddCircleFilled(ImVec2(X(i), B - (float)(ys[s][i] / nm) * (B - T)), 4, col);
    }
    // legend
    float lx = L;
    for (size_t s = 0; s < names.size(); s++) {
        dl->AddCircleFilled(ImVec2(lx + 5, o.y + 11), 5, P.series[s % 4]);
        dl->AddText(fSmall, fSmall->FontSize, ImVec2(lx + 14, o.y + 4), P.text, names[s].c_str());
        lx += 34 + ImGui::CalcTextSize(names[s].c_str()).x;
    }
    if (hovered && n > 0) {
        float mxp = ImGui::GetIO().MousePos.x;
        int best = 0; for (int i = 1; i < n; i++) if (std::fabs(X(i) - mxp) < std::fabs(X(best) - mxp)) best = i;
        dl->AddLine(ImVec2(X(best), T), ImVec2(X(best), B), WithAlpha(P.muted, 0.5f));
        ImGui::BeginTooltip();
        ImGui::Text("%s", x[best].c_str());
        for (size_t s = 0; s < ys.size(); s++) if (best < (int)ys[s].size())
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(P.series[s % 4]), "%s: %.4g", names[s].c_str(), ys[s][best]);
        ImGui::EndTooltip();
    }
    ImGui::PopID();
}

void GraphCanvas(const char* id, const std::vector<GNode>& nodes, const std::vector<GEdge>& edges,
                 const std::vector<int>& hiEdges, const std::vector<int>& hiNodes, float height, bool directed) {
    ImGui::PushID(id);
    float W = ImGui::GetContentRegionAvail().x;
    ImVec2 o = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(W, height));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    auto pos = [&](int i) { return ImVec2(o.x + 40 + nodes[i].x * (W - 80), o.y + 24 + nodes[i].y * (height - 48)); };
    for (size_t e = 0; e < edges.size(); e++) {
        bool hi = std::find(hiEdges.begin(), hiEdges.end(), (int)e) != hiEdges.end();
        ImVec2 a = pos(edges[e].u), b = pos(edges[e].v);
        dl->AddLine(a, b, hi ? P.accent : WithAlpha(P.muted, 0.35f), hi ? 3.5f : 1.5f);
        if (directed) {
            ImVec2 d(b.x - a.x, b.y - a.y); float len = std::sqrt(d.x * d.x + d.y * d.y); if (len < 1) len = 1;
            d.x /= len; d.y /= len;
            ImVec2 tip(b.x - d.x * 16, b.y - d.y * 16);
            dl->AddTriangleFilled(tip, ImVec2(tip.x - d.x * 9 - d.y * 5, tip.y - d.y * 9 + d.x * 5),
                                  ImVec2(tip.x - d.x * 9 + d.y * 5, tip.y - d.y * 9 - d.x * 5), hi ? P.accent : WithAlpha(P.muted, 0.6f));
        }
        std::string w = fmt("%lld", edges[e].w);
        ImVec2 m((a.x + b.x) / 2, (a.y + b.y) / 2);
        ImVec2 ts = ImGui::CalcTextSize(w.c_str());
        dl->AddRectFilled(ImVec2(m.x - ts.x / 2 - 4, m.y - 8), ImVec2(m.x + ts.x / 2 + 4, m.y + 8), P.card, 6);
        dl->AddText(fSmall, fSmall->FontSize, ImVec2(m.x - ts.x / 2 + 1, m.y - 7), edges[e].w < 0 ? P.bad : P.muted, w.c_str());
    }
    for (size_t i = 0; i < nodes.size(); i++) {
        bool hi = std::find(hiNodes.begin(), hiNodes.end(), (int)i) != hiNodes.end();
        ImVec2 c = pos((int)i);
        dl->AddCircleFilled(c, 13, hi ? P.accent : P.card);
        dl->AddCircle(c, 13, hi ? P.accent : WithAlpha(P.muted, 0.6f), 0, 2);
        std::string idx = fmt("%d", (int)i);
        ImVec2 ts = ImGui::CalcTextSize(idx.c_str());
        dl->AddText(ImVec2(c.x - ts.x / 2, c.y - ts.y / 2), hi ? IM_COL32_WHITE : P.text, idx.c_str());
        dl->AddText(fSmall, fSmall->FontSize, ImVec2(c.x - ImGui::CalcTextSize(nodes[i].name).x * 0.4f, c.y + 15), P.muted, nodes[i].name);
    }
    ImGui::PopID();
}

} // namespace ui
