#ifndef MEMALLOC_H
#define MEMALLOC_H

#include <cstddef>

void *my_malloc(size_t size);
void my_free(void *block);
void *my_calloc(size_t num, size_t nsize);
void *my_realloc(void *block, size_t size);

#endif
