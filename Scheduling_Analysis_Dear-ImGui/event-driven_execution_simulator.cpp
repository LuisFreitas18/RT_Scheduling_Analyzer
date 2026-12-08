// EVENT-DRIVEN EXECUTION SIMULATOR (FOR GANTT DIAGRAM)

#include "main.h"

SimResult simulateSchedule(const std::vector<Task> &tasks, SchedPolicy policy, double max_time)
{
    SimResult res;
    if (tasks.empty() || max_time <= 0.0)
        return res;

    struct SimJob
    {
        int task_idx;
        int job_num;
        double arrival;
        double abs_deadline;
        double rem_exec;
    };

    std::vector<SimJob> all_jobs;
    for (int i = 0; i < static_cast<int>(tasks.size()); ++i)
    {
        if (tasks[i].T <= 0.0 || tasks[i].C <= 0.0)
            continue;
        int k = 0;
        while (true)
        {
            double arr = tasks[i].A + k * tasks[i].T;
            if (arr >= max_time - 1e-9)
                break;
            double dl = arr + tasks[i].D;
            all_jobs.push_back({i, k, arr, dl, tasks[i].C});
            res.markers.push_back({i, k, arr, false, false});
            if (dl <= max_time + 1e-9)
            {
                res.markers.push_back({i, k, dl, true, false});
            }
            k++;
            if (k > 5000)
                break; // Safety cap
        }
    }

    double t = 0.0;
    const double EPS = 1e-9;

    while (t < max_time - EPS)
    {
        // Find highest-priority ready job at time t
        int best_idx = -1;
        for (int j = 0; j < static_cast<int>(all_jobs.size()); ++j)
        {
            if (all_jobs[j].arrival <= t + EPS && all_jobs[j].rem_exec > EPS)
            {
                if (best_idx == -1)
                {
                    best_idx = j;
                }
                else
                {
                    if (policy == SchedPolicy::EDF)
                    {
                        if (all_jobs[j].abs_deadline < all_jobs[best_idx].abs_deadline - EPS ||
                            (std::abs(all_jobs[j].abs_deadline - all_jobs[best_idx].abs_deadline) <= EPS &&
                             all_jobs[j].task_idx < all_jobs[best_idx].task_idx))
                        {
                            best_idx = j;
                        }
                    }
                    else
                    { // FPS: lower task_idx = higher priority
                        if (all_jobs[j].task_idx < all_jobs[best_idx].task_idx)
                        {
                            best_idx = j;
                        }
                    }
                }
            }
        }

        // Find next future arrival event after t
        double next_arrival = max_time;
        for (const auto &job : all_jobs)
        {
            if (job.arrival > t + EPS && job.arrival < next_arrival)
            {
                next_arrival = job.arrival;
            }
        }

        if (best_idx == -1)
        {
            // CPU Idle until next arrival
            t = next_arrival;
        }
        else
        {
            // Run selected job until completion, next arrival, or max_time
            double run_until = (std::min)({t + all_jobs[best_idx].rem_exec, next_arrival, max_time});
            double dt = run_until - t;
            if (dt <= EPS)
                break;

            bool missed = (run_until > all_jobs[best_idx].abs_deadline + EPS);
            all_jobs[best_idx].rem_exec -= dt;

            // Merge contiguous execution slices of the same job
            if (!res.slices.empty() &&
                res.slices.back().task_idx == all_jobs[best_idx].task_idx &&
                res.slices.back().job_num == all_jobs[best_idx].job_num &&
                std::abs(res.slices.back().end - t) <= EPS)
            {
                res.slices.back().end = run_until;
                res.slices.back().missed_deadline |= missed;
            }
            else
            {
                res.slices.push_back({all_jobs[best_idx].task_idx,
                                      all_jobs[best_idx].job_num,
                                      t,
                                      run_until,
                                      missed});
            }
            t = run_until;
        }
    }

    // Flag missed deadlines on markers
    for (auto &m : res.markers)
    {
        if (!m.is_deadline)
            continue;
        for (const auto &job : all_jobs)
        {
            if (job.task_idx == m.task_idx && job.job_num == m.job_num)
            {
                if (job.rem_exec > EPS)
                    m.missed = true;
                break;
            }
        }
        for (const auto &s : res.slices)
        {
            if (s.task_idx == m.task_idx && s.job_num == m.job_num && s.missed_deadline)
            {
                m.missed = true;
            }
        }
    }

    return res;
}