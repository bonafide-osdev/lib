# What newlib (a package of its own, in buildsys) doesn't have: the system calls,
# threads, malloc and how a program starts
C_CODE = malloc.c locks.c dma.c threads.c pthreads.c cstart.c program_io.c children.c libraries.c shared.c syscalls.c \
	syscalls/dispatch.c syscalls/default.c syscalls/freestanding.c syscalls/files.c syscalls/pipes.c \
	syscalls/directory.c syscalls/links.c syscalls/signals.c syscalls/unix.c syscalls/malloc.c
ASM_CODE = threads_helper.s
# The startup code, which programs are linked with first (so it isn't in libuser.a)
ALL_OBJS += crt/start.o
CLEAN = libuser.a crt/start.o

all: $(OBJECTS) libuser.a crt/start.o

CFLAGS += -Iinclude $(LIBC_CFLAGS)

LIB_NAME = libuser

# libc.so is this, without how a program starts (which each has its own of), and all of
# newlib's libc. (libm isn't in it: programs that use it have what they need of it)
SHARED_LIB = libc
SHARED_OBJECTS = $(filter-out cstart.o,$(OBJECTS))

INSTALL_LIBS = libuser.a crt/start.o cstart.o

# This one has special options for the moment
# (it apparently needs loads of optimisations to
# go at any speed)
#
# malloc.c is Doug Lea's public domain malloc, kept as it was imported: its
# own DEBUG (internal consistency checks, which need assert.h) is not the
# system's DEBUG, and the warnings below come from its deliberate
# fall-through and style rather than from bugs.
MALLOC_CFLAGS = $(filter-out -DDEBUG,$(CFLAGS)) -DDEBUG=0 \
	-Wno-implicit-fallthrough -Wno-unused-parameter -Wno-sign-compare \
	-Wno-unused-value

malloc.o : malloc.c
	@echo Compiling $(<)...
	$(Q)$(GCC) -c $(<) -o $(@) -MD -MP -MF $(@:.o=.deps) $(MALLOC_CFLAGS) -O3

# Install every header, keeping subdirectories such as include/net
install-dev-extras:
	@mkdir -p $(DESTDIR)/include
	@cp -R include/. $(DESTDIR)/include/
	@mkdir -p $(DESTDIR)/build/
	@cp Makefile.user $(DESTDIR)/build/
	@cp elf.ld elf-shared.ld $(DESTDIR)/build/

install-dev: install-dev-extras

include $(BUILD_HELPERS)/Makefile.common

# What isn't in libc.so: nothing's in newlib's malloc (it's ours), pthreads.c has
# __getreent, and the others need what BFOS doesn't have (such as fork and signals).
# With libuser.a, a program that used those didn't link. (libauth has system.) stack_protector has a
# constructor, which loader can't run for a library, and nothing's built to use it
NOT_SHARED = callocr cfreer freer malignr mallinfor mallocr malloptr mallstatsr msizer pvallocr reallocr vallocr \
	getreent stack_protector \
	init fini sysfork sysexecve syswait syssbrk sysgetentropy rename rpmatch system \
	ndbm hash hash_bigkey hash_buf hash_page $(ONLY_PORTED) \
	closedir dirfd readdir readdir_r opendir rewinddir seekdir telldir sleep usleep isatty _isatty \
	execl execle execlp execv execve execvp popen posix_spawn wordexp wordfree \
	getcwd getlogin getpass getpwent getut sigset ttyname ttyname_r
# Only programs from somewhere else want these, and some need libvfs (see tools/posix in buildsys)
ONLY_PORTED = regcomp regexec regerror regfree collate collcmp fnmatch glob scandir ftw nftw

libc-shared.a: $(STAGING)/lib/libc.a Makefile
	$(Q)cp $(<) $(@)
	$(Q)$(AR) d $(@) $(NOT_SHARED:%=libc_a-%.o)

CLEAN += libc-shared.a
SHARED_LDOPTS = --whole-archive libc-shared.a --no-whole-archive $(shell $(GCC) -print-libgcc-file-name)
libc.so: libc-shared.a
# (programs from somewhere else use it too: see tools/posix in buildsys)
ifeq ($(SHARED_LIBS),1)
INSTALL_LIBS += libc-shared.a
endif
