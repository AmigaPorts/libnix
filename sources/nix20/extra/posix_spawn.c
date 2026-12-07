/* Starting a process takes far longer than any of this, so make it small.  */
#pragma GCC optimize ("Os")

#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <dos/stdio.h>
#include <dos/var.h>
#include <exec/execbase.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "amigapath.h"
#include "stabs.h"
#include "stdio.h"

/* posix_spawn() and waitpid().

   The child is a process that starts in our own code and runs the program with
   RunCommand().  There is no shell, so it can't run scripts or the shell's own
   commands: use system() for those.  A pid is the address of the process, as
   for getpid(), so kill() works on it.  The child's argv[0] is its path.

   As it runs in our code, exit() waits for the child to end, however long that
   takes.  _Exit() doesn't, so it crashes if a child is still running.

   The child's stdin, stdout and stderr are copies of our own file handles, for
   the buffers: RunCommand() puts the arguments in that of stdin.  The files are
   the same, so whoever is done with one last closes it: see used().  AmigaOS
   has no way to pass it more files, so file actions for other descriptors only
   matter to the actions after them.  */

#define RUNNING (-1)

struct child {
	struct child *next;
	pid_t pid;
	volatile int status; /* as for waitpid(), or RUNNING */
	BPTR seg;
	BPTR fh[3];
	char orphan[3]; /* fh[i] is closed on our side */
	void *a4;
	unsigned long stack;
	char *env; /* strings, the last one empty, or NULL to inherit ours */
	char args[];
};

static struct child *children;

/* The tasks in waitpid().  */
struct waiter {
	struct waiter *next;
	struct Task *task;
};

static struct waiter *waiters;

extern void __seterrno(void);

/* Has every waitpid() look at the children again.  Called in Forbid().  */
static void wake(void) {
	struct waiter *w;

	for (w = waiters; w; w = w->next)
		Signal(w->task, SIGF_SINGLE);
}

/* The file actions, the last one first.  */
struct __posix_spawn_file_actions {
	struct __posix_spawn_file_actions *next;
	enum { CLOSE, DUP2, OPEN } type;
	int fd;
	int from;	/* DUP2 */
	int oflag;	/* OPEN */
	char path[];
};

/* If a child uses FH, returns 1: the child will close it.  */
static int used(BPTR fh) {
	struct child *c;
	int i, ret = 0;

	Forbid();
	for (c = children; c; c = c->next)
		for (i = 0; i < 3; i++)
			if (c->fh[i] == fh)
				c->orphan[i] = ret = 1;
	Permit();
	return ret;
}

/* close() closes a file handle with this.  */
LONG __closefh(BPTR fh asm("d1")) {
	return used(fh) || Close(fh);
}

/* A copy of FH, or 0.  */
static BPTR copy(BPTR fh) {
	struct FileHandle *from = BADDR(fh), *to = NULL;

	if (from && (to = AllocDosObject(DOS_FILEHANDLE, NULL))) {
		to->fh_Port = from->fh_Port;
		to->fh_Type = from->fh_Type;
		to->fh_Arg1 = from->fh_Arg1;
	}
	return MKBADDR(to);
}

static void freecopy(BPTR fh) {
	if (fh) {
		ULONG buf[52];

		Flush(fh);
		/* frees the buffer that dos.library allocated, from V40 on */
		SetVBuf(fh, (STRPTR)buf, BUF_FULL, sizeof(buf));
		FreeDosObject(DOS_FILEHANDLE, BADDR(fh));
	}
}

