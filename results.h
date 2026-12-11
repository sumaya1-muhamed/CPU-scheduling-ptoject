#ifndef RESULTS_H
#define RESULTS_H

#include <vector>
#include "Process.h"

struct GanttBlock {
    int processId;  
    int start;
    int end;
};

std::vector<GanttBlock> makeGantt(const std::vector<int>& timeline); 

void calcResults(std::vector<Process>& p, double& avgWaiting, double& avgTurnaround);

#endif
