#include "Process.h"

Process makeProcess(int id, int arrival, int burst, int priority) {
    Process p;
    p.id = id;
    p.arrival = arrival;
    p.burst = burst;
    p.priority = priority;
    p.remaining = burst;
    p.finish = 0;
    p.waiting = 0;
    p.turnaround = 0;
    return p;
}