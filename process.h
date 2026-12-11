#ifndef PROCESS_H
#define PROCESS_H


struct Process {
    int id;
    int arrival;
    int burst;
    int priority;
    int remaining;
    int finish;
    int waiting;
    int turnaround;
};

Process makeProcess(int id, int arrival, int burst, int priority);

#endif