#include <stdio.h>
#include <stdlib.h>

#define N 10

typedef struct {
    int id;
    int arrival;
    int service;
} PCB;

void schedule(PCB p[], int n)
{
    PCB temp[N];
    int i, j, current;
    int start[N];

    for (i = 0; i < n; i++)
        temp[i] = p[i];

    /* Sort by arrival time; preserve original order for ties. */
    for (i = 0; i < n - 1; i++) {
        for (j = 0; j < n - 1 - i; j++) {
            if (temp[j].arrival > temp[j + 1].arrival) {
                PCB t = temp[j];
                temp[j] = temp[j + 1];
                temp[j + 1] = t;
            }
        }
    }

    current = 0;

    printf("\nFCFS Scheduling Results\n");
    printf("---------------------------------------------\n");
    printf("Process ID  Arrival  Service  Start Time\n");
    printf("---------------------------------------------\n");

    for (i = 0; i < n; i++) {
        if (current < temp[i].arrival)
            current = temp[i].arrival;

        start[i] = current;

        printf("%10d  %7d  %7d  %10d\n",
               temp[i].id,
               temp[i].arrival,
               temp[i].service,
               start[i]);

        current += temp[i].service;
    }

    printf("---------------------------------------------\n");
}

int main(void)
{
    PCB p[N] = {
        {0, 0, 3},
        {1, 1, 5},
        {2, 2, 5},
        {3, 3, 4},
        {4, 4, 3},
        {5, 5, 6},
        {6, 6, 2},
        {7, 7, 4},
        {8, 8, 3},
        {9, 9, 5}
    };

    int i, choice, id, newArrival, run;

    printf("FCFS Process Scheduling Simulation\n");
    printf("Initial process information:\n");

    for (i = 0; i < N; i++) {
        printf("P%d: Arrival = %d, Service = %d\n",
               p[i].id, p[i].arrival, p[i].service);
    }

    run = 1;

    while (run) {
        schedule(p, N);

        printf("\nModify arrival times? (1=Yes, 0=No): ");
        scanf("%d", &choice);

        if (choice == 1) {
            printf("Enter process ID (0-9): ");
            scanf("%d", &id);

            if (id < 0 || id >= N) {
                printf("Invalid process ID.\n");
                continue;
            }

            printf("Enter new arrival time: ");
            scanf("%d", &newArrival);

            if (newArrival < 0) {
                printf("Arrival time cannot be negative.\n");
                continue;
            }

            p[id].arrival = newArrival;
            printf("Arrival time of P%d updated.\n", id);
        } else {
            run = 0;
        }
    }

    printf("\nFCFS simulation completed.\n");
    return 0;
}