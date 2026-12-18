
#include <stdio.h>

#define N 5
#define M 3

int Available[M] = {3, 3, 2};

int Max[N][M] = {
    {7, 5, 3},
    {3, 2, 2},
    {9, 0, 2},
    {2, 2, 2},
    {4, 3, 3}
};

int Allocation[N][M] = {
    {0, 1, 0},
    {2, 0, 0},
    {3, 0, 2},
    {2, 1, 1},
    {0, 0, 2}
};

int Need[N][M];

void calculate_need(void)
{
    int i, j;

    for (i = 0; i < N; i++)
        for (j = 0; j < M; j++)
            Need[i][j] = Max[i][j] - Allocation[i][j];
}

void show_state(void)
{
    int i;

    printf("\nAvailable: A=%d B=%d C=%d\n",
           Available[0], Available[1], Available[2]);

    printf("\nProcess  Allocation  Maximum  Need\n");

    for (i = 0; i < N; i++)
        printf("P%d       %d %d %d       %d %d %d    %d %d %d\n",
               i,
               Allocation[i][0], Allocation[i][1], Allocation[i][2],
               Max[i][0], Max[i][1], Max[i][2],
               Need[i][0], Need[i][1], Need[i][2]);
}

int safety_check(void)
{
    int Work[M], Finish[N], Sequence[N];
    int i, j, count, found;

    for (j = 0; j < M; j++)
        Work[j] = Available[j];

    for (i = 0; i < N; i++)
        Finish[i] = 0;

    count = 0;

    while (count < N)
    {
        found = 0;

        for (i = 0; i < N; i++)
        {
            if (!Finish[i])
            {
                for (j = 0; j < M; j++)
                    if (Need[i][j] > Work[j])
                        break;

                if (j == M)
                {
                    for (j = 0; j < M; j++)
                        Work[j] += Allocation[i][j];

                    Finish[i] = 1;
                    Sequence[count++] = i;
                    found = 1;
                }
            }
        }

        if (!found)
            break;
    }

    if (count == N)
    {
        printf("\nSystem is SAFE.\nSequence: ");

        for (i = 0; i < N; i++)
            printf("P%d%s", Sequence[i], i == N - 1 ? "\n" : " -> ");

        return 1;
    }

    printf("\nSystem is UNSAFE.\n");
    return 0;
}

void request_resources(void)
{
    int pid, rid, amount, safe;

    printf("\nEnter process ID (0-4): ");
    if (scanf("%d", &pid) != 1)
        return;

    printf("Resource ID (0=A, 1=B, 2=C): ");
    if (scanf("%d", &rid) != 1)
        return;

    printf("Enter requested amount: ");
    if (scanf("%d", &amount) != 1)
        return;

    if (pid < 0 || pid >= N || rid < 0 || rid >= M || amount <= 0)
    {
        printf("\nInvalid request parameters.\n");
        return;
    }

    if (amount > Need[pid][rid])
    {
        printf("\nRequest exceeds process Need. Request rejected.\n");
        return;
    }

    if (amount > Available[rid])
    {
        printf("\nInsufficient available resources. Process must wait.\n");
        return;
    }

    Available[rid] -= amount;
    Allocation[pid][rid] += amount;
    Need[pid][rid] -= amount;

    printf("\nChecking system safety...\n");
    safe = safety_check();

    if (safe)
        printf("Request GRANTED.\n");
    else
    {
        Available[rid] += amount;
        Allocation[pid][rid] -= amount;
        Need[pid][rid] += amount;
        printf("Request DENIED. Allocation rolled back.\n");
    }

    show_state();
}

int main(void)
{
    int choice;

    calculate_need();

    printf("BANKER'S ALGORITHM SIMULATION\n");
    show_state();

    do
    {
        printf("\n1. Display system state\n");
        printf("2. Make resource request\n");
        printf("3. Check system safety\n");
        printf("0. Exit\n");
        printf("Enter choice: ");

        if (scanf("%d", &choice) != 1)
            break;

        switch (choice)
        {
            case 1:
                show_state();
                break;
            case 2:
                request_resources();
                break;
            case 3:
                safety_check();
                break;
            case 0:
                printf("\nProgram terminated.\n");
                break;
            default:
                printf("\nInvalid choice.\n");
        }

    } while (choice != 0);

    return 0;
}
