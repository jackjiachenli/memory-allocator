#ifndef MEMALLOC_H
#define MEMALLOC_H

#include <cstddef>

#ifdef __cplusplus
extern "C" {
#endif

void *malloc(size_t size);
void free(void *block);
void *calloc(size_t num, size_t nsize);
void *realloc(void *block, size_t size);

#ifdef __cplusplus
}
#endif

#endif
