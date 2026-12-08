// WORST-CASE RESPONSE TIME (WCRT) ANALYSIS ENGINES

#include "main.h"

double computeBusyPeriodEDF(const std::vector<Task> &tasks)
{
    double L = 0.0;
    for (const auto &t : tasks)
        L += t.C;
    if (L <= 0.0)
        return 0.0;

    int safety = 0;
    while (safety++ < 10000)
    {
        double next_L = 0.0;
        for (const auto &t : tasks)
        {
            if (t.T > 0.0)
                next_L += std::ceil(L / t.T) * t.C;
        }
        if (std::abs(next_L - L) < 1e-9)
            break;
        L = next_L;
    }
    return L;
}

double computeEDFResponseTime(const std::vector<Task> &tasks, size_t i, bool preemptive)
{
    double U = 0.0;
    for (const auto &t : tasks)
    {
        if (t.T <= 0.0 || t.C < 0.0)
            return -1.0;
        U += t.C / t.T;
    }
    if (U > 1.0 + 1e-9)
        return -1.0;

    double L = computeBusyPeriodEDF(tasks);
    const Task &target = tasks[i];
    double blocking = target.B;
    if (!preemptive)
    {
        double max_execution = 0.0;
        for (size_t j = 0; j < tasks.size(); ++j)
        {
            if (j != i && tasks[j].D > target.D)
                max_execution = (std::max)(max_execution, tasks[j].C);
        }
        blocking += max_execution;
    }
    double max_R = 0.0;

    std::vector<double> offsets = {0.0};
    for (size_t j = 0; j < tasks.size(); ++j)
    {
        int max_k = static_cast<int>(std::ceil((L + target.D) / tasks[j].T));
        for (int k = 0; k <= max_k; ++k)
        {
            double a = k * tasks[j].T + tasks[j].D - target.D;
            if (a >= 0.0 && a < L)
                offsets.push_back(a);
        }
    }

    std::sort(offsets.begin(), offsets.end());
    offsets.erase(std::unique(offsets.begin(), offsets.end(),
                              [](double x, double y)
                              { return std::abs(x - y) < 1e-9; }),
                  offsets.end());

    for (double a : offsets)
    {
        double d = a + target.D;
        double w = target.C + blocking;
        int safety = 0;

        while (safety++ < 10000)
        {
            double prev_i = std::floor(a / target.T) * target.C;
            double next_w = prev_i + target.C + blocking;

            for (size_t j = 0; j < tasks.size(); ++j)
            {
                if (j == i)
                    continue;
                double jobs_by_w = std::ceil(w / tasks[j].T);
                double jobs_by_d = (d >= tasks[j].D)
                                       ? (std::floor((d - tasks[j].D) / tasks[j].T) + 1.0)
                                       : 0.0;
                next_w += (std::max)(0.0, (std::min)(jobs_by_w, jobs_by_d)) * tasks[j].C;
            }

            if (std::abs(next_w - w) < 1e-9)
                break;
            w = next_w;
        }
        max_R = (std::max)(max_R, (std::max)(target.C, w - a));
    }
    return max_R;
}

double computeFPSResponseTime(const std::vector<Task> &tasks, size_t i, bool preemptive)
{
    const Task &target = tasks[i];
    if (target.T <= 0.0 || target.C < 0.0)
        return -1.0;

    double blocking = target.B;
    if (!preemptive)
    {
        for (size_t j = i + 1; j < tasks.size(); ++j)
            blocking = (std::max)(blocking, target.B + tasks[j].C);
    }

    double R = target.C + blocking;
    int safety = 0;

    while (safety++ < 10000)
    {
        double next_R = target.C + blocking;
        for (size_t j = 0; j < i; ++j)
        {
            if (tasks[j].T > 0.0)
            {
                next_R += std::ceil(R / tasks[j].T) * tasks[j].C;
            }
        }
        if (next_R > target.D + 1e-9)
            return -1.0;
        if (std::abs(next_R - R) < 1e-9)
            return next_R;
        R = next_R;
    }
    return -1.0;
}