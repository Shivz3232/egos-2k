#include "process.h"
#include <string.h>
#include "queue.h"

#define USER_PID_START 5

static struct process* currently_running;

static int priorities = 3;
enum process_priority {
    HIGH,
    MEDIUM,
    LOW
};

static struct queue_t **queues;

// Helper Functions
static void enqueue_process(int, enum process_priority);
static void rm_process(int pid);

// Debug functions
static void display_queues();
static void display_pid(void *);

/* [lab3-ex3]
 * initialize MLFQ data structures */
static void mlfq_init() {
    queues = malloc(sizeof(struct queue_t*) * 3);

    for (int i = 0; i < priorities; i++) {
        queues[i] = malloc(sizeof(struct queue_t));
        queue_init(queues[i]);
    }
}


/* [lab3-ex3]
 * Implement the MLFQ scheduler.
 *
 * Requirements:
 *   - Return the pid of the next runnable process.
 *   - If no other process is runnable and the current process is in
 *     PROC_RUNNING, allow the current process to continue running.
 *   - If no process is runnable, return 0.
 *   - Always place system processes (pid < USER_PID_START) in the
 *     highest-priority queue.
 *   - Do not enqueue processes of state PROC_UNUSED.
 *
 * Hints:
 *   - Check the process state before selecting it to run; a dequeued
 *     process may no longer be runnable (e.g., it may be waiting).
 *   - Maintain the following invariants for a robust MLFQ implementation:
 *       -- The currently running process is not present in any queue.
 *       -- All processes except the currently running one appear in exactly one queue.
 *       -- No pid appears in more than one queue.
 *   - Use pid2idx() and idx2pid() to translate between PID and index in
 *     `proc_set` for code robustness.
 */
int mlfq() {
    int currently_running_queue = -1;

    for (int i = 0; i < priorities; i++) {
        for (int j = 0; j < queues[i]->count; j++) {
            struct process *p = dequeue(queues[i]);

            // Skip the currently running process
            if (currently_running != NULL && currently_running->pid == p->pid) {
                enqueue(queues[i], p);
                currently_running_queue = i;
                continue;
            }

            if (p->status == PROC_READY || p->status == PROC_RUNNABLE) {
                currently_running = p;
                return p->pid;
            }

            enqueue(queues[i], p);
        }
    }

    if (currently_running->status == PROC_RUNNING || currently_running->status == PROC_RUNNABLE) {
        // If returning currently running, remove it from the queue
        if (currently_running_queue != -1) {
            if (try_rm_item(queues[currently_running_queue], currently_running) != 1) {
                INFO("mlfq: warning, failed to remove currently running from queue");
            }
        }

        return currently_running->pid;
    }

    return 0;
}

/* [lab3-ex3]
 * TODO: Update the MLFQ-related information for pid. */
void mlfq_update(int pid, enum state_transition tran, int time_units) {
    // initalize MLFQ; first called by proc_sys before schedule()
    static int initialized = 0;
    if (!initialized) {
        mlfq_init();
        currently_running = &proc_set[pid2idx(pid)];
        initialized++;
        return;
    }

    /* TODO: your code here */
    if (tran == PROC_ON_ARRIVE) {
        enqueue_process(pid, HIGH);
    } else if (tran == PROC_ON_STOP) {
        if (pid == currently_running->pid) {
            FATAL("mlfq_update: PROC_ON_STOP for currenlty running process");
        }

        rm_process(pid);
        return;
    } else if (tran == PROC_ON_SCHED_IN) {
        return;
    } else if (tran == PROC_ON_SCHED_OUT) {
        if (currently_running != NULL && currently_running->pid != pid) {
            FATAL("mlfq_update: cannot schedule out process (%d) other than the currently running (%d)", currently_running->pid);
        }

        if (pid < USER_PID_START) {
            enqueue_process(pid, HIGH);
        } else if (time_units < 1) {
            enqueue_process(pid, HIGH);
        } else if (time_units < 2) {
            enqueue_process(pid, MEDIUM);
        } else {
            enqueue_process(pid, LOW);
        }
    } else {
        FATAL("mlfq_update: Received unhandled state transition");
    }
}

static void enqueue_process(int pid, enum process_priority priority) {
    struct process *p = &proc_set[pid2idx(pid)];

    if (p->status == PROC_UNUSED) {
        INFO("enqueue_process: warning: enqueuing process in status PROC_UNUSED");
    }

    enqueue(queues[priority], p);
}

static void rm_process(int pid) {
    int idx = pid2idx(pid);

    for (int i = 0; i < priorities; i++) {
        if (try_rm_item(queues[i], &proc_set[idx]) == 1) break;
    }
}

static void display_queues() {
    for (int i = 0; i < priorities; i++) {
        printf("[");
        dump_queue(queues[i], &display_pid);
        printf("] size: %d\n", queues[i]->count);
    }
    printf("\n");
}

static void display_pid(void *item) {
    printf("%d, ", ((struct process*)item)->pid);
}
