C_CODE = os.c string.c strdup.c malloc.c locks.c threads.c print.c auth.c vfs.c getchar.c dma.c stdio.c errno.c stdlib.c complex.c fenv.c time.c elfload.c unistd.c constructors.c

# start.o and startbin.o are not in libuser.a: programs, C and C++, link
# them first (startbin.o has the header for programs the kernel starts)
ASM_CODE = threads_helper.s setjmp.s ipc.s
ALL_OBJS += start.o startbin.o
CLEAN = libuser.a start.o startbin.o

all: $(OBJECTS) libuser.a start.o startbin.o

CFLAGS += -Iinclude

LIB_NAME = libuser

INSTALL_LIBS = libuser.a start.o startbin.o

# This one has special options for the moment
# (it apparently needs loads of optimisations to
# go at any speed)
#
# malloc.c is Doug Lea's public domain malloc, kept as it was imported: its
# own DEBUG (internal consistency checks, which need assert.h) is not the
# system's DEBUG, and the warnings below come from its deliberate
# fall-through and K&R style rather than from bugs.
MALLOC_CFLAGS = $(filter-out -DDEBUG,$(CFLAGS)) -DDEBUG=0 \
	-Wno-implicit-fallthrough -Wno-unused-parameter -Wno-sign-compare

malloc.o : malloc.c
	@echo Compiling $(<)...
	$(Q)$(GCC) -c $(<) -o $(@) $(MALLOC_CFLAGS) -O3

# Install every header, keeping subdirectories such as include/net
install-dev-extras:
	@mkdir -p $(DESTDIR)/include
	@cp -R include/. $(DESTDIR)/include/
	@mkdir -p $(DESTDIR)/build/
	@cp Makefile.user $(DESTDIR)/build/
	@cp user-link.ld elf.ld $(DESTDIR)/build/

install-dev: install-dev-extras

include $(BUILD_HELPERS)/Makefile.common
