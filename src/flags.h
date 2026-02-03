#pragma once
#include <stdbool.h>

typedef struct {
    char* key;
    double value;
} FlagEntry;

typedef struct {
    FlagEntry* entries;
    int count;
    int capacity;
} FlagStore;

void flags_init(FlagStore* store);
void flags_free(FlagStore* store);
void flags_clear(FlagStore* store);
void flags_set(FlagStore* store, const char* key, double value);
bool flags_get(const FlagStore* store, const char* key, double* outValue);
void flags_copy(FlagStore* dst, const FlagStore* src);
