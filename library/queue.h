#pragma once

#include "egos.h"
#include "malloc.h"

/* Note:
 * you should test your code thoroughly.
 * It will be extremely difficult to debug your user-level threading,
 * if there is a bug in your queue implementation.
 */

typedef struct node_t {
    struct node_t *next;
    void *item;
} node_t;

void node_init(node_t *node) {
    if (node == NULL) {
        FATAL("node_init: received null node_t ptr");
    }

    node->next = (void *)0;
    node->item = (void *)0;
}

typedef struct queue_t {
    int count;
    struct node_t *head;
    struct node_t *tail;
} queue_t;


/* initialize queue head and tail */
void queue_init(queue_t *q) {
    if (q == NULL) {
        FATAL("queue_init: received null queue_t ptr");
    }

    q->count = 0;
    q->head = (void *)0;
    q->tail = (void *)0;
}

/* add the "item" to the tail of the queue "q".
 * note: you should wrap the "item" in a "node_t"*/
void enqueue(queue_t *q, void *item) {
    if (q == NULL) {
        FATAL("enqueue: received null queue_t ptr");
    }

    struct node_t *node = malloc(sizeof(struct node_t));
    if (node == NULL) {
        FATAL("enqueue: failed to malloc node_t");
    }

    node_init(node);

    node->item = item;

    if (q->head == NULL) {
        q->head = node;
        q->tail = node;
    } else {
        q->tail->next = node;
        q->tail = q->tail->next;
    }

    q->count++;
}

/* remove and return the item at the front of the queue "q".
 * note: you should free memory allocated by enqueue.
 */
void *dequeue(queue_t *q) {
    if (q == NULL) {
        FATAL("dequeue: received null queue_t");
    }

    if (q->head == NULL) {
        return NULL;
    }

    node_t *top = q->head;
    void *item = top->item;

    q->head = top->next;

    if (q->head == NULL) {
        q->tail = NULL;
    }

    q->count--;

    free(top);

    return item;
}

/* [lab3-ex3]
 * the following functions can be useful for your MLFQ.
 */

// check if the "target" is in the queue "q"
int in_queue(queue_t *q, void *target) {
    /* TODO: your code here */
    return 0;
}

// try to remove the "target" from the queue "q",
// but the target may or may not be in the queue.
int try_rm_item(queue_t *q, void *target) {
    if (target == NULL) {
        FATAL("try_rm_item: provided NULL target");
    }

    if (q == NULL) {
        FATAL("try_rm_item: provided NULL queue pointer");
    }

    if (q->head == NULL) {
        return 0;
    }

    struct node_t *prev = NULL;
    struct node_t *cur = q->head;

    for (; cur != NULL && cur->item != target; prev = cur, cur = cur->next) continue;

    if (cur == NULL) {
        return 0;
    }

    if (prev == NULL) {
        q->head = q->head->next;
    } else {
        prev->next = cur->next;
    }

    if (cur == q->tail) {
        q->tail = prev;
    }

    q->count--;

    free(cur);

    return 1;
}

// remove the "target" from the queue "q",
// the target must be in the queue; otherwise, there is an error
void rm_item(queue_t *q, void *target) {
    /* TODO: your code here */
}

// print the queue with whatever information you think is useful
void dump_queue(queue_t *q, void (*consumer)(void *)) {
    if (q == NULL) {
        FATAL("dump_queue: provided NULL queue pointer");
    }

    if (consumer == NULL) {
        FATAL("dump_queue: provided NULL consumer pointer");
    }

    for (struct node_t *cur = q->head; cur != NULL; cur = cur->next) {
        (*consumer)(cur->item);
    }
}

/* [lab3-ex3]
 * the following functions can be useful for your MLFQ.
 */

// check if the "target" is in the queue "q"
int in_queue(queue_t *q, void *target) {
    /* TODO: your code here */
    return 0;
}

// try to remove the "target" from the queue "q",
// but the target may or may not in the queue.
int try_rm_item(queue_t *q, void *target) {
    /* TODO: your code here */
    return 0;
}

// remove the "target" from the queue "q",
// the target must be in the queue; otherwise, there is an error
void rm_item(queue_t *q, void *target) {
    /* TODO: your code here */
}

// print the queue with whatever information you think is useful
void dump_queue(queue_t *q) {
    /* TODO: your code here */
}
