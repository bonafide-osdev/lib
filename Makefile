# What newlib (a package of its own, in buildsys) doesn't have: the system calls,
# threads, malloc and how a program starts
C_CODE = malloc.c locks.c threads.c pthreads.c cstart.c syscalls.c \
	syscalls/dispatch.c syscalls/default.c syscalls/freestanding.c syscalls/malloc.c
ASM_CODE = threads_helper.s
# The startup code, which programs are linked with first (so it isn't in libuser.a)
ALL_OBJS += crt/start.o
CLEAN = libuser.a crt/start.o

all: $(OBJECTS) libuser.a crt/start.o

CFLAGS += -Iinclude $(LIBC_CFLAGS)

LIB_NAME = libuser

INSTALL_LIBS = libuser.a crt/start.o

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
	@cp elf.ld $(DESTDIR)/build/

install-dev: install-dev-extras

include $(BUILD_HELPERS)/Makefile.common
