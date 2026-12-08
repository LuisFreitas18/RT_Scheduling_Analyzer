#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <stdio.h>
#include <GLFW/glfw3.h>

#define NOMINMAX
#include <windows.h>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>

struct Task
{
    char name[32] = "Task";
    double C = 1.0;  // WCET
    double T = 10.0; // Period
    double D = 10.0; // Relative Deadline
    double B = 0.0;  // Blocking Time
    double A = 0.0;  // Initial Arrival / Release Offset
};

enum class SchedPolicy
{
    EDF = 0,
    FPS = 1
};

struct ExecSlice
{
    int task_idx;
    int job_num;
    double start;
    double end;
    bool missed_deadline;
};

struct JobMarker
{
    int task_idx;
    int job_num;
    double time;
    bool is_deadline; // false = arrival, true = deadline
    bool missed;
};

struct SimResult
{
    std::vector<ExecSlice> slices;
    std::vector<JobMarker> markers;
};


// scheduling_algorithms.cpp
double computeBusyPeriodEDF(const std::vector<Task> &tasks);
double computeEDFResponseTime(const std::vector<Task> &tasks, size_t i);
double computeFPSResponseTime(const std::vector<Task> &tasks, size_t i);

// event-driven_execution_simulator.cpp
SimResult simulateSchedule(const std::vector<Task> &tasks, SchedPolicy policy, double max_time);

// gantt_chart_renderer.cpp
void RenderGanttChart(const std::vector<Task> &tasks, const SimResult &sim, double max_time, float px_per_unit);

// main_imgui_window.cpp
void RenderSchedulingAnalyzerWindow();