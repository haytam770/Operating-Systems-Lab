/* Experiment 3.2 - Simulation of Process Termination
 * Based on the teacher's Appendix A - Experiment 1 source code.
 * ANSI C (C89), compatible with Open Watcom DOS compiler.
 * This is a simulation: no real OS processes are created.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUT_SIZE 128

typedef struct {
    int pid;
    int ppid;
    int priority;
    char state[8];
} PCB;

typedef struct Process {
    PCB pcb;
    struct Process *child;
    struct Process *sibling;
    struct Process *next;
} Process;

static Process *root = NULL;
static Process *head = NULL;
static Process *tail = NULL;
static int total = 0;
static int scheduling_needed = 0;

static Process *find_process(int pid)
{
    Process *p;
    for (p = head; p != NULL; p = p->next) {
        if (p->pcb.pid == pid) return p;
    }
    return NULL;
}

static Process *new_process(int pid, int ppid, int priority)
{
    Process *p;

    p = (Process *)malloc(sizeof(Process));
    if (p == NULL) return NULL;

    p->pcb.pid = pid;
    p->pcb.ppid = ppid;
    p->pcb.priority = priority;
    strcpy(p->pcb.state, "READY");
    p->child = NULL;
    p->sibling = NULL;
    p->next = NULL;
    return p;
}

static void append_to_list(Process *p)
{
    if (tail == NULL) head = p;
    else tail->next = p;
    tail = p;
    ++total;
}

static int createpc(int pid, int ppid, int priority)
{
    Process *parent;
    Process *child;
    Process *last;

    if (pid <= 0 || ppid < 0 || priority < 0) {
        puts("Error: invalid PID, parent PID, or priority.");
        return -1;
    }

    if (find_process(pid) != NULL) {
        puts("Error: PID already exists.");
        return -1;
    }

    parent = find_process(ppid);
    if (parent == NULL) {
        puts("Error: parent PID does not exist.");
        return -1;
    }

    child = new_process(pid, ppid, priority);
    if (child == NULL) {
        puts("Error: cannot allocate a PCB.");
        return -1;
    }

    if (parent->child == NULL) {
        parent->child = child;
    } else {
        last = parent->child;
        while (last->sibling != NULL) last = last->sibling;
        last->sibling = child;
    }

    append_to_list(child);
    printf("Created PID=%d, PPID=%d, priority=%d\n",
           pid, ppid, priority);
    return 0;
}

/* Remove a process PCB from the global process list. */
static void remove_from_list(Process *p)
{
    Process *current;
    Process *previous;

    previous = NULL;
    current = head;

    while (current != NULL && current != p) {
        previous = current;
        current = current->next;
    }

    if (current == NULL) return;

    if (previous == NULL) head = current->next;
    else previous->next = current->next;

    if (tail == current) tail = previous;

    --total;
}

/* Terminate a process and all its descendants recursively. */
static void terminate_subtree(Process *p)
{
    Process *child;
    Process *next_child;

    child = p->child;

    while (child != NULL) {
        next_child = child->sibling;
        terminate_subtree(child);
        child = next_child;
    }

    if (strcmp(p->pcb.state, "RUNNING") == 0) {
        scheduling_needed = 1;
    }

    printf("Terminating PID=%d\n", p->pcb.pid);

    remove_from_list(p);
    free(p);
}

/* Detach the selected process before terminating its subtree. */
static int terminatepc(int pid)
{
    Process *target;
    Process *parent;
    Process *previous;

    if (pid == 0) {
        puts("Error: the root process cannot be terminated.");
        return -1;
    }

    target = find_process(pid);
    if (target == NULL) {
        puts("Error: process does not exist.");
        return -1;
    }

    parent = find_process(target->pcb.ppid);
    if (parent == NULL) {
        puts("Error: parent process not found.");
        return -1;
    }

    previous = NULL;
    target = parent->child;

    while (target != NULL && target->pcb.pid != pid) {
        previous = target;
        target = target->sibling;
    }

    if (target == NULL) {
        puts("Error: process is not linked in the tree.");
        return -1;
    }

    /* Detach the subtree from the main process tree first. */
    if (previous == NULL) {
        parent->child = target->sibling;
    } else {
        previous->sibling = target->sibling;
    }

    target->sibling = NULL;

    printf("\nStarting cascade termination for PID=%d\n", pid);
    terminate_subtree(target);

    puts("Termination completed.");

    if (scheduling_needed) {
        puts("Scheduling is required.");
        scheduling_needed = 0;
    }

    printf("Remaining processes: %d\n", total);
    return 0;
}

