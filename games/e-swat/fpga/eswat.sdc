create_clock -name CLK -period 20.000 [get_ports CLK]
derive_clock_uncertainty
set_false_path -from [get_ports {MD_SRSTFn BTN}]
# the reset reaches the logic only through this chain
set_false_path -to [get_registers {rst[0]}]
