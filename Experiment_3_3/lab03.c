
/* Experiment 3.3: Simulation of P (wait) and V (signal) operations.
 * ANSI C (C89) implementation for DOSBox + Open Watcom.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define SEM_COUNT 5
#define PROCESS_COUNT 20
#define INPUT_SIZE 128
#define NO_OWNER (-1)

typedef struct {
    char name[3];
    int count;
    int owner;
    int waiting[PROCESS_COUNT];
    int wait_count;
} Semaphore;

typedef struct {
    Semaphore sem[SEM_COUNT];
    int blocked_on[PROCESS_COUNT];
} Simulator;

static void init(Simulator *sim) {
    int i;
    memset(sim, 0, sizeof(*sim));

    for (i = 0; i < SEM_COUNT; ++i) {
        sprintf(sim->sem[i].name, "s%d", i);
        sim->sem[i].count = 1;
        sim->sem[i].owner = NO_OWNER;
    }

    for (i = 0; i < PROCESS_COUNT; ++i)
        sim->blocked_on[i] = -1;
}

static int semaphore_index(const char *name) {
    int i;

    for (i = 0; i < SEM_COUNT; ++i) {
        char expected[3];
        sprintf(expected, "s%d", i);
        if (strcmp(name, expected) == 0)
            return i;
    }

    return -1;
}

static int wait_operation(Simulator *sim, const char *name,
                          int pid, FILE *out) {
    int index = semaphore_index(name);
    Semaphore *sem;

    if (index < 0) {
        fprintf(out, "ERROR: Unknown semaphore '%s'. Use s0..s4.\n", name);
        return 0;
    }

    if (pid < 0 || pid >= PROCESS_COUNT) {
        fprintf(out, "ERROR: PID must be between 0 and 19.\n");
        return 0;
    }

    if (sim->blocked_on[pid] >= 0) {
        fprintf(out,
                "ERROR: P%d is blocked on s%d and cannot issue another operation.\n",
                pid, sim->blocked_on[pid]);
        return 0;
    }

    sem = &sim->sem[index];

    if (sem->owner == pid) {
        fprintf(out, "ERROR: P%d already holds %s.\n", pid, name);
        return 0;
    }

    --sem->count;

    if (sem->count >= 0) {
        sem->owner = pid;
        fprintf(out, "ACQUIRED: P%d holds %s (count=%d).\n",
                pid, name, sem->count);
    } else {
        sem->waiting[sem->wait_count++] = pid;
        sim->blocked_on[pid] = index;
        fprintf(out, "BLOCKED: P%d waits on %s (count=%d).\n",
                pid, name, sem->count);
    }

    return 1;
}

static int signal_operation(Simulator *sim, const char *name, FILE *out) {
    int index = semaphore_index(name);
    Semaphore *sem;
    int previous_owner;

    if (index < 0) {
        fprintf(out, "ERROR: Unknown semaphore '%s'. Use s0..s4.\n", name);
        return 0;
    }

    sem = &sim->sem[index];

    if (sem->owner == NO_OWNER) {
        fprintf(out, "ERROR: %s is free. No resource to release.\n", name);
        return 0;
    }

    previous_owner = sem->owner;
    ++sem->count;

    if (sem->count <= 0) {
        int next = sem->waiting[0];
        int i;

        for (i = 1; i < sem->wait_count; ++i)
            sem->waiting[i - 1] = sem->waiting[i];

        --sem->wait_count;
        sim->blocked_on[next] = -1;
        sem->owner = next;

        fprintf(out,
                "RELEASED: P%d signals %s; WOKEN: P%d now holds it (count=%d).\n",
                previous_owner, name, next, sem->count);
    } else {
        sem->owner = NO_OWNER;
        fprintf(out, "RELEASED: P%d signals %s; now free (count=%d).\n",
                previous_owner, name, sem->count);
    }

    return 1;
}

static void showdetail(const Simulator *sim, FILE *out) {
    int i, j;

    fprintf(out, "\n=== SEMAPHORE STATES ===\n");

    for (i = 0; i < SEM_COUNT; ++i) {
        const Semaphore *s = &sim->sem[i];

        fprintf(out, "%s | count=%d | owner=", s->name, s->count);

        if (s->owner == NO_OWNER)
            fprintf(out, "none");
        else
            fprintf(out, "P%d", s->owner);

        fprintf(out, " | waiting=[");

        for (j = 0; j < s->wait_count; ++j)
            fprintf(out, "%sP%d", j ? ", " : "", s->waiting[j]);

        fprintf(out, "]\n");
    }

    fprintf(out, "========================\n\n");
}

static int invariant_ok(const Simulator *sim) {
    int seen[PROCESS_COUNT] = {0};
    int i, j;

    for (i = 0; i < SEM_COUNT; ++i) {
        const Semaphore *s = &sim->sem[i];
        int expected = (s->owner == NO_OWNER ? 1 : 0) - s->wait_count;

        if (s->count != expected ||
            s->wait_count < 0 ||
            s->wait_count >= PROCESS_COUNT)
            return 0;

        if ((s->owner == NO_OWNER) != (s->count == 1))
            return 0;

        if (s->owner != NO_OWNER &&
            (s->owner < 0 || s->owner >= PROCESS_COUNT))
            return 0;

        for (j = 0; j < s->wait_count; ++j) {
            int p = s->waiting[j];

            if (p < 0 || p >= PROCESS_COUNT ||
                sim->blocked_on[p] != i || ++seen[p] != 1)
                return 0;
        }
    }

    for (i = 0; i < PROCESS_COUNT; ++i) {
        if ((sim->blocked_on[i] >= 0) != (seen[i] == 1))
            return 0;
    }

    return 1;
}

static void help(void) {
    puts("\nExperiment 3.3: P/V semaphore simulation (ANSI C / DOS)");
    puts("Five semaphores s0..s4, each initially 1; processes P0..P19.");
    puts("Commands:");
    puts("  wait(s1,2)    P operation: P2 requests semaphore s1");
    puts("  signal(s1)    V operation: release s1");
    puts("  showdetail    Display semaphore values and waiting queues");
    puts("  help          Display these instructions");
    puts("  exit          Quit the simulator");
    puts("Note: signal(s1) releases its current owner (manual syntax has no PID).");
    puts("This simulates process states; it does not create actual OS processes.\n");
}

static char *trim(char *line) {
    char *end;

    while (isspace((unsigned char)*line))
        ++line;

    if (!*line)
        return line;

    end = line + strlen(line) - 1;

    while (end > line && isspace((unsigned char)*end))
        --end;

    end[1] = '\0';
    return line;
}

static void skip_spaces(const char **cursor) {
    while (isspace((unsigned char)**cursor))
        ++(*cursor);
}

static int parse_semaphore(const char **cursor, char *name) {
    const char *p = *cursor;

    if (*p != 's' || p[1] < '0' || p[1] > '9')
        return 0;

    name[0] = *p++;
    name[1] = *p++;
    name[2] = '\0';
    *cursor = p;

    return 1;
}

static int parse_wait(const char *line, char *name, int *pid) {
    const char *p = line;
    char *end;
    long value;

    if (strncmp(p, "wait", 4) != 0)
        return 0;

    p += 4;
    skip_spaces(&p);

    if (*p++ != '(')
        return 0;

    skip_spaces(&p);

    if (!parse_semaphore(&p, name))
        return 0;

    skip_spaces(&p);

    if (*p++ != ',')
        return 0;

    skip_spaces(&p);

    if (!isdigit((unsigned char)*p))
        return 0;

    value = strtol(p, &end, 10);

    if (value > 32767L)
        return 0;

    p = end;
    skip_spaces(&p);

    if (*p++ != ')')
        return 0;

    skip_spaces(&p);

    if (*p != '\0')
        return 0;

    *pid = (int)value;
    return 1;
}

static int parse_signal(const char *line, char *name) {
    const char *p = line;

    if (strncmp(p, "signal", 6) != 0)
        return 0;

    p += 6;
    skip_spaces(&p);

    if (*p++ != '(')
        return 0;

    skip_spaces(&p);

    if (!parse_semaphore(&p, name))
        return 0;

    skip_spaces(&p);

    if (*p++ != ')')
        return 0;

    skip_spaces(&p);
    return *p == '\0';
}

static int check(int condition, const char *label) {
    printf("%s %s\n", condition ? "PASS" : "FAIL", label);
    return condition;
}

static int selftest(void) {
    Simulator sim;
    FILE *log = stdout;
    int ok = 1;

    init(&sim);

#define TEST(condition, label) \
    do { if (!check((condition), (label))) ok = 0; } while (0)

    TEST(invariant_ok(&sim), "initial state");
    TEST(wait_operation(&sim, "s1", 2, log) &&
         sim.sem[1].owner == 2 && invariant_ok(&sim), "P2 acquires s1");
    TEST(wait_operation(&sim, "s1", 3, log) &&
         sim.sem[1].count == -1 && invariant_ok(&sim), "P3 blocks on s1");
    TEST(wait_operation(&sim, "s1", 4, log) &&
         sim.sem[1].count == -2 && invariant_ok(&sim), "P4 blocks on s1");
    TEST(signal_operation(&sim, "s1", log) &&
         sim.sem[1].owner == 3 && invariant_ok(&sim), "signal wakes P3 (FIFO)");
    TEST(signal_operation(&sim, "s1", log) &&
         sim.sem[1].owner == 4 && invariant_ok(&sim), "signal wakes P4 (FIFO)");
    TEST(signal_operation(&sim, "s1", log) &&
         sim.sem[1].count == 1 && invariant_ok(&sim), "signal frees s1");
    TEST(!signal_operation(&sim, "s1", log) &&
         invariant_ok(&sim), "reject signaling free semaphore");
    TEST(!wait_operation(&sim, "s5", 3, log) &&
         invariant_ok(&sim), "reject unknown semaphore");
    TEST(!wait_operation(&sim, "s0", 20, log) &&
         invariant_ok(&sim), "reject invalid PID");
    TEST(wait_operation(&sim, "s0", 1, log) &&
         invariant_ok(&sim), "P1 acquires s0");
    TEST(!wait_operation(&sim, "s0", 1, log) &&
         invariant_ok(&sim), "reject duplicate acquire");
    TEST(wait_operation(&sim, "s0", 2, log) &&
         invariant_ok(&sim), "P2 blocked on s0");
    TEST(!wait_operation(&sim, "s2", 2, log) &&
         invariant_ok(&sim), "blocked process cannot acquire another");
    TEST(signal_operation(&sim, "s0", log) &&
         sim.sem[0].owner == 2 && invariant_ok(&sim), "wake blocked P2");
    TEST(wait_operation(&sim, "s2", 2, log) &&
         invariant_ok(&sim), "awakened P2 can acquire another");

#undef TEST

    puts("\nFinal self-test state:");
    showdetail(&sim, stdout);
    puts(ok ? "ALL TESTS PASSED" : "SELF-TEST FAILED");

    return ok ? 0 : 1;
}

int main(int argc, char **argv) {
    Simulator sim;
    char input[INPUT_SIZE];

    if (argc == 2 && strcmp(argv[1], "--selftest") == 0)
        return selftest();

    if (argc != 1) {
        fprintf(stderr, "Usage: %s [--selftest]\n", argv[0]);
        return 1;
    }

    init(&sim);
    help();

    while (1) {
        char *command;
        char name[3] = {0};
        int pid;

        printf("cmd: ");
        fflush(stdout);

        if (!fgets(input, sizeof(input), stdin))
            break;

        if (!strchr(input, '\n') && !feof(stdin)) {
            int ch;

            while ((ch = getchar()) != '\n' && ch != EOF) {}

            puts("ERROR: Input line is too long.");
            continue;
        }

        command = trim(input);

        if (!*command)
            continue;

        if (strcmp(command, "exit") == 0)
            break;

        if (strcmp(command, "help") == 0) {
            help();
            continue;
        }

        if (strcmp(command, "showdetail") == 0) {
            showdetail(&sim, stdout);
            continue;
        }

        if (parse_wait(command, name, &pid)) {
            (void)wait_operation(&sim, name, pid, stdout);
        } else if (parse_signal(command, name)) {
            (void)signal_operation(&sim, name, stdout);
        } else {
            puts("ERROR: Invalid command. Type help for syntax.");
        }
    }

    puts("Simulator closed.");
    return 0;
}
