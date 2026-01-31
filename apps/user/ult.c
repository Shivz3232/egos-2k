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

struct thread {
    void (*f)(void *);
    void *arg;
    void *sp;           // Higher memory address
    void *stack_end;    // Lower memory address
};

/** For use in tcb_main. **/
int main(int, void **);

/** Helper functions **/
void thread_queue_init(void);
void enqueue_thread(struct thread *);
struct thread *dequeue_thread(void);

// Queue
int thread_queue_size;
struct queue_t *thread_queue;

// TCB of the currently running thread.
struct thread *tcb_current;

// TCB of the thread to be cleaned up
struct thread *thread_to_cleanup = NULL;

struct thread *tcb_init() {
    struct thread *tcb = malloc(sizeof(struct thread));
    if (tcb == NULL) {
        FATAL("tcb_init: Failed to malloc struct thread");
    }

    tcb->f = NULL;
    tcb->arg = NULL;
    tcb->sp = NULL;
    tcb->stack_end = NULL;

    return tcb;
}

void tcb_destroy(struct thread *tcb) {
    if (tcb == NULL) {
        FATAL("tcb_destroy: NULL tcb provided");
    }

    free(tcb->stack_end);

    free(tcb);
}

void thread_init() {
    thread_queue_init();

    tcb_current = tcb_init();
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
    tcb_new->f = f;
    tcb_new->arg = arg;

    void *tmp = malloc(stack_size);
    if (tmp == NULL) {
        INFO("thread_create: Failed to malloc stack size");
        exit(0);
    }

    tcb_new->sp = tmp + stack_size;
    tcb_new->stack_end = tmp;

    struct thread *tcb_old = tcb_current;

    enqueue_thread(tcb_old);
    tcb_current = tcb_new;

    ctx_start(&(tcb_old->sp), tcb_current->sp);
}

void ctx_entry(void) {
    (*(tcb_current->f))(tcb_current->arg);

    thread_exit();
}

void thread_yield() {
    if (thread_queue_size == 0) {
        return;
    }

    struct thread *old = tcb_current;
    struct thread *next = dequeue_thread();

    enqueue_thread(old);
    tcb_current = next;

    ctx_switch(&old->sp, next->sp);
}

void thread_exit() {
    if (thread_to_cleanup != NULL) {
        tcb_destroy(thread_to_cleanup);
        thread_to_cleanup = NULL;
    }

    struct thread *exiting = tcb_current;

    struct thread *next = dequeue_thread();

    if (next == NULL) {
        exit(0);
    }

    thread_to_cleanup = exiting;

    tcb_current = next;

    ctx_switch(&exiting->sp, next->sp);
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
