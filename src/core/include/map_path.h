#pragma once
#include <stdbool.h>
#include "map_obj.h"
#include "vector.h"

bool map_path_find(const Map* map, int from_index, int to_index, Vector* out);