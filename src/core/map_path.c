#include "map_path.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include "heap.h"

typedef struct AStarNode {
    int id;
    double g, f;
} AStarNode;

bool astar_node_compare(const void* a, const void* b) {
    const AStarNode *m = a, *n = b;
    if (m->f < n->f) return true;
    if (m->f == n->f && m->g > n->g) return true;
    return false;
}

double astar_node_heuristic(Point from, Point to) {
    const double dx = from.x - to.x;
    const double dy = from.y - to.y;
    return sqrt(dx * dx + dy * dy);
}

bool map_path_find(const Map* map, int from_index, int to_index, Vector* out) {
    assert(map != NULL && from_index >= 0 && to_index >= 0 && out != NULL);
    int n = map->places.size;
    if (from_index >= n || to_index >= n) {
        return false;
    }

    const Place* target = map_get_place_const(map, to_index);
    const Place* curr_place = map_get_place_const(map, from_index);

    Heap open = heap_create(sizeof(AStarNode), astar_node_compare);
    double* g = malloc(sizeof(double) * n);
    for (int i = 0; i < n; ++i) g[i] = INFINITY;
    int* pa = malloc(sizeof(int) * n);
    for (int i = 0; i < n; ++i) pa[i] = -1;
    bool* closed = calloc(n, sizeof(bool));

    AStarNode node = {
        from_index,
        0.0,
        astar_node_heuristic(curr_place->utm, target->utm),
    };
    heap_push(&open, &node);
    g[from_index] = 0.0;

    while (!heap_empty(&open)) {
        heap_pop(&open, &node);
        int curr_id = node.id;
        if (curr_id == to_index) {
            break;
        }
        if (closed[curr_id]) continue;
        if (node.g > g[curr_id]) continue;
        closed[curr_id] = true;

        curr_place = map_get_place_const(map, curr_id);
        for (int i = 0; i < curr_place->roads.size; ++i) {
            const Road* road = vector_get_const(&curr_place->roads, i);
            if (closed[road->to_index]) continue;
            const Place* next_place = map_get_place_const(map, road->to_index);
            double next_g = g[curr_id] + road->distance;
            double next_h = astar_node_heuristic(next_place->utm, target->utm);
            if (g[road->to_index] == INFINITY || next_g < g[road->to_index]) {
                g[road->to_index] = next_g;
                pa[road->to_index] = curr_id;
                node = (AStarNode){
                    road->to_index,
                    next_g,
                    next_g + next_h,
                };
                heap_push(&open, &node);
            }
        }
    }
    free(g);
    free(closed);
    heap_destroy(&open);

    Vector res = vector_create(sizeof(int));
    int curr_id = to_index;
    bool meet = false;
    while (curr_id != -1) {
        if (curr_id == from_index) meet = true;
        vector_push_back(&res, &curr_id);
        curr_id = pa[curr_id];
    }
    free(pa);

    if (meet) {
        for (int i = 0, tmp; i + i < res.size; ++i) {
            int* a = vector_get(&res, i);
            int* b = vector_get(&res, res.size - i - 1);
            tmp = *a;
            *a = *b;
            *b = tmp;
        }
        *out = res;
        return true;
    } else {
        vector_destroy(&res);
        return false;
    }
}