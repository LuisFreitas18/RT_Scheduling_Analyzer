#include "main.h"
#include <cerrno>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <map>
#include <utility>

namespace
{
    std::string trim(const std::string &value)
    {
        const size_t first = value.find_first_not_of(" \t\r\n");
        if (first == std::string::npos)
            return {};
        const size_t last = value.find_last_not_of(" \t\r\n");
        return value.substr(first, last - first + 1);
    }

    bool parseCsvRow(const std::string &line, std::vector<std::string> &fields)
    {
        fields.clear();
        std::string field;
        bool quoted = false;
        bool closed_quote = false;
        for (size_t i = 0; i < line.size(); ++i)
        {
            const char ch = line[i];
            if (quoted)
            {
                if (ch == '"')
                {
                    if (i + 1 < line.size() && line[i + 1] == '"')
                    {
                        field += '"';
                        ++i;
                    }
                    else
                    {
                        quoted = false;
                        closed_quote = true;
                    }
                }
                else
                {
                    field += ch;
                }
            }
            else if (ch == ',')
            {
                fields.push_back(trim(field));
                field.clear();
                closed_quote = false;
            }
            else if (ch == '"' && trim(field).empty() && !closed_quote)
            {
                field.clear();
                quoted = true;
            }
            else if (closed_quote && !std::isspace(static_cast<unsigned char>(ch)))
            {
                return false;
            }
            else
            {
                field += ch;
            }
        }
        if (quoted)
            return false;
        fields.push_back(trim(field));
        return true;
    }

    std::string normalizeHeader(std::string value)
    {
        if (value.size() >= 3 &&
            static_cast<unsigned char>(value[0]) == 0xEF &&
            static_cast<unsigned char>(value[1]) == 0xBB &&
            static_cast<unsigned char>(value[2]) == 0xBF)
            value.erase(0, 3);

        std::string normalized;
        for (unsigned char ch : value)
        {
            if (std::isalnum(ch))
                normalized += static_cast<char>(std::tolower(ch));
        }
        return normalized;
    }

    bool parseNumber(const std::string &text, double &value)
    {
        const std::string trimmed = trim(text);
        if (trimmed.empty())
            return false;
        errno = 0;
        char *end = nullptr;
        value = std::strtod(trimmed.c_str(), &end);
        while (end && std::isspace(static_cast<unsigned char>(*end)))
            ++end;
        return errno != ERANGE && end != trimmed.c_str() && end && *end == '\0' && std::isfinite(value);
    }

    std::string xmlEscape(const std::string &text)
    {
        std::string result;
        for (char ch : text)
        {
            switch (ch)
            {
            case '&':
                result += "&amp;";
                break;
            case '<':
                result += "&lt;";
                break;
            case '>':
                result += "&gt;";
                break;
            case '"':
                result += "&quot;";
                break;
            case '\'':
                result += "&apos;";
                break;
            default:
                result += ch;
                break;
            }
        }
        return result;
    }
}

