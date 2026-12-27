/* aligned_alloc(): the alignment, and what free() and realloc() do with
   such a block.  Some sizes fit in the memory that malloc() takes from the
   system at a time, and others don't.  The exit code is the number of
   failures.  */

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <proto/exec.h>

static const size_t aligns[] = {1, 2, 4, 8, 16, 64, 2048, 65536};
static const size_t sizes[] = {0, 1, 100, 2048, 31000, 40000};

#define NALIGNS (sizeof(aligns) / sizeof(aligns[0]))
#define NSIZES (sizeof(sizes) / sizeof(sizes[0]))

static int failures;

static void check(int ok, const char *what, size_t align, size_t size)
{
  if (!ok)
    {
      printf("FAIL: %s: align %lu, size %lu\n", what, (unsigned long)align, (unsigned long)size);
      failures++;
    }
}

/* Are the SIZE bytes at P all C?  */
static int filled(const unsigned char *p, int c, size_t size)
{
  return size == 0 || (p[0] == c && memcmp(p, p + 1, size - 1) == 0);
}

/* A block of each size at once, between blocks of malloc(), which must keep
   their contents.  With RESIZE, realloc() frees the aligned blocks, else
   free().  */
static void test_align(size_t align, int resize)
{
  unsigned char *p[NSIZES], *q[NSIZES];
  size_t i;

  for (i = 0; i < NSIZES; i++)
    {
      p[i] = aligned_alloc(align, sizes[i]);
      q[i] = malloc(100);
      check(p[i] && q[i], "allocation", align, sizes[i]);
      if (!p[i] || !q[i])
        return;
      check(((uintptr_t)p[i] & (align - 1)) == 0, "alignment", align, sizes[i]);
      memset(p[i], i + 1, sizes[i]);
      memset(q[i], i + 101, 100);
    }
  for (i = 0; i < NSIZES; i++)
    {
      check(filled(p[i], i + 1, sizes[i]), "contents", align, sizes[i]);
      if (resize)
        {
          p[i] = realloc(p[i], sizes[i] + 500);
          check(p[i] && filled(p[i], i + 1, sizes[i]), "realloc", align, sizes[i]);
        }
    }
  for (i = 0; i < NSIZES; i++)
    {
      check(filled(q[i], i + 101, 100), "the next block", align, sizes[i]);
      free(p[i]);
      free(q[i]);
    }
}

/* Does it fail with the errno WANT?  Through a volatile pointer: gcc removes
   an aligned_alloc() whose block isn't used.  */
static void test_error(size_t align, size_t size, int want, const char *what)
{
  static __stdargs void *(*volatile alloc)(size_t, size_t) = aligned_alloc;

  errno = 0;
  check(!alloc(align, size) && errno == want, what, align, size);
}

int main(void)
{
  ULONG before;
  size_t i;

  /* The first round makes the allocator's own allocations.  After the
     second one, all the memory must be back in the system.  */
  printf("aligned_alloc\n");
  for (i = 0; i < NALIGNS; i++)
    test_align(aligns[i], 1);
  test_error(0, 8, EINVAL, "EINVAL");
  test_error(24, 8, EINVAL, "EINVAL");
  test_error(16, SIZE_MAX - 8, ENOMEM, "ENOMEM");
  test_error((size_t)1 << 31, 1, ENOMEM, "ENOMEM");
  test_error(4, 1 << 30, ENOMEM, "out of memory");
  test_error(16, 1 << 30, ENOMEM, "out of memory");
  before = AvailMem(MEMF_ANY);
  for (i = 0; i < NALIGNS; i++)
    {
      test_align(aligns[i], 0);
      test_align(aligns[i], 1);
    }
  check(AvailMem(MEMF_ANY) == before, "memory given back", 0, 0);

  printf("aligned_alloc: %d failures\n", failures);
  return failures;
}
