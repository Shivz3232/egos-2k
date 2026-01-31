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
    node->next = (void *)0;
    node->item = (void *)0;
}

typedef struct queue_t {
    struct node_t *head;
    struct node_t *tail;
} queue_t;


/* initialize queue head and tail */
void queue_init(queue_t *q) {
    q->head = (void *)0;
    q->tail = (void *)0;
}

/* add the "item" to the tail of the queue "q".
 * note: you should wrap the "item" in a "node_t"*/
void enqueue(queue_t *q, void *item) {
    struct node_t *node = malloc(sizeof(struct node_t));
    node_init(node);

    node->item = item;

    if (q->head == NULL) {
        q->head = node;
        q->tail = node;
    } else {
        q->tail->next = node;
        q->tail = q->tail->next;
    }
}

/* remove and return the item at the front of the queue "q".
 * note: you should free memory allocated by enqueue.
 */
void *dequeue(queue_t *q) {
    if (q->head == NULL) {
        return NULL;
    }

    struct node_t *top = q->head;

    if (q->head->next == NULL) {
        queue_init(q);
    } else {
        q->head = q->head->next;
    }

    void *item = top->item;

    free(top);

    return item;
}
