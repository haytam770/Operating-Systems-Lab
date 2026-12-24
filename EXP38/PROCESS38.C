#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PROC 30
#define MAX_NAME 20

typedef struct {
    int pid;
    int ppid;
    char name[MAX_NAME];
    int arrival;
    int burst;
    int priority;
    int remaining;
    int start;
    int completion;
    int waiting;
    int turnaround;
    int active;
    int finished;
} PCB;

PCB proc[MAX_PROC];
int count = 0;
int nextPid = 1;

int findIndex(int pid) {
    int i;
    for (i = 0; i < count; i++)
        if (proc[i].pid == pid && proc[i].active)
            return i;
    return -1;
}

void initialize(void) {
    int i;
    int pids[10] = {1,2,3,4,5,6,7,8,9,10};
    int ppids[10] = {0,1,2,3,1,5,6,2,8,9};
    int arrivals[10] = {0,0,2,3,1,4,5,2,6,7};
    int bursts[10] = {5,3,4,2,6,3,2,5,4,3};
    int priorities[10] = {3,2,4,2,1,3,2,4,3,2};
    char *names[10] = {"System","Editor","WorkerA","WorkerB","Browser",
                       "TabA","Render","Service","ChildA","ChildB"};
    count = 10;
    nextPid = 11;
    for (i = 0; i < count; i++) {
        proc[i].pid = pids[i];
        proc[i].ppid = ppids[i];
        strcpy(proc[i].name, names[i]);
        proc[i].arrival = arrivals[i];
        proc[i].burst = bursts[i];
        proc[i].priority = priorities[i];
        proc[i].remaining = bursts[i];
        proc[i].start = -1;
        proc[i].completion = 0;
        proc[i].waiting = 0;
        proc[i].turnaround = 0;
        proc[i].active = 1;
        proc[i].finished = 0;
    }
}

void displayProcesses(void) {
    int i;
    printf("\nPID PPID NAME             ARRIVAL BURST PRIORITY STATUS\n");
    for (i = 0; i < count; i++) {
        if (proc[i].active)
            printf("%-3d %-4d %-16s %-7d %-5d %-8d %s\n",
                   proc[i].pid, proc[i].ppid, proc[i].name,
                   proc[i].arrival, proc[i].burst, proc[i].priority,
                   proc[i].finished ? "Finished" : "Ready");
    }
}

int createProcess(int ppid, char *name, int arrival, int burst, int priority) {
    int parent;
    if (count >= MAX_PROC || burst <= 0 || arrival < 0 ||
        priority < 0 || priority > 8)
        return -1;
    if (ppid != 0 && findIndex(ppid) < 0)
        return -1;
    parent = count;
    proc[parent].pid = nextPid++;
    proc[parent].ppid = ppid;
    strncpy(proc[parent].name, name, MAX_NAME - 1);
    proc[parent].name[MAX_NAME - 1] = '\0';
    proc[parent].arrival = arrival;
    proc[parent].burst = burst;
    proc[parent].priority = priority;
    proc[parent].remaining = burst;
    proc[parent].start = -1;
    proc[parent].completion = 0;
    proc[parent].waiting = 0;
    proc[parent].turnaround = 0;
    proc[parent].active = 1;
    proc[parent].finished = 0;
    count++;
    return proc[parent].pid;
}

void terminateTree(int pid) {
    int i;
    for (i = 0; i < count; i++)
        if (proc[i].active && proc[i].ppid == pid)
            terminateTree(proc[i].pid);
    i = findIndex(pid);
    if (i >= 0)
        proc[i].active = 0;
}

void showTreeLevel(int parent, int level) {
    int i, j;
    for (i = 0; i < count; i++) {
        if (proc[i].active && proc[i].ppid == parent) {
            for (j = 0; j < level; j++)
                printf("  ");
            printf("|-- PID %d (%s)\n", proc[i].pid, proc[i].name);
            showTreeLevel(proc[i].pid, level + 1);
        }
    }
}

void displayTree(void) {
    printf("\nPROCESS TREE (root PID 1)\n");
    printf("PID 1 (System)\n");
    showTreeLevel(1, 1);
}

void saveResults(void) {
    FILE *fp;
    int i;
    fp = fopen("SCHED38.TXT", "w");
    if (fp == NULL) {
        printf("Could not create SCHED38.TXT\n");
        return;
    }
    fprintf(fp, "FCFS SCHEDULING RESULTS\n");
    fprintf(fp, "PID ARRIVAL BURST START COMPLETION WAIT TURNAROUND\n");
    for (i = 0; i < count; i++)
        if (proc[i].active && proc[i].finished)
            fprintf(fp, "%d %d %d %d %d %d %d\n",
                    proc[i].pid, proc[i].arrival, proc[i].burst,
                    proc[i].start, proc[i].completion,
                    proc[i].waiting, proc[i].turnaround);
    fclose(fp);
    printf("Results saved to SCHED38.TXT\n");
}

