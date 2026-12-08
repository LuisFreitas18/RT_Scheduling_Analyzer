#include "main.h"
#include <nfd.h>
#include <iostream>

#ifdef _WIN32
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

static void SetWindowIcons(GLFWwindow *window)
{
    HWND hwnd = glfwGetWin32Window(window);
    HINSTANCE hInstance = GetModuleHandleA(nullptr);

    HICON hIconBig = static_cast<HICON>(LoadImageA(
        hInstance, "IDI_ICON1", IMAGE_ICON,
        GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR));
    HICON hIconSmall = static_cast<HICON>(LoadImageA(
        hInstance, "IDI_ICON1", IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));

    if (hIconBig)
        SendMessageA(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(hIconBig));
    if (hIconSmall)
        SendMessageA(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(hIconSmall));
}
#endif

int main(int, char **)
{
    if (!glfwInit())
        return -1;
    if (NFD_Init() != NFD_OKAY)
    {
        std::cerr << "File dialog initialization failed: " << NFD_GetError() << '\n';
        glfwTerminate();
        return -1;
    }
    GLFWwindow *window = glfwCreateWindow(1080, 700, "Real-Time Scheduling Analyzer", NULL, NULL);
    if (!window)
    {
        NFD_Quit();
        glfwTerminate();
        return -1;
    }
#ifdef _WIN32
    SetWindowIcons(window);
#endif
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");
    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        RenderSchedulingAnalyzerWindow();
        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    NFD_Quit();
    glfwTerminate();
    return 0;
}
#ifdef _WIN32
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    return main(0, nullptr);
}
#endif