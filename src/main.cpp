#include <GLFW/glfw3.h>  // Will drag system OpenGL headers

#include <cstdint>
#include <cstring>  // For memcpy
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "AppUI.hpp"
#include "Config.hpp"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

using namespace std;

static float fontSize = 14.f;
static std::string fontPath = executableDirectory() + "/PlusJakartaSans-Regular.ttf";
AppUI appUI;

/** ----------------------------------------------------------------------------- */
static void glfw_error_callback(int error, const char* description) {
  std::cerr << "GLFW Error " << error << ": " << description << std::endl;
}

void imgui_scaleUI(ImGuiIO& io, float scale) {
  io.Fonts->Clear();
  ImFont* defaultFont = io.Fonts->AddFontFromFileTTF(fontPath.c_str(), scale * fontSize);
  IM_ASSERT(defaultFont != nullptr);
  ImGui::PushFont(defaultFont);

  ImGuiStyle& style = ImGui::GetStyle();
  style.ScaleAllSizes(scale);

}

void window_content_scale_callback(GLFWwindow* window, float xscale,
                                   float yscale) {
  ImGuiIO& io = ImGui::GetIO();
  imgui_scaleUI(io, xscale);
}

int main(int, char**) {
  // 1. Setup window and GLFW
  glfwSetErrorCallback(glfw_error_callback);
  if (!glfwInit()) return 1;

  // Decide GL+GLSL versions
#if defined(__APPLE__)
  const char* glsl_version = "#version 150";
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);  // 3.2+ only
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);  // Required on Mac
#else
  const char* glsl_version = "#version 130";
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
#endif

  // Create window with graphics context
  GLFWwindow* window =
      glfwCreateWindow(1280, 720, "Binary Parser", nullptr, nullptr);
  if (window == nullptr) return 1;

  glfwSetWindowContentScaleCallback(window, window_content_scale_callback);
  // Initial scale check
  float xscale, yscale;
  glfwGetWindowContentScale(window, &xscale, &yscale);

  glfwMakeContextCurrent(window);
  glfwSwapInterval(1);  // Enable vsync

  // 2. Setup Dear ImGui context
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  (void)io;
  // io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable
  // Keyboard Controls

  imgui_scaleUI(io, xscale);

  // Setup Dear ImGui style
  ImGui::StyleColorsDark();

  // 3. Setup Platform/Renderer backends
  ImGui_ImplGlfw_InitForOpenGL(window, true);
  ImGui_ImplOpenGL3_Init(glsl_version);

  // 4. THE MAIN LOOP
  while (!glfwWindowShouldClose(window)) {
    // Poll and handle events (inputs, window resize, etc.)
    glfwPollEvents();

    // Start the Dear ImGui frame
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    appUI.Render();

    // Rendering
    ImGui::Render();
    int display_w, display_h;
    glfwGetFramebufferSize(window, &display_w, &display_h);
    glViewport(0, 0, display_w, display_h);

    // Clear the screen (Dark grey background)
    glClearColor(0.45f, 0.55f, 0.60f, 1.00f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Draw ImGui data to the screen
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    glfwSwapBuffers(window);
  }

  // 5. Cleanup
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();

  glfwDestroyWindow(window);
  glfwTerminate();

  return 0;
}