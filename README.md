# RT_Scheduling_Analyzer
Desktop tool in C++ (Dear ImGui + OpenGL) for Worst-Case Response Time (WCRT) analysis and event-driven execution simulation under different Scheduling Policies.

![RT_Scheduling_Analyzer](docs/imgs/app_readme.jpg "RT_Scheduling_Analyzer")

## Task CSV import

Use **Import CSV** to load tasks. The CSV must have a header row containing `name`, `wcet`, `period`, and `deadline`; `arrival` and `block` are optional and default to `0`. The short aliases `A`, `C`, `T`, `D`, and `B` are accepted. For example:

```csv
name,arrival,wcet,period,deadline,block
ControlLoop,0,2,5,4,0
"Sensor, Read",1,2,7,7,0
```

Task names can be quoted using standard CSV double-quote escaping. Numeric values must be finite; arrival, WCET, and blocking time must be non-negative, and period and deadline must be positive. Import replaces the current task list only after the entire file validates.

## Timeline observations and export

Set **Time unit** to a label such as `ms` or `us` to display it on the timeline and SVG report; the label is observational and does not scale scheduling inputs. **CPU Idle** is the percentage of the displayed interval with no execution. **Preemptions** counts interruptions where a job later resumes. Use **Export SVG** to save a scalable timeline report with the current schedule and those statistics.

Execution slices belonging to a preempted, still-incomplete job have a red outline. A completed job has a white dot at the bottom-right of its final execution slice. The same markers appear in SVG exports.

Native open/save dialogs are provided by Native File Dialog Extended on Windows, macOS, and Linux. Linux builds require its GTK development dependencies.

## Scheduling modes

Choose **EDF** or **FPS**, then enable or clear **Preemptive** to select among preemptive EDF, preemptive FPS, non-preemptive EDF, and non-preemptive FPS. In non-preemptive mode, a selected job runs to completion (or the simulation time limit) before the scheduler chooses another job.

The WCRT columns follow the selected preemption mode. Non-preemptive FPS adds the maximum lower-priority execution time as blocking. Non-preemptive EDF includes a conservative blocking bound from tasks with later relative deadlines, so its result can be pessimistic.

The observation horizon can be set up to 10,000 time units, and timeline zoom ranges down to 0.5 pixels per unit. To keep very long simulations bounded, the simulator generates at most 5,000 jobs per task and displays a warning if that limit truncates a timeline.
