#include <pthread.h>
#include "grocksdb.h"
#include "_cgo_export.h"

/* Base */

void gorocksdb_destruct_handler(void* state) { }

/* Comparator */

rocksdb_comparator_t* gorocksdb_comparator_create(uintptr_t idx) {
    return rocksdb_comparator_create(
        (void*)idx,
        gorocksdb_destruct_handler,
        (int (*)(void*, const char*, size_t, const char*, size_t))(gorocksdb_comparator_compare),
        (const char *(*)(void*))(gorocksdb_comparator_name));
}

rocksdb_comparator_t* gorocksdb_comparator_with_ts_create(uintptr_t idx, size_t ts_size) {
    return rocksdb_comparator_with_ts_create(
        (void*)idx,
        gorocksdb_destruct_handler,
        (int (*)(void*, const char*, size_t, const char*, size_t))(gorocksdb_comparator_compare),
        (int (*)(void*, const char*, size_t, const char*, size_t))(gorocksdb_comparator_compare_ts),
        (int (*)(void*, const char*, size_t, unsigned char, const char*, size_t, unsigned char))(gorocksdb_comparator_compare_without_ts),
        (const char* (*)(void*))(gorocksdb_comparator_name),
        ts_size);
}

/* CompactionFilter */

rocksdb_compactionfilter_t* gorocksdb_compactionfilter_create(uintptr_t idx) {
    return rocksdb_compactionfilter_create(
        (void*)idx,
        gorocksdb_destruct_handler,
        (unsigned char (*)(void*, int, const char*, size_t, const char*, size_t, char**, size_t*, unsigned char*))(gorocksdb_compactionfilter_filter),
        (const char *(*)(void*))(gorocksdb_compactionfilter_name));
}

// Per-thread buffer for compaction filter values handed to RocksDB, which copies
// a value only after the filter returns and never frees it.
typedef struct {
    char* data;
    size_t cap;
} gorocksdb_compactionfilter_buf_t;

static pthread_key_t gorocksdb_compactionfilter_buf_key;
static pthread_once_t gorocksdb_compactionfilter_buf_once = PTHREAD_ONCE_INIT;

static void gorocksdb_compactionfilter_buf_free(void* p) {
    gorocksdb_compactionfilter_buf_t* buf = (gorocksdb_compactionfilter_buf_t*)p;
    free(buf->data);
    free(buf);
}

static void gorocksdb_compactionfilter_buf_init(void) {
    pthread_key_create(&gorocksdb_compactionfilter_buf_key, gorocksdb_compactionfilter_buf_free);
}

char* gorocksdb_compactionfilter_value_buf(size_t len) {
    pthread_once(&gorocksdb_compactionfilter_buf_once, gorocksdb_compactionfilter_buf_init);
    gorocksdb_compactionfilter_buf_t* buf = pthread_getspecific(gorocksdb_compactionfilter_buf_key);
    if (buf == NULL) {
        buf = calloc(1, sizeof(*buf));
        if (buf == NULL) {
            return NULL;
        }
        pthread_setspecific(gorocksdb_compactionfilter_buf_key, buf);
    }
    if (buf->cap < len) {
        char* data = realloc(buf->data, len);
        if (data == NULL) {
            return NULL;
        }
        buf->data = data;
        buf->cap = len;
    }
    return buf->data;
}

/* Merge Operator */

rocksdb_mergeoperator_t* gorocksdb_mergeoperator_create(uintptr_t idx) {
    return rocksdb_mergeoperator_create(
        (void*)idx,
        gorocksdb_destruct_handler,
        (char* (*)(void*, const char*, size_t, const char*, size_t, const char* const*, const size_t*, int, unsigned char*, size_t*))(gorocksdb_mergeoperator_full_merge),
        (char* (*)(void*, const char*, size_t, const char* const*, const size_t*, int, unsigned char*, size_t*))(gorocksdb_mergeoperator_partial_merge_multi),
        gorocksdb_mergeoperator_delete_value,
        (const char* (*)(void*))(gorocksdb_mergeoperator_name));
}

void gorocksdb_mergeoperator_delete_value(void* id, const char* v, size_t s) {
    free((char*)v);
}

/* Slice Transform */

rocksdb_slicetransform_t* gorocksdb_slicetransform_create(uintptr_t idx) {
    return rocksdb_slicetransform_create(
    	(void*)idx,
    	gorocksdb_destruct_handler,
    	(char* (*)(void*, const char*, size_t, size_t*))(gorocksdb_slicetransform_transform),
    	(unsigned char (*)(void*, const char*, size_t))(gorocksdb_slicetransform_in_domain),
    	(const char* (*)(void*))(gorocksdb_slicetransform_name));
}
