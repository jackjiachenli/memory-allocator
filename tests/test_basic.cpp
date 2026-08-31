#include "../memalloc.h"
#include <cassert>
#include <cstring>
#include <iostream>

int main() {
  int *arr = (int *)my_malloc(5 * sizeof(int));
  assert(arr != nullptr);
  for (int i = 0; i < 5; i++)
    arr[i] = i * i;
  for (int i = 0; i < 5; i++)
    assert(arr[i] == i * i);
  std::cout << "basic alloc/write/read: PASS\n";

  int *anchor = (int *)my_malloc(8 * sizeof(int));
  my_free(arr);
  int *arr2 = (int *)my_malloc(5 * sizeof(int));
  assert(arr == arr2);
  std::cout << "reuse after free: PASS\n";
  my_free(anchor);

  int *zeros = (int *)my_calloc(5, sizeof(int));
  assert(zeros != nullptr);
  for (int i = 0; i < 5; i++)
    assert(zeros[i] == 0);
  std::cout << "calloc zero-init: PASS\n";
  my_free(zeros);

  char *a = (char *)my_malloc(10);
  char *b = (char *)my_malloc(10);
  memset(a, 'A', 10);
  memset(b, 'B', 10);

  for (int i = 0; i < 10; i++)
    assert(a[i] == 'A');
  for (int i = 0; i < 10; i++)
    assert(b[i] == 'B');
  std::cout << "no overlap between two separate allocations: PASS\n";
  my_free(a);
  my_free(b);

  my_free(arr2);
  std::cout << "\nall basic tests passed.\n";

  return 0;
}
