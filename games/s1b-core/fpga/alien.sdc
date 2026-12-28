create_clock -name CLK -period 20.000 [get_ports CLK]
derive_clock_uncertainty
set_false_path -from [get_ports {MD_SRSTFn BTN}]
# the reset reaches the logic only through this chain
set_false_path -to [get_registers {rst[0]}]

# from the 68000 core's own notes: the microcode address has two clocks
set_multicycle_path -start -setup -from [get_keepers {*fx68k:cpu|Ir[*]}] -to [get_keepers {*fx68k:cpu|microAddr[*]}] 2
set_multicycle_path -start -hold -from [get_keepers {*fx68k:cpu|Ir[*]}] -to [get_keepers {*fx68k:cpu|microAddr[*]}] 1
set_multicycle_path -start -setup -from [get_keepers {*fx68k:cpu|Ir[*]}] -to [get_keepers {*fx68k:cpu|nanoAddr[*]}] 2
set_multicycle_path -start -hold -from [get_keepers {*fx68k:cpu|Ir[*]}] -to [get_keepers {*fx68k:cpu|nanoAddr[*]}] 1
