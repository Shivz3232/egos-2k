/*
 * (C) 2023, Cornell University
 * All rights reserved.
 */

/* Author: Robbert van Renesse
 * Description: queue and user-level threading
 * Students implement a queue and a threading package;
 * And then spawn multiple threads as either producer or consumer.
 *
 * Updated by CS6640 23fall and 26spring staff
 */

#include "app.h"
#include "queue.h"

/** These two functions are defined in app/user/thread.s **/
void ctx_start(void** old_sp, void* new_sp);
void ctx_switch(void** old_sp, void* new_sp);

/** Multi-threading functions **/
void thread_create();
void thread_yield();
void thread_exit();

#define THREAD_READY 0
#define THREAD_RUNNING 1
#define THREAD_TERMINATED 2

struct thread {
    int id;
    int status;
    void (*f)(void *);
    void *arg;
    void *sp;
    int pc;
    void *registers;

    unsigned int stack_size;
    void *stack_start;  // Higher memory address.
    void *stack_end;    // Lower memory address.
};

struct thread_main {
    int id;
    int status;
    int (*f)(int, void **);
    int arg1;
    void **arg2;
    void *sp;
    int pc;
    void *registers;
};

/** For use in tcb_main. **/
int main(int, void **);

/** Helper functions **/
void thread_queue_init(void);
void enqueue_thread(struct thread *);
struct thread *dequeue_thread(void);

void terminated_threads_queue_init(void);
void enqueue_terminated_thread(struct thread *);
struct thread *dequeue_terminated_thread(void);

// Queue
int thread_queue_size;
struct queue_t *thread_queue;

int terminated_threads_queue_size;
struct queue_t *terminated_threads_queue;

// TCB of the main thread.
// ID of the main thread will be 0.
struct thread_main *tcb_main;

// TCB of the currently running thread.
struct thread *tcb_current;

struct thread *tcb_init() {
    struct thread *tcb = malloc(sizeof(struct thread));
    if (tcb == NULL) {
        FATAL("tcb_init: Failed to malloc struct thread");
    }

    tcb->id = 0;
    tcb->status = THREAD_READY;
    tcb->f = NULL;
    tcb->arg = NULL;
    tcb->sp = NULL;
    tcb->pc = 0;
    tcb->registers = NULL;

    tcb->stack_size = 0;
    tcb->stack_start = NULL;
    tcb->stack_end = NULL;

    return tcb;
}

void tcb_destroy(struct thread *tcb) {
    if (tcb == NULL ) {
        FATAL("tcb_destroy: NULL tcb provided");
    }

    free(tcb->stack_end);

    free(tcb);
}

void tcb_main_init() {
    struct thread_main *tcb = malloc(sizeof(struct thread_main));
    if (tcb == NULL) {
        FATAL("tcb_main_init: Failed to malloc struct thread_main");
    }

    tcb->id = 0;
    tcb->status = THREAD_RUNNING;
    tcb->f = &main;

    // @TODO: Figure out a way to save the arguments of main
    tcb->arg1 = 0;
    tcb->arg2 = NULL;

    tcb->sp = NULL;
    tcb->pc = 0;
    tcb->registers = NULL;

    tcb_main = tcb;
}

void thread_init() {
    thread_queue_init();
    terminated_threads_queue_init();

    tcb_main_init();

    tcb_current = NULL;
}

void thread_create(void (*f)(void *), void *arg, unsigned int stack_size) {
    if (f == NULL) {
        INFO("thread_create: Received NULL function pointer!");
        exit(0);
    }

    if (stack_size == 0) {
        INFO("thread_create: Receved a stack size of 0!");
        exit(0);
    }

    struct thread *tcb_new = tcb_init();

    /*
    * Assign primary properties.
    */
    tcb_new->id = thread_queue_size + 1;
    tcb_new->f = f;
    tcb_new->arg = arg;

    void *tmp = malloc(stack_size);
    if (tmp == NULL) {
        INFO("thread_create: Failed to malloc stack size");
        exit(0);
    }

    tcb_new->sp = tmp + stack_size;

    /*
    * Assign debug properties.
    */
    tcb_new->stack_size = stack_size;
    tcb_new->stack_start = tcb_new->sp;
    tcb_new->stack_end = tmp;

    /*
    * Swap current thread with the new thread;
    */
    void **old_sp;
    if (tcb_current == NULL) { // When thread_create is invoked by the main thread;
        old_sp = &tcb_main->sp;
    }
    // When thread_create is invoked by another thread.
    // No test case exists, i.e., thread_create is always invoked by the main thread.
    else {
        old_sp = &tcb_current->sp;
        enqueue_thread(tcb_current);
    }
    tcb_current = tcb_new;

    ctx_start(old_sp, tcb_current->sp);
}

