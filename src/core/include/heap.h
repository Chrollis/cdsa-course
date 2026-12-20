#pragma once
#include <stdbool.h>
#include <stdint.h>

// lhs and rhs point to element slots inside the heap. Returns true when lhs
// has higher priority than rhs and should be popped first. The ordering must
// be strict: compare(x, x) is false, and compare(a, b) and compare(b, a)
// cannot both be true. Equal-priority elements need an explicit tie-breaker
// when their relative order matters.
typedef bool (*HeapCompare)(const void* lhs, const void* rhs);

// Array-backed binary heap whose root is the highest-priority element.
// The heap owns data and stores shallow copies of elem_size-byte elements;
// pointees stored inside elements remain owned by the caller. Copying the
// struct aliases the buffer, so only the original may be destroyed.
typedef struct Heap {
    uint8_t* data;
    int size;
    int capacity;
    int elem_size;
    HeapCompare compare;
} Heap;  // 0-indexed

// Returns an empty heap; storage is allocated lazily by push or reserve.
Heap heap_create(int elem_size, HeapCompare compare);

// Frees the owned buffer and resets the struct. Does not free pointees.
void heap_destroy(Heap* self);

// Ensures capacity for at least n elements without changing the size.
void heap_reserve(Heap* self, int n);

// Copies val into the heap and restores heap order.
// val must not point into the heap's current storage.
void heap_push(Heap* self, const void* val);

// Copies the highest-priority element into out and removes it.
// Requires a non-empty heap; out must not point into the heap's storage.
void heap_pop(Heap* self, void* out);

// Returns the highest-priority element. The pointer remains valid until the
// heap is modified.
const void* heap_peek(const Heap* self);

bool heap_empty(const Heap* self);

// Resets the size to zero while keeping the allocated capacity.
void heap_clear(Heap* self);
