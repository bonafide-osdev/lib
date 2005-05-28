// A copy of the kernel's include/section_t.h: keep the two the same
#ifndef section_t_h
#define section_t_h

typedef struct section_s {
	unsigned char *virt_start;	/* Where it will start in the process' address space */
	unsigned char *real_start;	/* Where it starts in elfload's address space */
	unsigned int size;		/* Size */
	
	struct section_s *next;		/* Next in the list */
} section_t;

#endif
