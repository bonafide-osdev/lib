SECTIONS
{
	/* Set here rather than on .magic: ld drops an empty .magic (C++
	   programs have none) along with its address */
	. = 0x400000;
	.magic :
	{
		*(.magic)
	}
	/* A START_FILE without a .magic section (startcpp.o) is first on the
	   link line, so its header starts .text */
	.text :
	{
		*(.text)
		*(.text.*)
		*(.gnu.linkonce.t.*)
	}
	start_of_data = . ;
	.rodata :
	{
		*(.rodata)
		*(.rodata.*)
		*(.gnu.linkonce.r.*)
	}
	.data :	
	{
		/* C++ constructors and destructors: each list starts with its
		   length and ends with 0. Modern gcc puts them in .init_array and
		   .fini_array, older ones in .ctors and .dtors */
		_CTOR_LIST__ = .; LONG((_CTOR_END__ - _CTOR_LIST__) / 4 - 2) *(.init_array*) *(.ctors*) LONG(0) _CTOR_END__ = .;
		_DTOR_LIST__ = .; LONG((_DTOR_END__ - _DTOR_LIST__) / 4 - 2) *(.fini_array*) *(.dtors*) LONG(0) _DTOR_END__ = .;
		*(.data)
		*(.data.*)
		*(.gnu.linkonce.d.*)
	}
	/* Before end_of_data: start.s clears everything after it */
	.jcr : { KEEP (*(.jcr)) }
	.got :
	{
		*(.got.plt*)
		*(.got*)
	}
	end_of_data = . ;
	start_of_bss = . ;
	.bss :
	{
		*(.bss)
		*(.bss.*)
		*(COMMON)
	}
	end_of_bss = . ;
	/DISCARD/ : { *(.eh_frame) *(.comment) *(.note*) }
}
