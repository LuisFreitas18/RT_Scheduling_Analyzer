#define NOMINMAX
#ifdef _WIN32
#include <windows.h>
#endif

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <stdio.h>
#include <GLFW/glfw3.h>

#include <filesystem>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <cstddef>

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
    bool interrupted_incomplete = false;
    bool job_completed = false;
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
    size_t preemption_count = 0;
    bool truncated = false;
};

struct TimelineStats
{
    double cpu_idle_percent = 0.0;
    size_t preemption_count = 0;
};

// scheduling_algorithms.cpp
double computeBusyPeriodEDF(const std::vector<Task> &tasks);
double computeEDFResponseTime(const std::vector<Task> &tasks, size_t i, bool preemptive);
double computeFPSResponseTime(const std::vector<Task> &tasks, size_t i, bool preemptive);

// event-driven_execution_simulator.cpp
SimResult simulateSchedule(const std::vector<Task> &tasks, SchedPolicy policy, bool preemptive, double max_time);
TimelineStats calculateTimelineStats(const SimResult &sim, double max_time);

// gantt_chart_renderer.cpp
void RenderGanttChart(const std::vector<Task> &tasks, const SimResult &sim, double max_time, float px_per_unit, const char *time_unit);

// main_imgui_window.cpp
void RenderSchedulingAnalyzerWindow();

// task_data_io.cpp
bool LoadTasksFromCsv(const std::filesystem::path &path, std::vector<Task> &tasks, std::string &error);
bool ExportGanttSvg(const std::filesystem::path &path, const std::vector<Task> &tasks,
                    const SimResult &sim, double max_time, const char *time_unit,
                    const TimelineStats &stats, std::string &error);