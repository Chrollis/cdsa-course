#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool app_copy_string(char* out, size_t capacity, const char* text);
bool app_command_is(const char* text, const char* command);
bool app_parse_u64(const char* text, uint64_t* out);
bool app_file_exists(const char* path);