static int show_subtree(const Process *p, int depth)
{
    const Process *c;
    int i;
    int levels;
    int child_levels;

    for (i = 0; i < depth; ++i) printf("  ");

    printf("PID %d (PPID=%d, priority=%d)\n",
           p->pcb.pid, p->pcb.ppid, p->pcb.priority);

    levels = depth + 1;

    for (c = p->child; c != NULL; c = c->sibling) {
        child_levels = show_subtree(c, depth + 1);
        if (child_levels > levels) levels = child_levels;
    }

    return levels;
}

static void showtree(void)
{
    int levels;

    puts("\nPROCESS TREE");

    if (root == NULL) {
        puts("No process tree.");
        return;
    }

    levels = show_subtree(root, 0);
    printf("Tree levels (root is level 1): %d\n", levels);
}

static void showdetail(void)
{
    Process *p;
    Process *c;

    puts("\nPID  PPID  PRIO  STATE   CHILDREN");
    puts("-----------------------------------------");

    for (p = head; p != NULL; p = p->next) {
        printf("%-4d %-5d %-5d %-7s ",
               p->pcb.pid, p->pcb.ppid,
               p->pcb.priority, p->pcb.state);

        if (p->child == NULL) printf("(none)");

        for (c = p->child; c != NULL; c = c->sibling) {
            printf("%d ", c->pcb.pid);
        }

        putchar('\n');
    }

    printf("Total processes: %d\n", total);
}

static void showhelp(void)
{
    puts("\nCommands:");
    puts("  showtree       - display the process tree");
    puts("  showdetail     - display process information");
    puts("  terminate(pid) - terminate a process and descendants");
    puts("  createpc(pid,ppid,priority) - create a process");
    puts("  help           - show commands");
    puts("  exit           - quit");
}

static void initialize_processes(void)
{
    int pids[20] = {
        1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
        11, 12, 13, 14, 15, 16, 17, 18, 19, 20
    };

    int parents[20] = {
        0, 1, 1, 2, 2, 3, 4, 4, 5, 6,
        7, 8, 9, 10, 11, 12, 13, 14, 15, 16
    };

    int i;

    for (i = 0; i < 20; ++i) {
        createpc(pids[i], parents[i], 1);
    }
}

int main(void)
{
    char line[INPUT_SIZE];
    int pid;
    int ppid;
    int priority;
    int scanned;
    int used;
    Process *p;
    Process *next;

    root = new_process(0, -1, 0);

    if (root == NULL) {
        puts("Error: cannot create root PCB.");
        return 1;
    }

    append_to_list(root);
    initialize_processes();

    puts("\nExperiment 3.2 - Simulation of Process Termination");
    puts("Initial process tree contains 21 processes.");
    showhelp();

    for (;;) {
        printf("\ncmd> ");

        if (fgets(line, sizeof(line), stdin) == NULL) break;

        line[strcspn(line, "\r\n")] = '\0';

        if (strcmp(line, "exit") == 0) {
            break;
        } else if (strcmp(line, "showtree") == 0) {
            showtree();
        } else if (strcmp(line, "showdetail") == 0) {
            showdetail();
        } else if (strcmp(line, "help") == 0) {
            showhelp();
        } else if (strncmp(line, "terminate(", 10) == 0) {
            used = 0;
            scanned = sscanf(line, "terminate(%d) %n", &pid, &used);

            if (scanned == 1 && used > 0 && line[used] == '\0') {
                terminatepc(pid);
            } else {
                puts("Usage: terminate(pid)");
            }
        } else if (strncmp(line, "createpc(", 8) == 0) {
            used = 0;
            scanned = sscanf(line, "createpc(%d,%d,%d) %n",
                             &pid, &ppid, &priority, &used);

            if (scanned == 3 && used > 0 && line[used] == '\0') {
                createpc(pid, ppid, priority);
            } else {
                puts("Usage: createpc(pid,ppid,priority)");
            }
        } else if (line[0] != '\0') {
            puts("Unknown command. Type help.");
        }
    }

    p = head;

    while (p != NULL) {
        next = p->next;
        free(p);
        p = next;
    }

    puts("Simulation finished.");
    return 0;
}
