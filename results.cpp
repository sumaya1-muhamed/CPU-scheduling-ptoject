#include "Results.h"

std::vector<GanttBlock> makeGantt(const std::vector<int>& timeline)
{
    std::vector<GanttBlock> blocks;
    int total = timeline.size();
    int start = 0;

    for (int t = 1; t <= total; t++) {
        // a block ends when the next time unit has a different process (or the end is reached)
        if (t == total || timeline[t] != timeline[t - 1]) {
            int id = timeline[t - 1];
            if (id == 0) id = -1;          // the timeline uses 0 for idle, the chart uses -1
            blocks.push_back({id, start, t});
            start = t;
        }
    }
    return blocks;
}

void calcResults(std::vector<Process>& p, double& avgWaiting, double& avgTurnaround)
{
    double totalWaiting = 0, totalTurnaround = 0;

    for (int i = 0; i < (int)p.size(); i++) {
        p[i].turnaround = p[i].finish - p[i].arrival;   // total time in the system
        p[i].waiting = p[i].turnaround - p[i].burst;    // time spent waiting
        totalWaiting += p[i].waiting;
        totalTurnaround += p[i].turnaround;
    }

    avgWaiting = totalWaiting / p.size();
    avgTurnaround = totalTurnaround / p.size();
}