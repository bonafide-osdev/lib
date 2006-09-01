# (not built: block.c dma.c elfload.c vfs.c, which need the old IPC)
C_CODE = string.c strdup.c malloc.c locks.c threads.c stdio.c doprintf.c sprintf.c cfileio.c assert.c stdlib.c complex.c fenv.c errno.c time.c unistd.c cstart.c
ASM_CODE = threads_helper.s setjmp.s
ALL_OBJS += startbin.o
CLEAN = libuser.a startbin.o

all: $(OBJECTS) libuser.a startbin.o

# (the system calls are libos's, from svn r1080)
CFLAGS += -Iinclude -I$(STAGING)/include

LIB_NAME = libuser

INSTALL_LIBS = libuser.a startbin.o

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