void scheduleFCFS(void) {
    int order[MAX_PROC], n = 0, i, j, temp;
    int time = 0, totalWait = 0, totalTurn = 0;
    for (i = 0; i < count; i++) {
        if (proc[i].active) {
            proc[i].finished = 0;
            proc[i].remaining = proc[i].burst;
            proc[i].start = -1;
            order[n++] = i;
        }
    }
    for (i = 0; i < n - 1; i++)
        for (j = i + 1; j < n; j++)
            if (proc[order[j]].arrival < proc[order[i]].arrival ||
                (proc[order[j]].arrival == proc[order[i]].arrival &&
                 proc[order[j]].pid < proc[order[i]].pid)) {
                temp = order[i]; order[i] = order[j]; order[j] = temp;
            }
    printf("\nFCFS SCHEDULING RESULTS\n");
    printf("PID ARRIVAL BURST START COMPLETE WAIT TURNAROUND\n");
    for (i = 0; i < n; i++) {
        int k = order[i];
        if (time < proc[k].arrival)
            time = proc[k].arrival;
        proc[k].start = time;
        proc[k].completion = time + proc[k].burst;
        proc[k].turnaround = proc[k].completion - proc[k].arrival;
        proc[k].waiting = proc[k].start - proc[k].arrival;
        proc[k].remaining = 0;
        proc[k].finished = 1;
        time = proc[k].completion;
        totalWait += proc[k].waiting;
        totalTurn += proc[k].turnaround;
        printf("%-3d %-7d %-5d %-5d %-8d %-4d %d\n",
               proc[k].pid, proc[k].arrival, proc[k].burst,
               proc[k].start, proc[k].completion,
               proc[k].waiting, proc[k].turnaround);
    }
    if (n > 0)
        printf("Average waiting time: %.2f\n", (double)totalWait / n);
    if (n > 0)
        printf("Average turnaround time: %.2f\n", (double)totalTurn / n);
    saveResults();
}

void modifyProcess(void) {
    int pid, arrival, burst, i;
    printf("PID to modify: ");
    if (scanf("%d", &pid) != 1) return;
    i = findIndex(pid);
    if (i < 0) { printf("Process not found.\n"); return; }
    printf("New arrival time: ");
    if (scanf("%d", &arrival) != 1) return;
    printf("New service time: ");
    if (scanf("%d", &burst) != 1) return;
    if (arrival < 0 || burst <= 0) {
        printf("Invalid values.\n"); return;
    }
    proc[i].arrival = arrival;
    proc[i].burst = burst;
    proc[i].remaining = burst;
    proc[i].finished = 0;
    printf("Process updated successfully.\n");
}

void addProcess(void) {
    char name[MAX_NAME];
    int ppid, arrival, burst, priority, pid;
    printf("Parent PID (0 for root): ");
    if (scanf("%d", &ppid) != 1) return;
    printf("Process name (no spaces): ");
    if (scanf("%19s", name) != 1) return;
    printf("Arrival time: ");
    if (scanf("%d", &arrival) != 1) return;
    printf("Service time: ");
    if (scanf("%d", &burst) != 1) return;
    printf("Priority (0-8): ");
    if (scanf("%d", &priority) != 1) return;
    pid = createProcess(ppid, name, arrival, burst, priority);
    if (pid < 0) printf("Process creation failed. Check values or parent PID.\n");
    else printf("Process created. New PID: %d\n", pid);
}

void deleteProcess(void) {
    int pid;
    printf("PID to terminate: ");
    if (scanf("%d", &pid) != 1) return;
    if (findIndex(pid) < 0) {
        printf("Process not found.\n");
        return;
    }
    terminateTree(pid);
    printf("Process %d and all descendants terminated.\n", pid);
}

int main(void) {
    int choice;
    initialize();
    printf("PROCESS MANAGEMENT SIMULATOR\n");
    printf("Initial process count: 10\n");
    do {
        printf("\n1. Display processes\n");
        printf("2. Display process tree\n");
        printf("3. Create process\n");
        printf("4. Modify process\n");
        printf("5. Terminate process\n");
        printf("6. Run FCFS scheduling\n");
        printf("0. Exit\n");
        printf("Choice: ");
        if (scanf("%d", &choice) != 1) break;
        switch (choice) {
        case 1: displayProcesses(); break;
        case 2: displayTree(); break;
        case 3: addProcess(); break;
        case 4: modifyProcess(); break;
        case 5: deleteProcess(); break;
        case 6: scheduleFCFS(); break;
        case 0: printf("Program terminated.\n"); break;
        default: printf("Invalid choice.\n"); break;
        }
    } while (choice != 0);
    return 0;
}
