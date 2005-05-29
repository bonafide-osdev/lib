; The header the kernel reads from the programs it starts (svn r657 moved it
; out of start.s: elfload reads ELF programs' headers instead)
segment .magic

extern start
extern edata
extern end
extern start_addr

dd 'BFOS'
dd 'APPL'
dd 0 - 'BFOS' - 'APPL'
dd start_addr
dd edata
dd end
dd start
