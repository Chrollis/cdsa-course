#include "list.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static ListNode* list_node_create(const void* val, int elem_size) {
    assert(elem_size > 0);
    ListNode* node = (ListNode*)malloc(sizeof(ListNode));
    assert(node != NULL);
    node->next = NULL;

    node->val = calloc(1, elem_size);
    if (val != NULL) {
        assert(node->val != NULL);
        memcpy(node->val, val, elem_size);
    }
    return node;
}

static void list_node_destroy(ListNode* self) {
    if (self == NULL) return;
    free(self->val);
    list_node_destroy(self->next);
    free(self);
}

List list_create(int elem_size) {
    assert(elem_size > 0);
    List res = {0};
    res.head = res.tail = list_node_create(NULL, sizeof(int));
    res.elem_size = elem_size;
    return res;
}

void list_destroy(List* self) {
    assert(self != NULL);
    list_node_destroy(self->head);
    *self = (List){0};
}

int list_size(const List* self) {
    assert(self != NULL);
    return *(int*)self->head->val;
}

bool list_empty(const List* self) {
    assert(self != NULL);
    return self->head->next == NULL;
}

void list_push_back(List* self, const void* val) {
    assert(self != NULL && val != NULL);
    *(int*)self->head->val += 1;
    self->tail = self->tail->next = list_node_create(val, self->elem_size);
}

void list_pop_back(List* self) {
    assert(self != NULL && list_size(self) > 0);
    ListNode* prev = self->head;
    while (prev->next != self->tail) prev = prev->next;
    list_node_destroy(self->tail);
    prev->next = NULL;
    *(int*)self->head->val -= 1;
    self->tail = prev;
}