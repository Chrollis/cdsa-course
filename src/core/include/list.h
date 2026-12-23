#pragma once
#include <stdbool.h>

typedef struct ListNode {
    void* val;
    struct ListNode* next;
} ListNode;

typedef struct List {
    ListNode *head, *tail;
    int elem_size;
} List;

List list_create(int elem_size);
void list_destroy(List* self);
int list_size(const List* self);
bool list_empty(const List* self);

void list_push_back(List* self, const void* val);
void list_pop_back(List* self);