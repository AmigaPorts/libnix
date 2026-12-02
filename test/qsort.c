/* qsort() with a comparator that never returns 0, not even for an element
   and itself, as some of gcc 6's do: the partition scans must stop at the
   pivot instead of running past it and off the array.  The comparator
   fails the test on a pointer outside the array, and gives up after more
   comparisons than any quicksort of these sizes needs, so a regression
   fails instead of hanging.  Prints what fails; the exit code is the
   number of failures.  */

#include <stdio.h>
#include <stdlib.h>

#define N 200

static int failures;
static int v[N + 2];            /* v[0] and v[N + 1] are guards */
static const int *lo, *hi;
static unsigned long ncmp, maxcmp;

enum order { RANDOM, SORTED, REVERSED, EQUAL, TWO_KEYS, ORDERS };

static const char *const order_names[] = {
  "random", "sorted", "reversed", "equal", "two-key"
};

static void fail(const char *what, enum order order, int n)
{
  printf("FAIL: %s, %s input of %d\n", what, order_names[order], n);
  failures++;
}

static int never0(const void *a, const void *b)
{
  const int *x = a, *y = b;

  if (x < lo || x >= hi || y < lo || y >= hi)
    {
      printf("FAIL: compared outside the array\n");
      exit(++failures);
    }
  if (++ncmp > maxcmp)
    {
      printf("FAIL: %lu comparisons\n", ncmp);
      exit(++failures);
    }
  return *x < *y ? -1 : 1;
}

static void sort(enum order order, int n)
{
  int *a = v + 1, i;

  for (i = 0; i < n; i++)
    switch (order)
      {
      case RANDOM:
        a[i] = rand() % 1000;
        break;
      case SORTED:
        a[i] = i;
        break;
      case REVERSED:
        a[i] = n - i;
        break;
      case EQUAL:
        a[i] = 7;
        break;
      default:
        a[i] = rand() & 1;
        break;
      }
  v[0] = v[n + 1] = -12345;
  lo = a;
  hi = a + n;
  ncmp = 0;
  maxcmp = (unsigned long) (n + 1) * (n + 1);
  qsort(a, n, sizeof(a[0]), never0);
  for (i = 1; i < n; i++)
    if (a[i - 1] > a[i])
      {
        fail("not sorted", order, n);
        break;
      }
  if (v[0] != -12345 || v[n + 1] != -12345)
    fail("wrote outside the array", order, n);
}

int main(void)
{
  static const int sizes[] = { 2, 3, 7, 8, 31, N };
  int order;
  unsigned i;

  srand(1);
  for (order = RANDOM; order < ORDERS; order++)
    for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
      sort((enum order) order, sizes[i]);
  return failures;
}
