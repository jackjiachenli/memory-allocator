#include "memalloc.h"

#include <cstring>
#include <pthread.h>
#include <sys/mman.h>
#include <unistd.h>

#define MMAP_THRESHOLD (128 * 1024) // 128KB

typedef char ALIGN[16];

union header {
  struct {
    size_t size;
    unsigned is_free;
    unsigned is_mmapped;
    union header *next;
  } s;
  ALIGN pad;
};

typedef union header header_t;

static header_t *head = NULL;
static header_t *tail = NULL;

pthread_mutex_t global_malloc_lock = PTHREAD_MUTEX_INITIALIZER;

header_t *get_free_block(size_t size) {
  header_t *tmp = head;

  while (tmp) {
    if (tmp->s.is_free && tmp->s.size >= size) {
      if (tmp->s.size >= sizeof(header_t) + size + sizeof(ALIGN)) {
        header_t *header = (header_t *)((char *)(tmp + 1) + size);
        header->s.size = tmp->s.size - sizeof(header_t) - size;
        header->s.is_free = 1;
        header->s.is_mmapped = 0;
        header->s.next = tmp->s.next;
        tmp->s.size = size;
        tmp->s.next = header;
        if (tmp == tail)
          tail = header;
      }
      return tmp;
    }
    tmp = tmp->s.next;
  }
  return NULL;
}

void *my_malloc(size_t size) {
  if (!size) {
    return NULL;
  }

  pthread_mutex_lock(&global_malloc_lock);

  if (size >= MMAP_THRESHOLD) {
    size_t total_size = sizeof(header_t) + size;
    void *block = mmap(NULL, total_size, PROT_READ | PROT_WRITE,
                       MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (block == MAP_FAILED) {
      pthread_mutex_unlock(&global_malloc_lock);
      return NULL;
    }

    header_t *header = (header_t *)block;

    header->s.size = size;
    header->s.is_free = 0;
    header->s.is_mmapped = 1;
    header->s.next = NULL;

    pthread_mutex_unlock(&global_malloc_lock);
    return (void *)(header + 1);
  }

  header_t *header = get_free_block(size);
  if (header) {
    header->s.is_free = 0;
    pthread_mutex_unlock(&global_malloc_lock);
    return (void *)(header + 1);
  }

  size_t total_size = sizeof(header_t) + size;
  void *block = sbrk(total_size);
  if (block == (void *)-1) {
    pthread_mutex_unlock(&global_malloc_lock);
    return NULL;
  }

  header = (header_t *)block;
  header->s.size = size;
  header->s.is_free = 0;
  header->s.is_mmapped = 0;
  header->s.next = NULL;

  if (!head)
    head = header;
  if (tail)
    tail->s.next = header;
  tail = header;

  pthread_mutex_unlock(&global_malloc_lock);
  return (void *)(header + 1);
}

void my_free(void *block) {
  pthread_mutex_lock(&global_malloc_lock);

  header_t *header = (header_t *)block - 1;

  if (header->s.is_mmapped) {
    munmap(header, sizeof(header_t) + header->s.size);
    pthread_mutex_unlock(&global_malloc_lock);
  } else {
    void *programbreak = sbrk(0);

    if ((char *)block + header->s.size == programbreak) {
      if (head == tail) {
        head = tail = NULL;
      } else {
        header_t *tmp = head;
        while (tmp) {
          if (tmp->s.next == tail) {
            tmp->s.next = NULL;
            tail = tmp;
            break;
          }
          tmp = tmp->s.next;
        }
      }

      sbrk(0 - sizeof(header_t) - header->s.size);
    } else {
      while (header->s.next && header->s.next->s.is_free) {
        header->s.size += sizeof(header_t) + header->s.next->s.size;
        header->s.next = header->s.next->s.next;
      }
      if (!header->s.next)
        tail = header;
      header->s.is_free = 1;
    }

    pthread_mutex_unlock(&global_malloc_lock);
  }
}

void *my_calloc(size_t num, size_t nsize) {
  size_t size;
  void *block;

  if (!num || !nsize)
    return NULL;

  size = num * nsize;

  if (num != 0 && size / num != nsize)
    return NULL;

  block = my_malloc(size);
  if (!block)
    return NULL;

  memset(block, 0, size);
  return block;
}

void *my_realloc(void *block, size_t size) {
  if (!block)
    return my_malloc(size);
  if (!size) {
    my_free(block);
    return NULL;
  }
  header_t *header = (header_t *)block - 1;
  if (header->s.size >= size)
    return block;

  void *ret = my_malloc(size);

  if (ret) {
    memcpy(ret, block, header->s.size);
    my_free(block);
  }

  return ret;
}
