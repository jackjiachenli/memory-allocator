#include "../memalloc.h"
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>

int main() {
  void *m0 = my_malloc(0);
  assert(m0 == NULL);
  std::cout << "malloc(0) returns NULL: PASS\n";

  void *c0a = my_calloc(0, 10);
  void *c0b = my_calloc(10, 0);
  assert(c0a == NULL);
  assert(c0b == NULL);
  std::cout << "calloc(0, n) and calloc(n, 0) returns NULL: PASS\n";

  void *cof = my_calloc(SIZE_MAX, 2);
  assert(cof == NULL);
  std::cout << "calloc overflow correctly rejected: PASS\n";

  int *r0 = (int *)my_realloc(NULL, 5 * sizeof(int));
  assert(r0 != NULL);
  for (int i = 0; i < 5; i++)
    r0[i] = i * i;
  for (int i = 0; i < 5; i++)
    assert(r0[i] == i * i);
  std::cout << "realloc(NULL, size) behaves like malloc: PASS\n";

  void *r1 = my_realloc(r0, 0);
  assert(r1 == NULL);
  std::cout << "realloc(ptr, 0) behaves like free: PASS\n";

  int *r2 = (int *)my_malloc(5 * sizeof(int));
  for (int i = 0; i < 5; i++)
    r2[i] = i;
  int *r2_grown = (int *)my_realloc(r2, 10 * sizeof(int));
  assert(r2_grown != NULL);
  for (int i = 0; i < 5; i++)
    assert(r2[i] == i);
  std::cout << "realloc grow preserves original data: PASS\n";
  my_free(r2_grown);

  int *r3 = (int *)my_malloc(50 * sizeof(int));
  int *r3_same = (int *)my_realloc(r3, 10 * sizeof(int));
  assert(r3 == r3_same);
  std::cout << "realloc with sufficient space returns same pointer: PASS\n";
  my_free(r3_same);

  std::cout << "\nall edge case tests passed.\n";
  return 0;
}
