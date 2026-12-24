// The parts of the ELF format (System V ABI, ELF-32 and ELF-64) that bfos uses, written
// from the specification (svn shared glibc's elf.h here)
#ifndef elf_h
#define elf_h

#include "sys/types.h"

typedef u32 Elf32_Addr;
typedef u16 Elf32_Half;
typedef u32 Elf32_Off;
typedef s32 Elf32_Sword;
typedef u32 Elf32_Word;

typedef u64 Elf64_Addr;
typedef u16 Elf64_Half;
typedef u64 Elf64_Off;
typedef u32 Elf64_Word;
typedef u64 Elf64_Xword;

#define EI_NIDENT	16

// e_ident indices and values
#define EI_MAG0		0
#define EI_MAG1		1
#define EI_MAG2		2
#define EI_MAG3		3
#define EI_CLASS	4
#define EI_DATA		5
#define EI_VERSION	6

#define ELFMAG0		0x7f
#define ELFMAG1		'E'
#define ELFMAG2		'L'
#define ELFMAG3		'F'

#define ELFCLASS32	1
#define ELFCLASS64	2
#define ELFDATA2LSB	1

#define EV_CURRENT	1

// e_type
#define ET_EXEC		2
#define ET_DYN		3	// (a shared library)

// e_machine
#define EM_386		3
#define EM_X86_64	62

typedef struct {
	unsigned char e_ident[EI_NIDENT];
	Elf32_Half e_type;
	Elf32_Half e_machine;
	Elf32_Word e_version;
	Elf32_Addr e_entry;
	Elf32_Off e_phoff;
	Elf32_Off e_shoff;
	Elf32_Word e_flags;
	Elf32_Half e_ehsize;
	Elf32_Half e_phentsize;
	Elf32_Half e_phnum;
	Elf32_Half e_shentsize;
	Elf32_Half e_shnum;
	Elf32_Half e_shstrndx;
} Elf32_Ehdr;

typedef struct {
	unsigned char e_ident[EI_NIDENT];
	Elf64_Half e_type;
	Elf64_Half e_machine;
	Elf64_Word e_version;
	Elf64_Addr e_entry;
	Elf64_Off e_phoff;
	Elf64_Off e_shoff;
	Elf64_Word e_flags;
	Elf64_Half e_ehsize;
	Elf64_Half e_phentsize;
	Elf64_Half e_phnum;
	Elf64_Half e_shentsize;
	Elf64_Half e_shnum;
	Elf64_Half e_shstrndx;
} Elf64_Ehdr;

// p_type
#define PT_NULL		0
#define PT_LOAD		1
#define PT_DYNAMIC	2
#define PT_INTERP	3
#define PT_NOTE		4
#define PT_SHLIB	5
#define PT_PHDR		6
#define PT_TLS		7	// (variables that each thread has)
#define PT_GNU_EH_FRAME	0x6474e550
#define PT_GNU_RELRO	0x6474e552
#define PT_GNU_PROPERTY	0x6474e553
#define PT_GNU_STACK	0x6474e551	// (whether the stack is executable)

// p_flags
#define PF_X		1
#define PF_W		2
#define PF_R		4

typedef struct {
	Elf32_Word p_type;
	Elf32_Off p_offset;
	Elf32_Addr p_vaddr;
	Elf32_Addr p_paddr;
	Elf32_Word p_filesz;
	Elf32_Word p_memsz;
	Elf32_Word p_flags;
	Elf32_Word p_align;
} Elf32_Phdr;

typedef struct {
	Elf64_Word p_type;
	Elf64_Word p_flags;
	Elf64_Off p_offset;
	Elf64_Addr p_vaddr;
	Elf64_Addr p_paddr;
	Elf64_Xword p_filesz;
	Elf64_Xword p_memsz;
	Elf64_Xword p_align;
} Elf64_Phdr;

// What a dynamic segment has
typedef struct {
	Elf32_Sword d_tag;
	Elf32_Word d_val; // (or an address)
} Elf32_Dyn;

typedef struct {
	s64 d_tag;
	Elf64_Xword d_val;
} Elf64_Dyn;

// d_tag
#define DT_NULL		0
#define DT_NEEDED	1	// the name of a library
#define DT_PLTRELSZ	2
#define DT_HASH		4
#define DT_STRTAB	5
#define DT_SYMTAB	6
#define DT_RELA		7
#define DT_RELASZ	8
#define DT_STRSZ	10
#define DT_INIT		12
#define DT_REL		17
#define DT_RELSZ	18
#define DT_JMPREL	23
#define DT_INIT_ARRAY	25
#define DT_FINI_ARRAY	26
#define DT_INIT_ARRAYSZ	27
#define DT_FINI_ARRAYSZ	28
#define DT_RELR		36	// (packed)

typedef struct {
	Elf32_Word st_name;
	Elf32_Addr st_value;
	Elf32_Word st_size;
	unsigned char st_info;
	unsigned char st_other;
	Elf32_Half st_shndx;
} Elf32_Sym;

typedef struct {
	Elf64_Word st_name;
	unsigned char st_info;
	unsigned char st_other;
	Elf64_Half st_shndx;
	Elf64_Addr st_value;
	Elf64_Xword st_size;
} Elf64_Sym;

#define SHN_UNDEF	0
#define SHN_ABS		0xfff1
#define ELF_ST_BIND(info) ((info) >> 4)
#define STB_LOCAL	0
#define STB_WEAK	2

typedef struct {
	Elf32_Addr r_offset;
	Elf32_Word r_info;
} Elf32_Rel;

typedef struct {
	Elf64_Addr r_offset;
	Elf64_Xword r_info;
	s64 r_addend;
} Elf64_Rela;

// r_info's types
#define R_386_NONE	0
#define R_386_32	1
#define R_386_PC32	2
#define R_386_COPY	5
#define R_386_GLOB_DAT	6
#define R_386_JMP_SLOT	7
#define R_386_RELATIVE	8

#define R_X86_64_NONE	0
#define R_X86_64_64	1
#define R_X86_64_COPY	5
#define R_X86_64_GLOB_DAT 6
#define R_X86_64_JUMP_SLOT 7
#define R_X86_64_RELATIVE 8

// What programs for this machine have. (x86's relocations have what to add where
// the result goes)
#ifdef __x86_64__
#define ELFCLASS_OURS ELFCLASS64
#define EM_OURS EM_X86_64
typedef Elf64_Ehdr Elf_Ehdr;
typedef Elf64_Phdr Elf_Phdr;
typedef Elf64_Dyn Elf_Dyn;
typedef Elf64_Sym Elf_Sym;
typedef Elf64_Rela Elf_Reloc;
#define DT_RELOC DT_RELA
#define DT_OTHER_RELOC DT_REL
#define DT_RELOCSZ DT_RELASZ
#define ELF_R_SYM(info) ((u32)((info) >> 32))
#define ELF_R_TYPE(info) ((u32)(info))
#else
#define ELFCLASS_OURS ELFCLASS32
#define EM_OURS EM_386
typedef Elf32_Ehdr Elf_Ehdr;
typedef Elf32_Phdr Elf_Phdr;
typedef Elf32_Dyn Elf_Dyn;
typedef Elf32_Sym Elf_Sym;
typedef Elf32_Rel Elf_Reloc;
#define DT_RELOC DT_REL
#define DT_OTHER_RELOC DT_RELA
#define DT_RELOCSZ DT_RELSZ
#define ELF_R_SYM(info) ((info) >> 8)
#define ELF_R_TYPE(info) ((info) & 0xff)
#endif

#endif
