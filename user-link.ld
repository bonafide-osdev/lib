SECTIONS
{
	.magic 0x400000 :
	{
		*(.magic)
	}
	.text :
	{
		*(.text)
	}
	.rodata :
	{
		*(.rodata)
		*(.rodata.*)
		*(.gnu.linkonce.r.*)
	}
	.data :	
	{
		*(.data)
	}
	end_of_data = . ;
	.bss :
	{
		*(.bss)
		*(COMMON)
	}
	end_of_bss = . ;
}