bool LoadTasksFromCsv(const std::filesystem::path &path, std::vector<Task> &tasks, std::string &error)
{
    std::ifstream input(path, std::ios::binary);
    if (!input)
    {
        error = "Could not open the selected CSV file.";
        return false;
    }

    std::string line;
    std::vector<std::string> headers;
    if (!std::getline(input, line) || !parseCsvRow(line, headers))
    {
        error = "The CSV file is empty or its header row is malformed.";
        return false;
    }

    enum Column
    {
        Name,
        Arrival,
        Wcet,
        Period,
        Deadline,
        Block,
        ColumnCount
    };
    const std::map<std::string, Column> known_headers = {
        {"name", Name}, {"task", Name}, {"taskname", Name},
        {"arrival", Arrival}, {"arrivala", Arrival}, {"arrivaltime", Arrival},
        {"arrivaloffset", Arrival}, {"a", Arrival},
        {"wcet", Wcet}, {"wcetc", Wcet}, {"execution", Wcet},
        {"executiontime", Wcet}, {"c", Wcet},
        {"period", Period}, {"periodt", Period}, {"t", Period},
        {"deadline", Deadline}, {"deadlined", Deadline},
        {"relativedeadline", Deadline}, {"d", Deadline},
        {"block", Block}, {"blockb", Block}, {"blocking", Block},
        {"blockingtime", Block}, {"b", Block}};
    std::vector<int> column_indices(ColumnCount, -1);
    for (size_t i = 0; i < headers.size(); ++i)
    {
        const auto found = known_headers.find(normalizeHeader(headers[i]));
        if (found == known_headers.end())
            continue;
        const int column = static_cast<int>(found->second);
        if (column_indices[column] != -1)
        {
            error = "The CSV header contains duplicate task columns.";
            return false;
        }
        column_indices[column] = static_cast<int>(i);
    }
    if (column_indices[Name] == -1 || column_indices[Wcet] == -1 ||
        column_indices[Period] == -1 || column_indices[Deadline] == -1)
    {
        error = "CSV header must include name, wcet, period, and deadline columns.";
        return false;
    }

    std::vector<Task> imported_tasks;
    size_t line_number = 1;
    while (std::getline(input, line))
    {
        ++line_number;
        if (trim(line).empty())
            continue;

        std::vector<std::string> fields;
        if (!parseCsvRow(line, fields) || fields.size() != headers.size())
        {
            error = "Malformed CSV row at line " + std::to_string(line_number) + ".";
            return false;
        }

        Task task;
        const std::string name = trim(fields[column_indices[Name]]);
        if (name.empty() || name.size() >= sizeof(task.name))
        {
            error = "Task name is empty or too long at line " + std::to_string(line_number) + ".";
            return false;
        }
        std::snprintf(task.name, sizeof(task.name), "%s", name.c_str());

        double *numeric_values[] = {&task.A, &task.C, &task.T, &task.D, &task.B};
        const Column numeric_columns[] = {Arrival, Wcet, Period, Deadline, Block};
        const double defaults[] = {0.0, task.C, task.T, task.D, 0.0};
        for (size_t i = 0; i < sizeof(numeric_columns) / sizeof(numeric_columns[0]); ++i)
        {
            const int index = column_indices[numeric_columns[i]];
            if (index == -1)
            {
                *numeric_values[i] = defaults[i];
                continue;
            }
            if (!parseNumber(fields[index], *numeric_values[i]))
            {
                error = "Invalid numeric value at line " + std::to_string(line_number) + ".";
                return false;
            }
        }
        if (task.A < 0.0 || task.C < 0.0 || task.T <= 0.0 ||
            task.D <= 0.0 || task.B < 0.0)
        {
            error = "Task values are out of range at line " + std::to_string(line_number) +
                    " (A/C/B must be non-negative; T/D must be positive).";
            return false;
        }
        imported_tasks.push_back(task);
    }
    if (imported_tasks.empty())
    {
        error = "The CSV file contains no task rows.";
        return false;
    }

    tasks = std::move(imported_tasks);
    error.clear();
    return true;
}

