// The scheduling code.
//
// Idea: the program moves a clock forward ONE time unit at a time.
// At every time unit it decides which process gets the CPU, and writes
// that process's id into "timeline".

#include "Scheduler.h"

#include <queue>
using namespace std;

// The number we compare to choose a process (the smaller, the better).
// (helper, only used in this file)
int keyOf(const Process& p, int type) {
    if (type == FCFS) return p.arrival;   // earliest arrival first
    if (type == SJF) return p.burst;      // shortest total burst first
    if (type == SRTF) return p.remaining; // shortest remaining time first
    return p.priority;                    // PRIORITY: most important first
}

// Finds the best process that has already arrived and is not finished.
// "current" is the process already on the CPU (-1 if none). It keeps the CPU
// when another process is only equally good. Ties go to the one listed first.
// (helper, only used in this file)
int pickBest(const vector<Process>& p, int time, int type, int current) {
    int best = current;
    for (int i = 0; i < (int)p.size(); i++) {
        if (p[i].arrival > time) continue;    // has not arrived yet
        if (p[i].remaining == 0) continue;    // already finished
        if (best == -1 || keyOf(p[i], type) < keyOf(p[best], type)) {
            best = i;
        }
    }
    return best;  // -1 if nobody is ready
}

vector<int> simulate(vector<Process>& p, int type, int quantum) {
    vector<int> timeline;
    queue<int> ready;     // waiting line, used only by Round Robin
    int n = p.size();
    int time = 0;
    int finished = 0;
    int running = -1;     // index of the process on the CPU (-1 = idle)
    int sliceUsed = 0;    // Round Robin: how much of its quantum the running process used

    while (finished < n) {
        // Round Robin: processes arriving right now join the waiting line,
        // and a process that used up its quantum goes to the back of the line.
        if (type == RR) {
            for (int i = 0; i < n; i++) {
                if (p[i].arrival == time) ready.push(i);
            }
            if (running != -1 && sliceUsed == quantum) {
                ready.push(running);
                running = -1;
            }
        }

        // Decide who uses the CPU during this time unit.
        if (type == SRTF) {
            // preemptive: re-check at every time unit
            running = pickBest(p, time, type, running);
        }
        else if (type == RR) {
            if (running == -1 && !ready.empty()) {
                running = ready.front();
                ready.pop();
                sliceUsed = 0;
            }
        }
        else {
            // FCFS, SJF, PRIORITY are non-preemptive: choose only when the CPU is free
            if (running == -1) running = pickBest(p, time, type, -1);
        }

        // Run for one time unit.
        if (running == -1) {
            timeline.push_back(0);  // idle
        }
        else {
            timeline.push_back(p[running].id);
            p[running].remaining--;
            sliceUsed++;
            if (p[running].remaining == 0) {
                p[running].finish = time + 1;
                finished++;
                running = -1;
            }
        }
        time++;
    }
    return timeline;
}