/* Runs the program, in the child's process.  */
static __attribute__((noinline)) void run(struct Process *me, struct child *c) {
	struct CommandLineInterface *cli = BADDR(me->pr_CLI);
	BPTR in = copy(c->fh[0]), out = copy(c->fh[1]);
	BPTR err = c->fh[2] == c->fh[1] ? out : copy(c->fh[2]);
	char *p, *value;
	LONG rc = 127;
	int i;

	if (c->env)
		for (p = c->env; *p; p = value + strlen(value) + 1) {
			value = p + strcspn(p, "=");
			if (*value)
				*value++ = '\0';
			SetVar((CONST_STRPTR)p, (CONST_STRPTR)value, -1, GVF_LOCAL_ONLY | LV_VAR);
		}

	/* without a CLI, as under volamos, the program would wait for Workbench's
	   startup message */
	if (cli) {
		/* this process's own, which are NIL: */
		BPTR cis = me->pr_CIS, cos = me->pr_COS, module = cli->cli_Module;

		cli->cli_DefaultStack = c->stack >> 2;
		if (in)
			me->pr_CIS = in;
		if (out)
			me->pr_COS = out;
		me->pr_CES = err ? err : cos;
		/* a program that detaches takes its code from here, and clears it */
		cli->cli_Module = c->seg;
		rc = RunCommand(c->seg, c->stack, (STRPTR)c->args, strlen(c->args));
		c->seg = cli->cli_Module;
		cli->cli_Module = module;
		me->pr_CIS = cis;
		me->pr_COS = cos;
		me->pr_CES = 0;
	}
	UnLoadSeg(c->seg);
	freecopy(in);
	freecopy(out);
	if (err != out)
		freecopy(err);

	for (i = 0; i < 3; i++) {
		BPTR fh;
		int last;

		Forbid();
		fh = c->fh[i];
		c->fh[i] = 0;
		last = c->orphan[i] && !used(fh);
		Permit();
		if (last)
			Close(fh);
	}

	/* Until this process is gone, our parent can't exit and unload us.  */
	Forbid();
	c->status = (rc & 0xff) << 8;
	wake();
}

static void start(void) {
	struct ExecBase *SysBase = *(struct ExecBase **)4;
	struct Process *me = (struct Process *)SysBase->ThisTask;
	struct child *c = (struct child *)me->pr_ExitData;

#ifdef __baserel__
	/* the parent's, for its globals */
	__asm__ volatile ("movea.l %0,%%a4" : : "a" (c->a4) : "memory");
#endif
	run(me, c);
}

/* Loads the program NAME, and stores a lock on its directory in *HOME.  */
static BPTR load(const char *name, BPTR *home) {
	BPTR seg = LoadSeg((CONST_STRPTR)name);

	if (seg) {
		BPTR lock = Lock((CONST_STRPTR)name, SHARED_LOCK);

		*home = ParentDir(lock);
		UnLock(lock);
	}
	return seg;
}

/* The same, but a NAME without a path is also looked for where the shell looks
   for commands.  */
static BPTR search(const char *name, BPTR *home) {
	BPTR seg = load(name, home);

	if (!seg && !strpbrk(name, ":/")) {
		struct CommandLineInterface *cli = Cli();
		/* a list of locks: the next entry, and the lock */
		BPTR *path = cli ? BADDR(cli->cli_CommandDir) : NULL;
		char c[strlen(name) + 3];

		for (; !seg && path; path = BADDR(path[0])) {
			BPTR old = CurrentDir(path[1]);

			seg = load(name, home);
			CurrentDir(old);
		}
		if (!seg) {
			strcpy(stpcpy(c, "C:"), name);
			seg = load(c, home);
		}
	}
	return seg;
}

/* The files that the actions opened for the child's descriptors.  */
struct opened {
	const struct __posix_spawn_file_actions *action;
	int fd;
};

/* The file handle that the child's descriptor FD gets, or 0 if it is closed.
   ACTION is the last file action.  Sets *ERR on failure.  */
