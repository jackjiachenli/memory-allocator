#include <cstring>
#include <pthread.h>
#include <unistd.h>

typedef char ALIGN[16];

union header {
  struct {
    size_t size;
    unsigned is_free;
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
      return tmp;
    }
    tmp = tmp->s.next;
  }
  return NULL;
}

void *malloc(size_t size) {
  if (!size) {
    return NULL;
  }

  pthread_mutex_lock(&global_malloc_lock);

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
  header->s.next = NULL;

  if (!head)
    head = header;
  if (tail)
    tail->s.next = header;
  tail = header;

  pthread_mutex_unlock(&global_malloc_lock);
  return (void *)(header + 1);
}

void free(void *block) {
  pthread_mutex_lock(&global_malloc_lock);

  header_t *header = (header_t *)block - 1;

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
    header->s.is_free = 1;
  }

  pthread_mutex_unlock(&global_malloc_lock);
}

void *calloc(size_t num, size_t nsize) {
  size_t size;
  void *block;

  if (!num || !nsize)
    return NULL;

  size = num * nsize;

  if (num != 0 && size / num != nsize)
    return NULL;

  block = malloc(size);
  if (!block)
    return NULL;

  memset(block, 0, size);
  return block;
}

void *realloc(void *block, size_t size) {
  if (!block)
    return malloc(size);
  if (!size) {
    free(block);
    return NULL;
  }
  header_t *header = (header_t *)block - 1;
  if (header->s.size >= size)
    return block;

  void *ret = malloc(size);

  if (ret) {
    memcpy(ret, block, header->s.size);
    free(block);
  }

  return ret;
}

int main() { return 0; }
