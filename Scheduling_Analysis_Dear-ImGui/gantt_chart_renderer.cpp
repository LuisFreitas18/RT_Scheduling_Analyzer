// CUSTOM GANTT CHART RENDERER (IMDRAWLIST)

#include "main.h"

void RenderGanttChart(const std::vector<Task> &tasks, const SimResult &sim, double max_time, float px_per_unit, const char *time_unit)
{
    if (tasks.empty())
        return;

    float task_label_width = 0.0f;
    for (size_t i = 0; i < tasks.size(); ++i)
    {
        char label[64];
        std::snprintf(label, sizeof(label), "[%zu] %s", i, tasks[i].name);
        task_label_width = (std::max)(task_label_width, ImGui::CalcTextSize(label).x);
    }
    const float left_margin = (std::max)(165.0f, task_label_width + 30.0f);
    const float top_margin = 28.0f;
    const float row_height = 42.0f;
    const float bar_height = 22.0f;
    const float bottom_margin = 24.0f;

    float canvas_w = left_margin + static_cast<float>(max_time) * px_per_unit + 40.0f;
    float canvas_h = top_margin + tasks.size() * row_height + bottom_margin;

    ImGuiWindowFlags child_flags = ImGuiWindowFlags_HorizontalScrollbar;
    if (canvas_w > ImGui::GetContentRegionAvail().x)
        child_flags |= ImGuiWindowFlags_AlwaysHorizontalScrollbar;
    ImGui::SetNextWindowContentSize(ImVec2(canvas_w, canvas_h));
    ImGui::BeginChild("GanttScrollRegion", ImVec2(0, 0), true, child_flags);

    ImVec2 p0 = ImGui::GetCursorScreenPos();
    ImDrawList *draw = ImGui::GetWindowDrawList();

    // Reserve scrollable area
    ImGui::Dummy(ImVec2(canvas_w, canvas_h));

    ImU32 task_colors[] = {
        IM_COL32(66, 150, 250, 230),
        IM_COL32(72, 199, 116, 230),
        IM_COL32(255, 183, 77, 230),
        IM_COL32(186, 104, 200, 230),
        IM_COL32(77, 208, 225, 230),
        IM_COL32(240, 98, 146, 230)};

    double tick_step = 1.0;
    while (tick_step * px_per_unit < 40.0f)
    {
        const double magnitude = std::pow(10.0, std::floor(std::log10(tick_step)));
        const double normalized_step = tick_step / magnitude;
        if (normalized_step < 1.5)
            tick_step = 2.0 * magnitude;
        else if (normalized_step < 3.5)
            tick_step = 5.0 * magnitude;
        else
            tick_step = 10.0 * magnitude;
    }

    // 1. Vertical Time Grid & Axis Numbers
    char axis_title[64];
    std::snprintf(axis_title, sizeof(axis_title), "Time (%s)", time_unit);
    draw->AddText(ImVec2(p0.x + left_margin + 4.0f, p0.y + 4.0f),
                  IM_COL32(210, 210, 210, 255), axis_title);
    for (double t = 0.0; t <= max_time + 1e-9; t += tick_step)
    {
        float x = p0.x + left_margin + static_cast<float>(t) * px_per_unit;
        draw->AddLine(
            ImVec2(x, p0.y + top_margin - 6.0f),
            ImVec2(x, p0.y + top_margin + tasks.size() * row_height),
            IM_COL32(255, 255, 255, 30));
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%.0f", t);
        draw->AddText(ImVec2(x - 6.0f, p0.y + top_margin + tasks.size() * row_height + 4.0f),
                      IM_COL32(190, 190, 190, 255), buf);
    }
    // 2. Task Swimlanes & Labels
    for (size_t i = 0; i < tasks.size(); ++i)
    {
        float y_top = p0.y + top_margin + i * row_height;
        float y_bot = y_top + row_height;
        if (i % 2 == 1)
        {
            draw->AddRectFilled(
                ImVec2(p0.x, y_top),
                ImVec2(p0.x + canvas_w, y_bot),
                IM_COL32(255, 255, 255, 8));
        }
        draw->AddLine(ImVec2(p0.x, y_bot), ImVec2(p0.x + canvas_w, y_bot), IM_COL32(255, 255, 255, 25));
        char label[64];
        std::snprintf(label, sizeof(label), "[%zu] %s", i, tasks[i].name);
        draw->AddText(ImVec2(p0.x + 12.0f, y_top + (row_height - ImGui::GetTextLineHeight()) * 0.5f),
                      IM_COL32(235, 235, 235, 255), label);
    }
    // Vertical separator after task names
    draw->AddLine(
        ImVec2(p0.x + left_margin, p0.y + top_margin - 6.0f),
        ImVec2(p0.x + left_margin, p0.y + top_margin + tasks.size() * row_height),
        IM_COL32(255, 255, 255, 90));
    // 3. Execution Blocks
    ImVec2 mouse = ImGui::GetMousePos();
    for (const auto &s : sim.slices)
    {
        float x1 = p0.x + left_margin + static_cast<float>(s.start) * px_per_unit;
        float x2 = p0.x + left_margin + static_cast<float>(s.end) * px_per_unit;
        float y_center = p0.y + top_margin + (s.task_idx + 0.5f) * row_height;
        float y1 = y_center - bar_height * 0.5f;
        float y2 = y_center + bar_height * 0.5f;
        ImU32 col = s.missed_deadline
                        ? IM_COL32(235, 64, 52, 240)
                        : task_colors[s.task_idx % 6];
        draw->AddRectFilled(ImVec2(x1, y1), ImVec2(x2, y2), col, 3.0f);
        draw->AddRect(ImVec2(x1, y1), ImVec2(x2, y2), IM_COL32(20, 20, 20, 200), 3.0f);
        if (s.interrupted_incomplete)
            draw->AddRect(
                ImVec2(x1 - 1.0f, y1 - 1.0f),
                ImVec2(x2 + 1.0f, y2 + 1.0f),
                IM_COL32(255, 55, 55, 255), 3.0f, 0, 2.0f);
        // Label inside block if wide enough
        if (x2 - x1 > 26.0f)
        {
            char job_lbl[24];
            std::snprintf(job_lbl, sizeof(job_lbl), "J%d", s.job_num + 1);
            draw->AddText(ImVec2(x1 + 4.0f, y1 + 3.0f), IM_COL32(15, 15, 15, 255), job_lbl);
        }
        if (s.job_completed)
            draw->AddCircleFilled(ImVec2(x2 - 3.0f, y2 - 3.0f), 3.0f, IM_COL32(255, 255, 255, 255));
        // Hover Tooltip
        const bool hovering_slice = mouse.x >= x1 && mouse.x <= x2 && mouse.y >= y1 && mouse.y <= y2;
        const bool hovering_completion_dot = s.job_completed &&
                                             mouse.x >= x2 - 6.0f && mouse.x <= x2 &&
                                             mouse.y >= y2 - 6.0f && mouse.y <= y2;
        if (hovering_slice || hovering_completion_dot)
        {
            ImGui::BeginTooltip();
            ImGui::Text("%s (Job %d)", tasks[s.task_idx].name, s.job_num + 1);
            ImGui::Text("Run: [%.2f -> %.2f] (Duration: %.2f)", s.start, s.end, s.end - s.start);
            if (s.interrupted_incomplete)
                ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "INTERRUPTED - JOB INCOMPLETE");
            if (s.job_completed)
                ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), "JOB COMPLETED");
            if (s.missed_deadline)
            {
                ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "STATUS: DEADLINE MISSED!");
            }
            ImGui::EndTooltip();
        }
    }
    // 4. Arrival (Up Arrow) & Deadline (Down Arrow) Markers
    for (const auto &m : sim.markers)
    {
        float x = p0.x + left_margin + static_cast<float>(m.time) * px_per_unit;
        float y_top = p0.y + top_margin + m.task_idx * row_height + 3.0f;
        float y_bot = p0.y + top_margin + (m.task_idx + 1) * row_height - 3.0f;
        if (!m.is_deadline)
        {
            // Arrival: Green upward arrow
            ImU32 arr_col = IM_COL32(80, 220, 120, 255);
            draw->AddLine(ImVec2(x, y_bot), ImVec2(x, y_top + 4.0f), arr_col, 1.5f);
            draw->AddTriangleFilled(
                ImVec2(x, y_top + 2.0f),
                ImVec2(x - 4.0f, y_top + 8.0f),
                ImVec2(x + 4.0f, y_top + 8.0f),
                arr_col);
        }
        else
        {
            // Deadline: Orange (or Red if missed) downward arrow
            ImU32 dl_col = m.missed ? IM_COL32(255, 60, 60, 255) : IM_COL32(255, 160, 50, 255);
            draw->AddLine(ImVec2(x, y_top + 4.0f), ImVec2(x, y_bot), dl_col, 1.5f);
            draw->AddTriangleFilled(
                ImVec2(x, y_bot),
                ImVec2(x - 4.0f, y_bot - 6.0f),
                ImVec2(x + 4.0f, y_bot - 6.0f),
                dl_col);
        }
    }
    ImGui::EndChild();
}