static BPTR handle(const struct __posix_spawn_file_actions *action, int fd, struct opened *opened, int *err) {
	StdFileDes *sfd;
	int dup = 0;

	for (; action; action = action->next)
		if (action->fd == fd) {
			if (action->type == CLOSE) {
				if (dup)
					*err = EBADF;
				return 0;
			}
			if (action->type == OPEN) {
				/* another descriptor may be a copy of this one */
				while (opened->action && opened->action != action)
					opened++;
				if (!opened->action) {
					if ((fd = open(action->path, action->oflag)) < 0) {
						*err = errno;
						return 0;
					}
					opened->action = action;
					opened->fd = fd;
				}
				fd = opened->fd;
				break;
			}
			fd = action->from;
			dup = 1;
		}

	if (!(sfd = _lx_fhfromfd(fd)) || sfd->lx_fx) {
		/* a child can't use a socket of ours */
		if (dup || sfd)
			*err = EBADF;
		return 0;
	}
	/* only our own write() appends */
	if ((sfd->lx_oflags & O_APPEND) && !(sfd->lx_flags & LX_ATTY))
		Seek(sfd->lx_fh, 0, OFFSET_END);
	return sfd->lx_fh;
}

static int spawn(pid_t *pid, const char *path, const posix_spawn_file_actions_t *actions,
		char *const argv[], char *const envp[], BPTR (*find)(const char *, BPTR *)) {
	struct Process *me = (struct Process *)FindTask(NULL), *proc;
	struct CommandLineInterface *cli = Cli();
	struct opened opened[3] = { { NULL, 0 } };
	char *const *s;
	struct child *c;
	size_t len = 2, envlen = 1;
	BPTR home;
	char *p;
	int i, err = 0;

	path = __amigapath(path);

	if (envp)
		for (s = envp; *s; s++)
			envlen += strlen(*s) + 1;
	for (s = argv; *s; s++)
		len += 2 * strlen(*s) + 3;
	if (!(c = calloc(1, sizeof(*c) + len + envlen)))
		return ENOMEM;

	p = c->args;
	for (s = *argv ? argv + 1 : argv; *s; s++) {
		/* a bare ? would make ReadArgs() prompt for the arguments */
		p = **s && !strpbrk(*s, " \t\n\"*;?") ? stpcpy(p, *s) : __amigaquote(p, *s);
		*p++ = ' ';
	}
	/* for ReadArgs() */
	*p++ = '\n';
	*p++ = '\0';
	if (envp) {
		c->env = p;
		for (s = envp; *s; s++)
			p = stpcpy(p, *s) + 1;
	}

	/* as much stack as we have */
	c->stack = (char *)me->pr_Task.tc_SPUpper - (char *)me->pr_Task.tc_SPLower;
	if (cli && c->stack < (unsigned long)cli->cli_DefaultStack << 2)
		c->stack = cli->cli_DefaultStack << 2;
#ifdef __baserel__
	{
		register void *a4 __asm__("a4");

		__asm__ ("" : "=r" (a4));
		c->a4 = a4;
	}
#endif

	for (i = 0; i < 3 && !err; i++)
		c->fh[i] = handle(actions ? *actions : NULL, i, opened, &err);

	if (!err && !(c->seg = find(path, &home))) {
		__seterrno();
		/* EPERM is an error it doesn't know, as LoadSeg() has for a file
		   that isn't a program */
		err = errno == EPERM ? ENOEXEC : errno;
	}
	if (!err) {
		c->status = RUNNING;
		proc = CreateNewProcTags(NP_Entry, (ULONG)start,
				/* for start(): there is no NP_ExitCode to use it */
				NP_ExitData, (ULONG)c,
				NP_Name, (ULONG)path,
				NP_Cli, TRUE,
				NP_CommandName, (ULONG)path,
				NP_HomeDir, home,
				NP_CopyVars, !envp,
				TAG_END);
		if (proc) {
			c->pid = (unsigned long)proc >> 2;
			if (pid)
				*pid = c->pid;
			Forbid();
			c->next = children;
			children = c;
			Permit();
		} else {
			UnLock(home);
			UnLoadSeg(c->seg);
			err = EAGAIN;
		}
	}

	if (err)
		free(c);
	for (i = 0; i < 3 && opened[i].action; i++)
		close(opened[i].fd);
	return err;
}

