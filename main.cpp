// main.cpp - window, OpenGL context, fonts (Retina aware) and the render loop
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "app.h"
#include "ui.h"
#include <GLFW/glfw3.h>
#include <cstdio>
#include <filesystem>

static void glfwError(int code, const char* msg) { std::fprintf(stderr, "GLFW error %d: %s\n", code, msg); }

static ImFont* loadFont(float px, float scale) {
    ImGuiIO& io = ImGui::GetIO();
    const char* candidates[] = {
        "/System/Library/Fonts/HelveticaNeue.ttc",              // macOS
        "/System/Library/Fonts/Helvetica.ttc",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/Library/Fonts/Arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",                         // Windows (bonus)
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",      // Linux
    };
    for (const char* path : candidates) {
        if (std::filesystem::exists(path)) {
            ImFontConfig cfg; cfg.OversampleH = 2; cfg.OversampleV = 2;
            if (ImFont* f = io.Fonts->AddFontFromFileTTF(path, px * scale, &cfg)) return f;
        }
    }
    ImFontConfig cfg; cfg.SizePixels = px * scale;
    return io.Fonts->AddFontDefault(&cfg);
}

int main() {
    glfwSetErrorCallback(glfwError);
    if (!glfwInit()) return 1;

#if defined(__APPLE__)
    const char* glsl = "#version 150";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#else
    const char* glsl = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
#endif
    glfwWindowHint(GLFW_SAMPLES, 4);
    GLFWwindow* window = glfwCreateWindow(1480, 920, "University Timetable & Classroom Allocation Engine", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;

    // Retina: rasterise fonts at device-pixel size, then scale back to points -> crisp text
    float sx = 1, sy = 1;
    glfwGetWindowContentScale(window, &sx, &sy);
#if defined(__APPLE__)
    float fontScale = sx > 0 ? sx : 1.f;   // GLFW on macOS works in points; framebuffer is 2x
    io.FontGlobalScale = 1.f / fontScale;
#else
    float fontScale = 1.f;                 // other platforms: window coords are pixels
    (void)sx; (void)sy;
#endif
    ui::fBody = loadFont(15.f, fontScale);
    ui::fSmall = loadFont(12.5f, fontScale);
    ui::fTitle = loadFont(17.f, fontScale);
    ui::fBig = loadFont(25.f, fontScale);
    io.FontDefault = ui::fBody;

    ui::ApplyStyle(false);
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl);

    App app;
    app.init();

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        if (glfwGetWindowAttrib(window, GLFW_ICONIFIED)) { ImGui_ImplGlfw_Sleep(10); continue; }
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        app.draw();
        ImGui::Render();
        int w, h; glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        ImVec4 bg = ImGui::GetStyle().Colors[ImGuiCol_WindowBg];
        glClearColor(bg.x, bg.y, bg.z, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
