#pragma once

#include "egos.h"
#include "malloc.h"

static uint parent();
static uint left();
static uint right();
static void swap();
static uint largest_or_smallest();

enum heap_type {
  MIN,
  MAX
};

typedef struct item_t {
  void *item;
  unsigned long key;
} item_t;

typedef struct heap_t {
  enum heap_type type;
  uint capacity;
  uint size;
  item_t **items;
} heap_t;

void heap_init(heap_t* h, enum heap_type type, uint capacity) {
  if (h == NULL) {
    FATAL("heap_init: received null heap_t ptr");
  }

  h->type = type;
  h->capacity = capacity;
  h->size = 0;
  h->items = malloc(sizeof(item_t *) * capacity);

  for (uint i = 0; i < capacity; i++) h->items[i] = NULL;
}

item_t *item_init(void *item, unsigned long key) {
  item_t *i = malloc(sizeof(item_t));

  i->item = item;
  i->key = key;

  return i;
}

void heap_insert(heap_t *h, void *item, unsigned long key) {
  if (h == NULL) {
    FATAL("heap_add: provided NULL heap_t ptr");
  }

  if (h->size == h->capacity) {
    FATAL("heap_add: heap is at capacity");
  }

  item_t *i = item_init(item, key);

  h->items[h->size++] = i;

  uint k = h->size - 1;
  while (k > 0) {
    uint p = parent(k);

    switch (h->type) {
      case MIN:
        if (h->items[p]->key > h->items[k]->key) {
          swap(h, p, k);
          k = p;
        } else k = 0;

        break;
      case MAX:
        if (h->items[p]->key < h->items[k]->key) {
          swap(h, p, k);
          k = p;
        } else k = 0;

        break;
    }
  }
}

void *heap_remove(heap_t *h) {
  if (h == NULL) {
    FATAL("heap_remove: provided NULL heap_t ptr");
  }

  if (h->size == 0) {
    FATAL("heap_remove: heap is empty");
  }

  void *item = h->items[0]->item;

  if (h->size == 1) {
    h->items[h->size--] = NULL;
    return item;
  }

  h->items[0] = h->items[h->size - 1];
  h->items[h->size - 1] = NULL;
  h->size--;

  uint i = 0;
  uint next = largest_or_smallest(h, i);
  while (next != i) {
    swap(h, i, next);
    i = next;
    next = largest_or_smallest(h, i);
  }

  return item;
}

void *heap_peek(heap_t *h) {
  if (h == NULL) {
    FATAL("heap_peak: provided NULL heap_t ptr");
  }

  if (h->size == 0) {
    FATAL("heap_peak: heap is empty");
  }

  return h->items[0]->item;
}

static uint parent(int i) {
  return i / 2;
}

static uint left(int i) {
  return i * 2;
}

static uint right(int i) {
  return i * 2 + 1;
}

static void swap(heap_t *h, uint i, uint j) {
  if (h == NULL) {
    FATAL("swap: provided NULL heap_t ptr");
  }

  if (i < 0 || i >= h->size || j < 0 || j >= h->size) {
    FATAL("swap: indices out of boundary");
  }

  item_t *tmp = h->items[i];
  h->items[i] = h->items[j];
  h->items[j] = tmp;
}

static uint largest_or_smallest(heap_t *h, uint i) {
  if (h == NULL) {
    FATAL("largest_or_smallest: provided NULL heap_t ptr");
  }

  uint result = i;

  uint l = left(i);
  if (l < h->size) {
    switch (h->type) {
      case MIN:
        if (h->items[l]->key < h->items[result]->key) {
          result = l;
        }
        break;
      case MAX:
        if (h->items[l]->key > h->items[result]->key) {
          result = l;
        }
        break;
    }
  }

  uint r = right(i);
  if (r < h->size) {
    switch (h->type) {
      case MIN:
        if (h->items[r]->key < h->items[result]->key) {
          result = r;
        }
        break;
      case MAX:
        if (h->items[r]->key > h->items[result]->key) {
          result = r;
        }
        break;
    }
  }

  return result;
}
