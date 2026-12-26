/* The link script for ELF programs that use shared libraries, which loader finds from
   .dynamic. It's elf.ld with what they need */
ENTRY(start)

PHDRS
{
	headers PT_PHDR PHDRS ;
	text PT_LOAD FILEHDR PHDRS ;
	data PT_LOAD ;
	bss PT_LOAD FLAGS (0x200006) ;
	dynamic PT_DYNAMIC ;
}

SECTIONS
{
	/* The usual ELF address, as svn r688 got from ld's own script */
	. = 0x08048000 + SIZEOF_HEADERS;
	.hash : { *(.hash) } :text
	.dynsym : { *(.dynsym) }
	.dynstr : { *(.dynstr) }
	.rel.dyn : { *(.rel.dyn .rel.got .rel.bss .rel.data*) }
	.rela.dyn : { *(.rela.dyn .rela.got .rela.bss .rela.data*) }
	.rel.plt : { *(.rel.plt) }
	.rela.plt : { *(.rela.plt) }
	.plt : { *(.plt) *(.plt.*) }
	.text :
	{
		*(.text)
		*(.text.*)
		*(.gnu.linkonce.t.*)
	} :text

	.rodata :
	{
		*(.rodata)
		*(.rodata.*)
		*(.gnu.linkonce.r.*)
	}
	/* Code and data on separate pages, as loader makes all of a segment writable if any
	   of its pages has data in it */
	. = ALIGN(0x1000);
	/* The data and bss, for phobos's garbage collector (svn r643) */
	start_of_data = . ;
	.data :	
	{
		/* C++ constructors and destructors: lib's cstart.c calls
		   them. Modern gcc puts them in .init_array and
		   .fini_array, older ones in .ctors and .dtors */
		. = ALIGN(8);
		__CTOR_LIST__ = .; *(.init_array*) *(.ctors*) __CTOR_END__ = .;
		__DTOR_LIST__ = .; *(.fini_array*) *(.dtors*) __DTOR_END__ = .;
		*(.data)
		*(.data.*)
		*(.gnu.linkonce.d.*)
	} :data
	.dynamic : { *(.dynamic) } :data :dynamic
	/* Before edata: start.s clears from it to the end of its page */
	.jcr : { KEEP (*(.jcr)) } :data
	.got :
	{
		*(.got.plt*)
		*(.got*)
	}
	edata = . ;
	end_of_data = . ;

	/* On a page of its own: loader maps each segment's pages */
	. = ALIGN(0x1000);
	start_of_bss = . ;
	.bss :
	{
		*(.dynbss)
		*(.bss)
		*(.bss.*)
		*(COMMON)
	} :bss
	end_of_bss = . ;
	end = . ;
	/DISCARD/ : { *(.eh_frame) *(.comment) *(.note*) }
}
