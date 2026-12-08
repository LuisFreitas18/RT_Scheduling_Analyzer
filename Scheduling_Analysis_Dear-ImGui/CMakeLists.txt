cmake_minimum_required(VERSION 3.16)
project(RT_Scheduling_Analyzer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# 1. Fetch GLFW
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# 2. Fetch Dear ImGui
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.91.8
)
FetchContent_MakeAvailable(imgui)

# 3. Fetch Native File Dialog Extended
FetchContent_Declare(
    nativefiledialog-extended
    GIT_REPOSITORY https://github.com/btzy/nativefiledialog-extended.git
    GIT_TAG v1.2.1
)
set(NFD_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(NFD_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(nativefiledialog-extended)

# 4. Build ImGui as a static library with GLFW + OpenGL3 backends
add_library(imgui_lib STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui_lib PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui_lib PUBLIC glfw)

# 5. Build your application
find_package(OpenGL REQUIRED)
set(RT_SCHEDULING_ANALYZER_SOURCES
    main.cpp
    main_imgui_window.cpp
    scheduling_algorithms.cpp
    event-driven_execution_simulator.cpp
    gantt_chart_renderer.cpp
    task_data_io.cpp
)
if(WIN32)
    list(APPEND RT_SCHEDULING_ANALYZER_SOURCES resource.rc)
    add_executable(RT_Scheduling_Analyzer WIN32 ${RT_SCHEDULING_ANALYZER_SOURCES})
else()
    add_executable(RT_Scheduling_Analyzer ${RT_SCHEDULING_ANALYZER_SOURCES})
endif()
target_link_libraries(RT_Scheduling_Analyzer PRIVATE imgui_lib OpenGL::GL nfd)