int posix_spawn(pid_t *pid, const char *path, const posix_spawn_file_actions_t *actions,
		const posix_spawnattr_t *attr, char *const argv[], char *const envp[]) {
	return spawn(pid, path, actions, argv, envp, load);
}

int posix_spawnp(pid_t *pid, const char *file, const posix_spawn_file_actions_t *actions,
		const posix_spawnattr_t *attr, char *const argv[], char *const envp[]) {
	return spawn(pid, file, actions, argv, envp, search);
}

pid_t waitpid(pid_t pid, int *status, int options) {
	struct waiter me, **w;
	struct child *c, **p;
	pid_t ret = -1;
	int break_c = 0;

	me.task = FindTask(NULL);
	Forbid();
	me.next = waiters;
	waiters = &me;
	for (;;) {
		ULONG sigs;
		int any = 0;

		for (p = &children; (c = *p); p = &c->next)
			if (pid <= 0 || c->pid == pid) {
				if (c->status != RUNNING)
					break;
				any = 1;
			}
		if (c) {
			*p = c->next;
			ret = c->pid;
			break;
		}
		if (!any)
			break;
		if (options & WNOHANG) {
			ret = 0;
			break;
		}

		sigs = Wait(SIGF_SINGLE | SIGBREAKF_CTRL_C);
		/* A shell sends Ctrl-C to us, as it doesn't know of our children.  */
		if (sigs & SIGBREAKF_CTRL_C) {
			break_c = 1;
			for (c = children; c; c = c->next)
				if ((pid <= 0 || c->pid == pid) && c->status == RUNNING)
					Signal((struct Task *)((unsigned long)c->pid << 2), SIGBREAKF_CTRL_C);
		}
	}
	for (w = &waiters; *w != &me; w = &(*w)->next)
		;
	*w = me.next;
	/* another task may wait for the same child */
	if (c)
		wake();
	/* also used by semaphores, so leave none behind */
	SetSignal(0, SIGF_SINGLE);
	Permit();

	if (break_c)
		SetSignal(SIGBREAKF_CTRL_C, SIGBREAKF_CTRL_C);
	if (ret < 0)
		errno = ECHILD;
	else if (c) {
		if (status)
			*status = c->status;
		free(c);
	}
	return ret;
}

pid_t wait(int *status) {
	return waitpid(-1, status, 0);
}

/* A child runs in our code, so wait for it.  This runs after stdio closes the
   files, as the child may be reading from a pipe of ours.  */
void __exitspawn(void) {
	while (wait(NULL) > 0)
		;
}

ADD2EXIT(__exitspawn, -31);

int posix_spawn_file_actions_init(posix_spawn_file_actions_t *actions) {
	*actions = NULL;
	return 0;
}

int posix_spawn_file_actions_destroy(posix_spawn_file_actions_t *actions) {
	struct __posix_spawn_file_actions *a, *next;

	for (a = *actions; a; a = next) {
		next = a->next;
		free(a);
	}
	*actions = NULL;
	return 0;
}

static int add(posix_spawn_file_actions_t *actions, int type, int fd, int from, const char *path, int oflag) {
	struct __posix_spawn_file_actions *a;

	if (fd < 0 || from < 0)
		return EBADF;
	if (!(a = malloc(sizeof(*a) + strlen(path) + 1)))
		return ENOMEM;
	a->type = type;
	a->fd = fd;
	a->from = from;
	a->oflag = oflag;
	strcpy(a->path, path);
	a->next = *actions;
	*actions = a;
	return 0;
}

int posix_spawn_file_actions_addclose(posix_spawn_file_actions_t *actions, int fd) {
	return add(actions, CLOSE, fd, 0, "", 0);
}

int posix_spawn_file_actions_adddup2(posix_spawn_file_actions_t *actions, int fd, int newfd) {
	return add(actions, DUP2, newfd, fd, "", 0);
}

int posix_spawn_file_actions_addopen(posix_spawn_file_actions_t *actions, int fd, const char *path,
		int oflag, mode_t mode) {
	return add(actions, OPEN, fd, 0, path, oflag);
}
