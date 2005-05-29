SECTIONS
{
	/* Set here rather than on .magic, so the address holds whatever
	   .magic holds */
	/* Where the program goes, in the header (svn r686); the usual ELF
	   address since svn r687 */
	. = 0x8048000;
	start_addr = . ;
	.magic :
	{
		*(.magic)
	}
	.text :
	{
		*(.text)
		*(.text.*)
		*(.gnu.linkonce.t.*)
	}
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
	}
	/* Before edata: start.s clears from it to the end of its page */
	.jcr : { KEEP (*(.jcr)) }
	.got :
	{
		*(.got.plt*)
		*(.got*)
	}
	edata = . ;
	end_of_data = . ;
	.bss :
	{
		*(.bss)
		*(.bss.*)
		*(COMMON)
	}
	end_of_bss = . ;
	end = . ;
	/DISCARD/ : { *(.eh_frame) *(.comment) *(.note*) }
}
