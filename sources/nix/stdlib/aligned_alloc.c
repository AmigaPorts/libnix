#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <exec/memory.h>

/* malloc() keeps the size of a block, itself included, in a ULONG in front of it, at a multiple of
 * MEM_BLOCKSIZE. free() returns that many bytes from there on with Deallocate(), so it can also
 * take a part of a block.
 *
 * The size in front of an aligned address is 4 bytes above a multiple of MEM_BLOCKSIZE. When such a
 * block is freed, Deallocate() rounds the start down. */

static void free_part(char *start, char *end) {
	*(size_t *)start = end - start;
	void *part = start + sizeof(size_t);
	/* gcc knows free(), and could drop the store just before it. */
	asm volatile("" : "+r"(part) : : "memory");
	free(part);
}

void *aligned_alloc(size_t align, size_t size) {
	if (align == 0 || (align & (align - 1)) != 0) {
		errno = EINVAL;
		return NULL;
	}

	/* Every block is aligned to 4. */
	if (align <= 4) {
		return malloc(size);
	}

	if (align > INT_MAX || size > INT_MAX - align) {
		errno = ENOMEM;
		return NULL;
	}
	char *block = malloc(size + align);
	if (!block) {
		return NULL;
	}

	/* gcc also knows malloc(), but not that there's a size in front of the block. */
	asm("" : "+r"(block));
	char *start = block - sizeof(size_t);
	char *end = start + *(size_t *)start;
	char *aligned = (char *)(((uintptr_t)block + align - 1) & -align);
	char *aligned_start = aligned - MEM_BLOCKSIZE;
	char *aligned_end = (char *)(((uintptr_t)aligned + size + MEM_BLOCKSIZE - 1) & -MEM_BLOCKSIZE);

	/* Give back what's left behind the aligned block, and in front of it. */
	if (end - aligned_end >= MEM_BLOCKSIZE) {
		free_part(aligned_end, end);
		end = aligned_end;
	}
	((size_t *)aligned)[-1] = end - aligned + sizeof(size_t);
	if (aligned_start > start) {
		free_part(start, aligned_start);
	}
	return aligned;
}
