// MAIN DEAR IMGUI WINDOW

#include "main.h"
#include <nfd.h>

void RenderSchedulingAnalyzerWindow()
{
    static std::vector<Task> tasks = {
        {"ControlLoop", 2.0, 5.0, 4.0, 0.0, 0.0},
        {"SensorRead", 2.0, 7.0, 7.0, 0.0, 1.0},
        {"Telemetry", 3.0, 12.0, 10.0, 0.0, 0.0}};
    static SchedPolicy selected_policy = SchedPolicy::EDF;
    static bool preemptive = true;
    static double max_diagram_time = 25.0;
    static float zoom_px_per_unit = 32.0f;
    static char time_unit[16] = "unit";
    static std::string io_message;
    static bool io_error = false;
    ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(1060, 680), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Real-Time Scheduling Analyzer & Execution Timeline"))
    {
        ImGui::End();
        return;
    }
    // --- Top Toolbar ---
    if (ImGui::Button("+ Add Task"))
    {
        Task t;
        std::snprintf(t.name, sizeof(t.name), "Task_%zu", tasks.size() + 1);
        tasks.push_back(t);
    }
    ImGui::SameLine();
    if (ImGui::Button("Sort RM (Period)"))
    {
        std::sort(tasks.begin(), tasks.end(), [](const Task &a, const Task &b)
                  { return a.T < b.T; });
    }
    ImGui::SameLine();
    if (ImGui::Button("Sort DM (Deadline)"))
    {
        std::sort(tasks.begin(), tasks.end(), [](const Task &a, const Task &b)
                  { return a.D < b.D; });
    }
    ImGui::SameLine();
    if (ImGui::Button("Import CSV"))
    {
        nfdu8char_t *selected_path = nullptr;
        const nfdu8filteritem_t filter = {"CSV files", "csv"};
        const nfdresult_t result = NFD_OpenDialogU8(&selected_path, &filter, 1, nullptr);
        if (result == NFD_OKAY)
        {
            std::string error;
            const std::filesystem::path path = std::filesystem::u8path(selected_path);
            NFD_FreePathU8(selected_path);
            if (LoadTasksFromCsv(path, tasks, error))
            {
                io_message = "Imported tasks from CSV.";
                io_error = false;
            }
            else
            {
                io_message = error;
                io_error = true;
            }
        }
        else if (result == NFD_ERROR)
        {
            io_message = std::string("CSV dialog failed: ") + NFD_GetError();
            io_error = true;
        }
    }
    double total_U = 0.0;
    for (const auto &t : tasks)
    {
        if (t.T > 0.0)
            total_U += t.C / t.T;
    }
    ImGui::SameLine(ImGui::GetWindowWidth() - 250);
    ImVec4 u_color = (total_U <= 1.0) ? ImVec4(0.2f, 0.85f, 0.3f, 1.0f) : ImVec4(0.95f, 0.25f, 0.25f, 1.0f);
    ImGui::TextColored(u_color, "Total Utilization (U): %.2f%%", total_U * 100.0);
    ImGui::Separator();
    if (!io_message.empty())
    {
        const ImVec4 message_color = io_error
                                         ? ImVec4(1.0f, 0.35f, 0.3f, 1.0f)
                                         : ImVec4(0.3f, 0.85f, 0.4f, 1.0f);
        ImGui::TextColored(message_color, "%s", io_message.c_str());
    }
    // --- Task Configuration & WCRT Table ---
    ImGui::TextDisabled("WCRT analysis: %s%s",
                        preemptive ? "preemptive" : "non-preemptive",
                        preemptive ? "" : " (EDF includes a conservative lower-priority blocking bound)");
    constexpr ImGuiTableFlags table_flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                                            ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollX |
                                            ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit;
    if (ImGui::BeginTable("TaskTable", 10, table_flags, ImVec2(0, 220)))
    {
        ImGui::TableSetupColumn("Prio", ImGuiTableColumnFlags_WidthFixed, 55.0f);
        ImGui::TableSetupColumn("Task Name", ImGuiTableColumnFlags_WidthFixed, 200.0f);
        ImGui::TableSetupColumn("Arrival (A)", ImGuiTableColumnFlags_WidthFixed, 75.0f);
        ImGui::TableSetupColumn("WCET (C)", ImGuiTableColumnFlags_WidthFixed, 70.0f);
        ImGui::TableSetupColumn("Period (T)", ImGuiTableColumnFlags_WidthFixed, 70.0f);
        ImGui::TableSetupColumn("Deadline(D)", ImGuiTableColumnFlags_WidthFixed, 80.0f);
        ImGui::TableSetupColumn("Block (B)", ImGuiTableColumnFlags_WidthFixed, 70.0f);
        ImGui::TableSetupColumn(preemptive ? "FPS WCRT (P)" : "FPS WCRT (NP)", ImGuiTableColumnFlags_WidthFixed, 105.0f);
        ImGui::TableSetupColumn(preemptive ? "EDF WCRT (P)" : "EDF WCRT (NP)", ImGuiTableColumnFlags_WidthFixed, 105.0f);
        ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 50.0f);
        ImGui::TableHeadersRow();
        int delete_idx = -1;
        int swap_a = -1, swap_b = -1;
        for (size_t i = 0; i < tasks.size(); ++i)
        {
            ImGui::TableNextRow();
            ImGui::PushID(static_cast<int>(i));
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%zu", i);
            ImGui::SameLine();
            if (ImGui::SmallButton("^") && i > 0)
            {
                swap_a = i;
                swap_b = i - 1;
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("v") && i + 1 < tasks.size())
            {
                swap_a = i;
                swap_b = i + 1;
            }
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputText("##name", tasks[i].name, sizeof(tasks[i].name));
            ImGui::TableSetColumnIndex(2);
            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputDouble("##A", &tasks[i].A, 0.0, 0.0, "%.2f");
            tasks[i].A = (std::max)(0.0, tasks[i].A);
            ImGui::TableSetColumnIndex(3);
            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputDouble("##C", &tasks[i].C, 0.0, 0.0, "%.2f");
            tasks[i].C = (std::max)(0.0, tasks[i].C);
            ImGui::TableSetColumnIndex(4);
            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputDouble("##T", &tasks[i].T, 0.0, 0.0, "%.2f");
            tasks[i].T = (std::max)(0.01, tasks[i].T);
            ImGui::TableSetColumnIndex(5);
            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputDouble("##D", &tasks[i].D, 0.0, 0.0, "%.2f");
            tasks[i].D = (std::max)(0.01, tasks[i].D);
            ImGui::TableSetColumnIndex(6);
            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputDouble("##B", &tasks[i].B, 0.0, 0.0, "%.2f");
            tasks[i].B = (std::max)(0.0, tasks[i].B);
            ImGui::TableSetColumnIndex(7);
            if (tasks[i].D > tasks[i].T)
            {
                ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.2f, 1.0f), "D > T (N/A)");
            }
            else
            {
                double fps_r = computeFPSResponseTime(tasks, i, preemptive);
                if (fps_r < 0.0 || fps_r > tasks[i].D + 1e-9)
                {
                    ImGui::TextColored(ImVec4(0.95f, 0.25f, 0.25f, 1.0f), "MISS");
                }
                else
                {
                    ImGui::TextColored(ImVec4(0.2f, 0.85f, 0.3f, 1.0f), "%.2f (OK)", fps_r);
                }
            }
            ImGui::TableSetColumnIndex(8);
            double edf_r = computeEDFResponseTime(tasks, i, preemptive);
            if (edf_r < 0.0 || edf_r > tasks[i].D + 1e-9)
            {
                ImGui::TextColored(ImVec4(0.95f, 0.25f, 0.25f, 1.0f), "MISS");
            }
            else
            {
                ImGui::TextColored(ImVec4(0.2f, 0.85f, 0.3f, 1.0f), "%.2f (OK)", edf_r);
            }
            ImGui::TableSetColumnIndex(9);
            if (ImGui::Button("Del"))
            {
                delete_idx = static_cast<int>(i);
            }
            ImGui::PopID();
        }
        if (swap_a != -1 && swap_b != -1)
            std::swap(tasks[swap_a], tasks[swap_b]);
        if (delete_idx != -1)
            tasks.erase(tasks.begin() + delete_idx);
        ImGui::EndTable();
    }
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    // --- Execution Diagram Controls ---
    ImGui::Text("Execution Diagram Policy:");
    ImGui::SameLine();
    int policy_int = static_cast<int>(selected_policy);
    ImGui::RadioButton("EDF (Earliest Deadline First)", &policy_int, 0);
    ImGui::SameLine();
    ImGui::RadioButton("FPS (Fixed-Priority / Row Order)", &policy_int, 1);
    ImGui::SameLine();
    ImGui::Checkbox("Preemptive", &preemptive);
    selected_policy = static_cast<SchedPolicy>(policy_int);
    ImGui::SetNextItemWidth(130.0f);
    ImGui::InputDouble("Max Time Limit", &max_diagram_time, 10.0, 100.0, "%.1f");
    max_diagram_time = std::clamp(max_diagram_time, 1.0, 10000.0);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(160.0f);
    ImGui::SliderFloat("Zoom (px/unit)", &zoom_px_per_unit, 0.5f, 80.0f, "%.1f");
    ImGui::SameLine();
    ImGui::TextDisabled("  |  Green = arrival  Orange = deadline  Red = missed  Red outline = interrupted/incomplete  White dot = completed");
    ImGui::SetNextItemWidth(130.0f);
    ImGui::InputText("Time unit", time_unit, sizeof(time_unit));
    ImGui::SameLine();
    ImGui::TextDisabled("Used for observation only; scheduling values are unchanged.");

    // --- Simulate, report statistics, and render Gantt chart ---
    SimResult sim = simulateSchedule(tasks, selected_policy, preemptive, max_diagram_time);
    const TimelineStats stats = calculateTimelineStats(sim, max_diagram_time);
    ImGui::Separator();
    ImGui::Text("CPU Idle: %.2f%%   |   Preemptions: %zu",
                stats.cpu_idle_percent, stats.preemption_count);
    if (sim.truncated)
    {
        ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.25f, 1.0f),
                           "Timeline truncated: reached 5,000 generated jobs for at least one task.");
    }
    ImGui::SameLine();
    if (ImGui::Button("Export SVG"))
    {
        nfdu8char_t *selected_path = nullptr;
        const nfdu8filteritem_t filter = {"SVG image", "svg"};
        const nfdresult_t result = NFD_SaveDialogU8(&selected_path, &filter, 1, nullptr, "schedule.svg");
        if (result == NFD_OKAY)
        {
            std::string error;
            const std::filesystem::path path = std::filesystem::u8path(selected_path);
            NFD_FreePathU8(selected_path);
            if (ExportGanttSvg(path, tasks, sim, max_diagram_time, time_unit, stats, error))
            {
                io_message = "Exported timeline as SVG.";
                io_error = false;
            }
            else
            {
                io_message = error;
                io_error = true;
            }
        }
        else if (result == NFD_ERROR)
        {
            io_message = std::string("SVG dialog failed: ") + NFD_GetError();
            io_error = true;
        }
    }
    RenderGanttChart(tasks, sim, max_diagram_time, zoom_px_per_unit, time_unit);
    ImGui::End();
}