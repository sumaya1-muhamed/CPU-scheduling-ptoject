
#include "Scheduler.h"

#include <queue>
using namespace std;


int keyOf(const Process& p, int type) {
    if (type == FCFS) return p.arrival;   
    if (type == SJF) return p.burst;      
    if (type == SRTF) return p.remaining; 
    return p.priority;                    
}

int pickBest(const vector<Process>& p, int time, int type, int current) {
    int best = current;
    for (int i = 0; i < (int)p.size(); i++) {
        if (p[i].arrival > time) continue;    
        if (p[i].remaining == 0) continue;    
        if (best == -1 || keyOf(p[i], type) < keyOf(p[best], type)) {
            best = i;
        }
    }
    return best;  
}

vector<int> simulate(vector<Process>& p, int type, int quantum) {
    vector<int> timeline;
    queue<int> ready;     
    int n = p.size();
    int time = 0;
    int finished = 0;
    int running = -1;     
    int sliceUsed = 0;    
    while (finished < n) {
        
            for (int i = 0; i < n; i++) {
                if (p[i].arrival == time) ready.push(i);
            }
            if (running != -1 && sliceUsed == quantum) {
                ready.push(running);
                running = -1;
            }
        }
    
        if (type == SRTF) {
            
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
            if (running == -1) running = pickBest(p, time, type, -1);
        }

        if (running == -1) {
            timeline.push_back(0);  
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
