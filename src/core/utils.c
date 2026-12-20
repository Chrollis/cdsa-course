#include "utils.h"
#include <assert.h>
#include <memory.h>
#include <stdio.h>
#include <stdlib.h>

void byte_to_hex(uint8_t data, char out[3]) {
    snprintf(out, 3, "%02X", data);
}