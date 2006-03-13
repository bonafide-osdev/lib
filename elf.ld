/* The link script for ELF programs, which elfload starts (svn r657, r677).
   Kept like user-link.ld, for flat binaries the kernel starts. */
ENTRY(start)

PHDRS
{
	headers PT_PHDR PHDRS ;
	text PT_LOAD FILEHDR PHDRS ;
	data PT_LOAD ;
	bss PT_LOAD FLAGS (0x200006) ;
}

SECTIONS
{
	/* The usual ELF address, as svn r688 got from ld's own script */
	. = 0x08048000 + SIZEOF_HEADERS;
	.text :
	{
		*(.text)
		*(.text.*)
		*(.gnu.linkonce.t.*)
	} :text

	/* Code and data on separate pages (svn r662) */
	.rodata ALIGN(0x1000) :
	{
		*(.rodata)
		*(.rodata.*)
		*(.gnu.linkonce.r.*)
	}
	/* The data and bss, for phobos's garbage collector (svn r643) */
	start_of_data = . ;
	.data :	
	{
		/* C++ constructors and destructors: each list starts with its
		   length and ends with 0. Modern gcc puts them in .init_array and
		   .fini_array, older ones in .ctors and .dtors */
		__CTOR_LIST__ = .; LONG((__CTOR_END__ - __CTOR_LIST__) / 4 - 2) *(.init_array*) *(.ctors*) LONG(0) __CTOR_END__ = .;
		__DTOR_LIST__ = .; LONG((__DTOR_END__ - __DTOR_LIST__) / 4 - 2) *(.fini_array*) *(.dtors*) LONG(0) __DTOR_END__ = .;
		*(.data)
		*(.data.*)
		*(.gnu.linkonce.d.*)
	} :data
	/* Before edata: start.s clears from it to the end of its page */
	.jcr : { KEEP (*(.jcr)) }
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
		*(.bss)
		*(.bss.*)
		*(COMMON)
	} :bss
	end_of_bss = . ;
	end = . ;
	/DISCARD/ : { *(.eh_frame) *(.comment) *(.note*) }
}
