ENTRY(start)

PHDRS
{
	headers PT_PHDR PHDRS ;
	text PT_LOAD FILEHDR PHDRS ;
	data PT_LOAD ;
/*	This is included in cd_size - I'm not sure if it's safe not to
	increase cd_size for a stack segment
	stack PT_LOAD FLAGS (0x100006) ; */
	bss PT_LOAD FLAGS (0x200006) ;
}

SECTIONS
{
	. = 0x400000 + SIZEOF_HEADERS;
	.text :
	{
		*(.text)
		*(.gnu.linkonce.t.*)
	} :text

	.rodata ALIGN(0x1000) :
	{
		*(.rodata)
		*(.rodata.*)
		*(.gnu.linkonce.r.*)
	}
	.data :	
	{
		 __CTOR_LIST__ = .; LONG((__CTOR_END__ - __CTOR_LIST__) / 4 - 2) *(.ctors) LONG(0) __CTOR_END__ = .;
		__DTOR_LIST__ = .; LONG((__DTOR_END__ - __DTOR_LIST__) / 4 - 2) *(.dtors) LONG(0) __DTOR_END__ = .; 
		*(.data)
                *(.gnu.linkonce.d.*)
	} :data
	edata = . ;
	.jcr            : { KEEP (*(.jcr)) }
	.got :
	{
		*(.got.plt*)
		*(.got*)
	}
	
	/* Linker voodoo! We're creating a (hopefully) empty stack section & putting it in it's own phdr */
/*	start_of_stack = . ;
	.stack : {
		stack = .;
		. += 0x4000;
	} :stack
	end_of_stack = .; */
	
	start_of_bss = . ;
	.bss :
	{
		*(.bss)
		*(COMMON)
	} :bss
	end = . ;
}
