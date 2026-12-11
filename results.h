#ifndef RESULTS_H
#define RESULTS_H

#include <vector>
#include "Process.h"

// One block of the Gantt chart: "process X ran from start to end"
struct GanttBlock {
    int processId;   // -1 means the CPU was idle
    int start;
    int end;
};

// Turns the timeline from simulate() (one process id per time unit, 0 = idle)
// into Gantt blocks. Same idea as printGantt() in the console version.
std::vector<GanttBlock> makeGantt(const std::vector<int>& timeline);

// Works out waiting and turnaround time of every process and the two averages.
// Same formulas as printResults() in the console version.
void calcResults(std::vector<Process>& p, double& avgWaiting, double& avgTurnaround);

#endif
