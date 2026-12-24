
#include <stdio.h>
#include <stdlib.h>

#define MAX_REQ 30
#define MAX_TRACK 199

typedef struct {
    int id;
    long arrival;
    int track;
    int served;
} Request;

Request req[MAX_REQ];
int count = 10;
long seekUnit = 2;

void displayRequests(void)
{
    int i;

    printf("\nID   Arrival   Track   Status\n");

    for (i = 0; i < count; i++) {
        printf("%-4d %-9ld %-7d %s\n",
               req[i].id,
               req[i].arrival,
               req[i].track,
               req[i].served ? "Served" : "Waiting");
    }
}

void modifyRequest(void)
{
    int id, track, i;
    long arrival;

    displayRequests();

    printf("\nRequest ID: ");
    if (scanf("%d", &id) != 1) return;

    for (i = 0; i < count; i++) {
        if (req[i].id == id) {
            printf("New arrival time: ");
            if (scanf("%ld", &arrival) != 1) return;

            printf("New requested track (0-199): ");
            if (scanf("%d", &track) != 1) return;

            if (arrival < 0 || track < 0 ||
                track > MAX_TRACK) {
                printf("Invalid values.\n");
                return;
            }

            req[i].arrival = arrival;
            req[i].track = track;
            req[i].served = 0;

            printf("Request updated successfully.\n");
            return;
        }
    }

    printf("Request not found.\n");
}

void addRequest(void)
{
    int track;
    long arrival;

    if (count >= MAX_REQ) {
        printf("Request queue is full.\n");
        return;
    }

    printf("Arrival time: ");
    if (scanf("%ld", &arrival) != 1) return;

    printf("Requested track (0-199): ");
    if (scanf("%d", &track) != 1) return;

    if (arrival < 0 || track < 0 ||
        track > MAX_TRACK) {
        printf("Invalid values.\n");
        return;
    }

    req[count].id = count + 1;
    req[count].arrival = arrival;
    req[count].track = track;
    req[count].served = 0;

    count++;

    printf("Request added successfully.\n");
}

void scanSchedule(void)
{
    int head, direction;
    int current, completed;
    int i, best, distance, bestDistance;
    int boundary, movement;
    long currentTime, totalSeek, totalMove;
    long arrivalAtTrack, earliestArrival;

    printf("\nInitial head position (0-199): ");
    if (scanf("%d", &head) != 1) return;

    if (head < 0 || head > MAX_TRACK) {
        printf("Invalid head position.\n");
        return;
    }

    printf("Direction (1=Up, 0=Down): ");
    if (scanf("%d", &direction) != 1) return;

    if (direction != 0 && direction != 1) {
        printf("Invalid direction.\n");
        return;
    }

    current = head;
    currentTime = 0;
    totalMove = 0;
    totalSeek = 0;
    completed = 0;

    for (i = 0; i < count; i++)
        req[i].served = 0;

    printf("\nSCAN SERVICE SEQUENCE\n");
    printf("Initial head: %d\n", head);
    printf("Initial direction: %s\n",
           direction ? "Up" : "Down");

    while (completed < count) {

        best = -1;
        bestDistance = 30000;

        /* Find the nearest eligible request
           in the current scanning direction. */

        for (i = 0; i < count; i++) {

            if (req[i].served)
                continue;

            if (direction == 1 &&
                req[i].track >= current) {

                distance = req[i].track - current;

                arrivalAtTrack =
                    currentTime + (long)distance * seekUnit;

                if (req[i].arrival <= arrivalAtTrack &&
                    distance < bestDistance) {
                    bestDistance = distance;
                    best = i;
                }
            }

            else if (direction == 0 &&
                     req[i].track <= current) {

                distance = current - req[i].track;

                arrivalAtTrack =
                    currentTime + (long)distance * seekUnit;

                if (req[i].arrival <= arrivalAtTrack &&
                    distance < bestDistance) {
                    bestDistance = distance;
                    best = i;
                }
            }
        }

        if (best != -1) {

            movement = abs(req[best].track - current);

            totalMove += movement;
            totalSeek += (long)movement * seekUnit;
            currentTime += (long)movement * seekUnit;

            current = req[best].track;
            req[best].served = 1;
            completed++;

            printf("Request %d: Track %d, Arrival %ld, "
                   "Completion time %ld\n",
                   req[best].id,
                   current,
                   req[best].arrival,
                   currentTime);
        }
        else {

            /* Move to the disk boundary. */

            boundary = direction ? MAX_TRACK : 0;

            if (current != boundary) {

                movement = abs(boundary - current);

                totalMove += movement;
                totalSeek += (long)movement * seekUnit;
                currentTime += (long)movement * seekUnit;

                current = boundary;

                printf("Reached boundary: Track %d\n",
                       current);
            }

            /* Reverse scanning direction. */

            direction = 1 - direction;

            printf("Direction reversed: %s\n",
                   direction ? "Up" : "Down");

            /* If no request is eligible after reversal,
               wait for the next pending request to arrive. */

            best = -1;
            earliestArrival = 2147483647L;

            for (i = 0; i < count; i++) {
                if (!req[i].served &&
                    req[i].arrival < earliestArrival) {
                    earliestArrival = req[i].arrival;
                    best = i;
                }
            }

            if (best != -1 &&
                earliestArrival > currentTime) {
                currentTime = earliestArrival;
            }
        }
    }

    printf("\nAll requests completed.\n");
    printf("Total head movement: %ld tracks\n", totalMove);
    printf("Seek time per track: %ld\n", seekUnit);
    printf("Total seek time: %ld time units\n", totalSeek);
    printf("Final completion time: %ld\n", currentTime);
}

int main(void)
{
    int choice, i;

    int initialTracks[10] = {
        55, 58, 39, 18, 90,
        160, 150, 38, 184, 75
    };

    for (i = 0; i < count; i++) {
        req[i].id = i + 1;
        req[i].arrival = 0;
        req[i].track = initialTracks[i];
        req[i].served = 0;
    }

    printf("SCAN DISK SCHEDULING SIMULATOR\n");
    printf("Disk tracks: 0-199\n");
    printf("Initial requests: 10\n");

    do {
        printf("\n1. Display requests\n");
        printf("2. Modify request\n");
        printf("3. Add request\n");
        printf("4. Set seek time per track\n");
        printf("5. Run SCAN scheduling\n");
        printf("0. Exit\n");
        printf("Choice: ");

        if (scanf("%d", &choice) != 1)
            break;

        switch (choice) {
        case 1:
            displayRequests();
            break;

        case 2:
            modifyRequest();
            break;

        case 3:
            addRequest();
            break;

        case 4:
            printf("Seek time per track: ");
            if (scanf("%ld", &seekUnit) != 1)
                break;

            if (seekUnit <= 0) {
                seekUnit = 2;
                printf("Invalid value. Reset to 2.\n");
            }
            break;

        case 5:
            scanSchedule();
            break;

        case 0:
            printf("Program terminated.\n");
            break;

        default:
            printf("Invalid choice.\n");
        }

    } while (choice != 0);

    return 0;
}
