/* getentropy, the same as newlib's.  The Amiga has no hardware random number
   generator, so this collects what differs between runs and between calls,
   and stirs it into the output with an add-rotate-xor permutation:
   - timer.device's E-clock, read again for every 4 bytes of output: it
     counts the time since the system started, and its low bits vary with
     interrupts, DMA and caches; before Kickstart 2.0, which has no
     ReadEClock(), the DateStamp() ticks
   - the date and time
   - exec's task switch and idle counters: interrupts that wake tasks raise
     the first; exec has no interrupt counter
   - the addresses of the task, its stack and the buffer, and the free memory,
     which vary with what was loaded before, though little after a boot from
     floppy

   That is enough to seed arc4random() and std::random_device, but it is not
   cryptographic randomness: on an idle machine, and in an emulator that runs
   the same way every time, much of it can be guessed.

   At most 256 bytes per call, as with glibc.  */

#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <devices/timer.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/timer.h>

/* dos.library's own timer request, open for as long as the program runs */
#define TimerBase (DOSBase->dl_TimeReq->tr_node.io_Device)

#define ROTL(x, n) ((x) << (n) | (x) >> (32 - (n)))

/* Adds w to the state, then stirs it with two of ChaCha's quarter rounds.  */
static void mix(uint32_t s[4], uint32_t w) {
	s[0] += w;
	for (int i = 0; i < 2; i++) {
		s[0] += s[1]; s[3] ^= s[0]; s[3] = ROTL(s[3], 16);
		s[2] += s[3]; s[1] ^= s[2]; s[1] = ROTL(s[1], 12);
		s[0] += s[1]; s[3] ^= s[0]; s[3] = ROTL(s[3], 8);
		s[2] += s[3]; s[1] ^= s[2]; s[1] = ROTL(s[1], 7);
	}
}

static void mix_clock(uint32_t s[4]) {
	if (TimerBase->dd_Library.lib_Version >= 36) {
		struct EClockVal ev;

		ReadEClock(&ev);
		mix(s, ev.ev_lo);
		mix(s, ev.ev_hi);
	} else {
		struct DateStamp ds;

		DateStamp(&ds);
		mix(s, ds.ds_Tick);
	}
}

__stdargs int getentropy(void *buffer, size_t length) {
	/* ChaCha's constant, "expand 32-byte k" */
	uint32_t s[4] = { 0x61707865, 0x3320646e, 0x79622d32, 0x6b206574 };
	unsigned char *p = buffer;
	struct DateStamp ds;

	if (length > 256) {
		errno = EIO;
		return -1;
	}

	DateStamp(&ds);
	mix(s, ds.ds_Days);
	mix(s, ds.ds_Minute);
	mix(s, ds.ds_Tick);
	mix(s, SysBase->DispCount);
	mix(s, SysBase->IdleCount);
	mix(s, (uintptr_t) FindTask(NULL));
	mix(s, (uintptr_t) s);
	mix(s, (uintptr_t) buffer);
	mix(s, AvailMem(MEMF_ANY));

	while (length > 0) {
		size_t n = length < 4 ? length : 4;
		uint32_t w;

		for (int i = 0; i < 4; i++) {
			mix_clock(s);
		}
		w = s[1] ^ s[3];
		memcpy(p, &w, n);
		p += n;
		length -= n;
	}
	return 0;
}