bool ExportGanttSvg(const std::filesystem::path &path, const std::vector<Task> &tasks,
                    const SimResult &sim, double max_time, const char *time_unit,
                    const TimelineStats &stats, std::string &error)
{
    if (max_time <= 0.0 || !std::isfinite(max_time))
    {
        error = "Timeline duration must be positive to export an SVG.";
        return false;
    }

    constexpr double px_per_unit = 20.0;
    constexpr double left_margin = 150.0;
    constexpr double top_margin = 78.0;
    constexpr double row_height = 42.0;
    constexpr double bar_height = 22.0;
    const double width = left_margin + max_time * px_per_unit + 40.0;
    const double height = top_margin + tasks.size() * row_height + 34.0;
    const std::string unit = xmlEscape(time_unit ? time_unit : "unit");
    const std::string unit_label = unit.empty() ? "unit" : unit;
    std::ofstream output(path, std::ios::binary);
    if (!output)
    {
        error = "Could not create the SVG file.";
        return false;
    }

    output << std::fixed << std::setprecision(2);
    output << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
           << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << width
           << "\" height=\"" << height << "\" viewBox=\"0 0 " << width << " " << height << "\">\n"
           << "<rect width=\"100%\" height=\"100%\" fill=\"#202020\"/>\n"
           << "<g font-family=\"Arial, sans-serif\" fill=\"#eeeeee\">\n"
           << "<text x=\"12\" y=\"24\" font-size=\"16\">Scheduling timeline (" << unit_label << ")</text>\n"
           << "<text x=\"12\" y=\"48\" font-size=\"13\">CPU Idle: " << stats.cpu_idle_percent
           << "% | Preemptions: " << stats.preemption_count << "</text>\n"
           << "<text x=\"" << left_margin << "\" y=\"68\" font-size=\"12\">Time (" << unit_label << ")</text>\n";

    double tick_step = 1.0;
    if (px_per_unit < 12.0)
        tick_step = 5.0;
    else if (px_per_unit < 25.0)
        tick_step = 2.0;
    for (double t = 0.0; t <= max_time + 1e-9; t += tick_step)
    {
        const double x = left_margin + t * px_per_unit;
        output << "<line x1=\"" << x << "\" y1=\"" << top_margin - 8.0 << "\" x2=\"" << x
               << "\" y2=\"" << top_margin + tasks.size() * row_height
               << "\" stroke=\"#606060\" stroke-width=\"1\"/>\n"
               << "<text x=\"" << x - 5.0 << "\" y=\"" << height - 8.0
               << "\" font-size=\"11\">" << t << "</text>\n";
    }

    const char *colors[] = {"#4296fa", "#48c774", "#ffb74d", "#ba68c8", "#4dd0e1", "#f06292"};
    for (size_t i = 0; i < tasks.size(); ++i)
    {
        const double y = top_margin + i * row_height;
        if (i % 2 == 1)
            output << "<rect x=\"0\" y=\"" << y << "\" width=\"" << width
                   << "\" height=\"" << row_height << "\" fill=\"#ffffff\" opacity=\"0.04\"/>\n";
        output << "<line x1=\"0\" y1=\"" << y + row_height << "\" x2=\"" << width
               << "\" y2=\"" << y + row_height << "\" stroke=\"#505050\"/>\n"
               << "<text x=\"10\" y=\"" << y + 25.0 << "\" font-size=\"13\">["
               << i << "] " << xmlEscape(tasks[i].name) << "</text>\n";
    }

    for (const auto &slice : sim.slices)
    {
        const double x = left_margin + slice.start * px_per_unit;
        const double y = top_margin + (slice.task_idx + 0.5) * row_height - bar_height * 0.5;
        const double bar_width = (slice.end - slice.start) * px_per_unit;
        output << "<rect x=\"" << x << "\" y=\"" << y << "\" width=\"" << bar_width
               << "\" height=\"" << bar_height << "\" rx=\"3\" fill=\""
               << (slice.missed_deadline ? "#eb4034" : colors[slice.task_idx % 6]) << "\"/>\n";
        if (slice.interrupted_incomplete)
            output << "<rect x=\"" << x - 1.0 << "\" y=\"" << y - 1.0
                   << "\" width=\"" << bar_width + 2.0 << "\" height=\"" << bar_height + 2.0
                   << "\" rx=\"3\" fill=\"none\" stroke=\"#ff3737\" stroke-width=\"2\"/>\n";
        if (slice.job_completed)
            output << "<circle cx=\"" << x + bar_width - 3.0 << "\" cy=\"" << y + bar_height - 3.0
                   << "\" r=\"3\" fill=\"#ffffff\"/>\n";
        if (bar_width > 28.0)
            output << "<text x=\"" << x + 4.0 << "\" y=\"" << y + 15.0
                   << "\" font-size=\"11\" fill=\"#101010\">J" << slice.job_num + 1 << "</text>\n";
    }

    for (const auto &marker : sim.markers)
    {
        if (marker.task_idx < 0 || static_cast<size_t>(marker.task_idx) >= tasks.size())
            continue;
        const double x = left_margin + marker.time * px_per_unit;
        const double y = top_margin + (marker.task_idx + 0.5) * row_height;
        const char *color = marker.is_deadline ? (marker.missed ? "#ff3c3c" : "#ffa032") : "#50dc78";
        output << "<path d=\"M " << x - 4.0 << " " << y - 4.0 << " L " << x << " " << y + 4.0
               << " L " << x + 4.0 << " " << y - 4.0 << "\" fill=\"none\" stroke=\""
               << color << "\" stroke-width=\"1.5\"/>\n";
    }

    output << "</g>\n</svg>\n";
    if (!output)
    {
        error = "Failed while writing the SVG file.";
        return false;
    }
    error.clear();
    return true;
}
