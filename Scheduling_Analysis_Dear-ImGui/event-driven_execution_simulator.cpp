// EVENT-DRIVEN EXECUTION SIMULATOR (FOR GANTT DIAGRAM)

#include "main.h"
#include <map>
#include <queue>

SimResult simulateSchedule(const std::vector<Task> &tasks, SchedPolicy policy, bool preemptive, double max_time)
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
        bool was_preempted;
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
            if (k >= 5000)
            {
                res.truncated = true;
                break;
            }
            double dl = arr + tasks[i].D;
            all_jobs.push_back({i, k, arr, dl, tasks[i].C, false});
            res.markers.push_back({i, k, arr, false, false});
            if (dl <= max_time + 1e-9)
            {
                res.markers.push_back({i, k, dl, true, false});
            }
            k++;
        }
    }

    double t = 0.0;
    const double EPS = 1e-9;
    int last_running_idx = -1;
    int last_running_slice_idx = -1;
    std::sort(all_jobs.begin(), all_jobs.end(), [](const SimJob &a, const SimJob &b)
              {
                  if (a.arrival != b.arrival)
                      return a.arrival < b.arrival;
                  if (a.task_idx != b.task_idx)
                      return a.task_idx < b.task_idx;
                  return a.job_num < b.job_num;
              });
    const auto lower_priority = [&all_jobs, policy](int lhs, int rhs)
    {
        const SimJob &a = all_jobs[lhs];
        const SimJob &b = all_jobs[rhs];
        if (policy == SchedPolicy::EDF && a.abs_deadline != b.abs_deadline)
            return a.abs_deadline > b.abs_deadline;
        if (a.task_idx != b.task_idx)
            return a.task_idx > b.task_idx;
        return a.job_num > b.job_num;
    };
    std::priority_queue<int, std::vector<int>, decltype(lower_priority)> ready_jobs(lower_priority);
    size_t next_job_index = 0;

    while (t < max_time - EPS)
    {
        while (next_job_index < all_jobs.size() &&
               all_jobs[next_job_index].arrival <= t + EPS)
            ready_jobs.push(static_cast<int>(next_job_index++));

        const double next_arrival = next_job_index < all_jobs.size()
                                        ? all_jobs[next_job_index].arrival
                                        : max_time;

        if (ready_jobs.empty())
        {
            // CPU Idle until next arrival
            last_running_idx = -1;
            last_running_slice_idx = -1;
            t = next_arrival;
        }
        else
        {
            const int best_idx = ready_jobs.top();
            ready_jobs.pop();

            // Run selected job until completion, next arrival, or max_time
            double run_until = preemptive
                                   ? (std::min)({t + all_jobs[best_idx].rem_exec, next_arrival, max_time})
                                   : (std::min)(t + all_jobs[best_idx].rem_exec, max_time);
            double dt = run_until - t;
            if (dt <= EPS)
                break;

            if (preemptive && last_running_idx >= 0 && last_running_idx != best_idx &&
                all_jobs[last_running_idx].rem_exec > EPS)
            {
                ++res.preemption_count;
                all_jobs[last_running_idx].was_preempted = true;
            }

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
                                      missed,
                                      false,
                                      false});
            }
            t = run_until;
            last_running_idx = best_idx;
            last_running_slice_idx = static_cast<int>(res.slices.size()) - 1;
            if (all_jobs[best_idx].rem_exec > EPS)
                ready_jobs.push(best_idx);
        }
    }

    std::map<std::pair<int, int>, size_t> last_slice_by_job;
    std::map<std::pair<int, int>, bool> interrupted_jobs;
    for (size_t i = 0; i < res.slices.size(); ++i)
        last_slice_by_job[{res.slices[i].task_idx, res.slices[i].job_num}] = i;
    for (const auto &job : all_jobs)
    {
        const std::pair<int, int> key = {job.task_idx, job.job_num};
        if (job.was_preempted && job.rem_exec > EPS)
            interrupted_jobs[key] = true;
        if (job.rem_exec <= EPS)
        {
            const auto last_slice = last_slice_by_job.find(key);
            if (last_slice != last_slice_by_job.end())
                res.slices[last_slice->second].job_completed = true;
        }
    }
    for (auto &slice : res.slices)
    {
        if (interrupted_jobs.find({slice.task_idx, slice.job_num}) != interrupted_jobs.end())
            slice.interrupted_incomplete = true;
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

TimelineStats calculateTimelineStats(const SimResult &sim, double max_time)
{
    TimelineStats stats;
    if (max_time <= 0.0)
        return stats;

    double busy_time = 0.0;
    for (const auto &slice : sim.slices)
        busy_time += (std::max)(0.0, slice.end - slice.start);
    stats.preemption_count = sim.preemption_count;

    const double idle_time = (std::max)(0.0, max_time - busy_time);
    stats.cpu_idle_percent = 100.0 * idle_time / max_time;
    return stats;
}