void ctx_entry(void) {
    if (tcb_current == NULL) {
        FATAL("ctx_entry: tcb_current is NULL!");
    }

    (*(tcb_current->f))(tcb_current->arg);

    struct thread* tcb_old = tcb_current;
    tcb_current = NULL;

    enqueue_terminated_thread(tcb_old);

    ctx_switch(&tcb_old->sp, tcb_main->sp);
}

void thread_yield() {
    if (tcb_current == NULL) {
        FATAL("thread_yield: thread_yield invoked by the main thread");
    }

    /* Step 1: Add current thread to the queue */
    enqueue_thread(tcb_current);

    /* Step 2: Choose new thread */
    struct thread *tcb_new = dequeue_thread();

    /* Step 3: Swap current thread with the new thread */
    struct thread *tcb_old = tcb_current;
    tcb_current = tcb_new;
    if (tcb_old->id == tcb_current->id) { // If there were no other threads
        return;
    } else {
        ctx_switch(&(tcb_old->sp), tcb_current->sp);
    }
}

void thread_exit() {
    struct thread* t;
    // int count = 0;
    while ((t = dequeue_thread()) != NULL) {
        // count++;
        tcb_destroy(t);
    }
    // printf("thread_exit: Destroyed %d queued threads\n", count);

    // count = 0;
    while ((t = dequeue_terminated_thread()) != NULL) {
        // count++;
        tcb_destroy(t);
    }
    // printf("thread_exit: Destroyed %d terminated threads\n", count);
}

void thread_queue_init() {
    thread_queue_size = 0;

    thread_queue = malloc(sizeof(struct queue_t));
    if (thread_queue == NULL) {
        FATAL("thread_queue_init: Failed to malloc struct queue_t");
    }

    queue_init(thread_queue);
}

void enqueue_thread(struct thread * tcb) {
    if (tcb == NULL) {
        FATAL("enqueue_thread: Received NULL tcb");
    }

    if (tcb->id == 0) {
        INFO("enqueue_thread: enqueuing main thread");
    }

    enqueue(thread_queue, tcb);
    thread_queue_size++;
}

struct thread *dequeue_thread() {
    if (thread_queue_size == 0) {
        return NULL;
    }

    struct thread *tcb = (struct thread *) dequeue(thread_queue);
    thread_queue_size--;

    return tcb;
}

void terminated_threads_queue_init() {
    terminated_threads_queue_size = 0;

    terminated_threads_queue = malloc(sizeof(struct queue_t));
    if (terminated_threads_queue == NULL) {
        FATAL("terminated_threads_queue_init: Failed to malloc struct queue_t");
    }

    queue_init(terminated_threads_queue);
}

void enqueue_terminated_thread(struct thread * tcb) {
    if (tcb == NULL) {
        FATAL("enqueue_terminated_thread: Received NULL tcb");
    }

    tcb->id = -1;

    enqueue(terminated_threads_queue, tcb);
    terminated_threads_queue_size++;
}

struct thread *dequeue_terminated_thread() {
    if (terminated_threads_queue_size == 0) {
        return NULL;
    }

    struct thread *tcb = (struct thread *) dequeue(terminated_threads_queue);
    terminated_threads_queue_size--;

    return tcb;
}

/* ===========================
 * test cases from ult_test.c
 * ===========================
 * */
void test_create();
void test_stack();
void test_exit();
void test_single_yield();
void test_pingpong_yield();
void test_producer_consumer();


int main(int args, void **argv) {

    if (args != 2) {
        printf("Usage: ult <test: a-f>\n");
        exit(1);
    }

    switch ( ((char**)argv)[1][0]) {
        /* test cases for [lab2-ex4]
         * These tests touch thread_init, thread_create, and ctx_entry.
         * You should run one test at a time.
         */
        case 'a':
            test_create();
            break;
        case 'b':
            test_stack();
            break;
        /* test case for [lab2-ex5]
         * These tests touch all functions.
         * You should run one test at a time.
         */
        case 'c':
            test_exit();
            break;
        case 'd':
            test_single_yield();
            break;
        case 'e':
            test_pingpong_yield();
            break;
        case 'f':
            test_producer_consumer();
            break;
        default:
            printf("test-%s is unknown. Choose from test-[a..f]\n", argv[1]);
    }

    return 0;
}
