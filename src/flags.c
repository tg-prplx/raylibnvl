#include "flags.h"
#include <stdlib.h>
#include <string.h>

static char* dup_text(const char* src) {
    size_t len = strlen(src);
    char* out = malloc(len + 1);
    memcpy(out, src, len + 1);
    return out;
}

void flags_init(FlagStore* store) {
    store->entries = NULL;
    store->count = 0;
    store->capacity = 0;
}

void flags_free(FlagStore* store) {
    if (!store) return;
    for (int i = 0; i < store->count; i++) {
        free(store->entries[i].key);
    }
    free(store->entries);
    store->entries = NULL;
    store->count = 0;
    store->capacity = 0;
}

void flags_clear(FlagStore* store) {
    if (!store) return;
    for (int i = 0; i < store->count; i++) {
        free(store->entries[i].key);
    }
    store->count = 0;
}

static void ensure_capacity(FlagStore* store, int needed) {
    if (store->capacity >= needed) return;
    int newCap = store->capacity == 0 ? 8 : store->capacity * 2;
    while (newCap < needed) newCap *= 2;
    FlagEntry* next = realloc(store->entries, sizeof(FlagEntry) * newCap);
    store->entries = next;
    store->capacity = newCap;
}

void flags_set(FlagStore* store, const char* key, double value) {
    if (!store || !key) return;
    for (int i = 0; i < store->count; i++) {
        if (strcmp(store->entries[i].key, key) == 0) {
            store->entries[i].value = value;
            return;
        }
    }
    ensure_capacity(store, store->count + 1);
    store->entries[store->count].key = dup_text(key);
    store->entries[store->count].value = value;
    store->count++;
}

bool flags_get(const FlagStore* store, const char* key, double* outValue) {
    if (!store || !key) return false;
    for (int i = 0; i < store->count; i++) {
        if (strcmp(store->entries[i].key, key) == 0) {
            if (outValue) *outValue = store->entries[i].value;
            return true;
        }
    }
    return false;
}

void flags_copy(FlagStore* dst, const FlagStore* src) {
    if (!dst || !src) return;
    flags_clear(dst);
    ensure_capacity(dst, src->count);
    for (int i = 0; i < src->count; i++) {
        dst->entries[i].key = dup_text(src->entries[i].key);
        dst->entries[i].value = src->entries[i].value;
    }
    dst->count = src->count;
}
