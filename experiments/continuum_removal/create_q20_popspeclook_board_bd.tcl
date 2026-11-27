# Offline compact55 vector PS + DMA integration. Never programs hardware.
# Variant ABI differs from legacy; audit XSA, reset and driver before deployment.
if {![info exists ::env(Q20_VECTOR_VARIANT)] || $::env(Q20_VECTOR_VARIANT) ni {reference borrow}} {error "Q20_VECTOR_VARIANT must be reference or borrow"}
set divider cr_q20_divider_pipeline_shifttag.sv
if {$::env(Q20_VECTOR_VARIANT) eq "borrow"} {set divider cr_q20_divider_pipeline_radix4_borrow_candidate.sv}
foreach v {Q20_BD_OUT Q20_BOARD_REPO} {if {![info exists ::env($v)] || $::env($v) eq ""} {error "missing $v"}}
set out [file normalize $::env(Q20_BD_OUT)]
if {[file exists $out]} {error "output exists"}
set root [file dirname [file normalize [info script]]]
set_param board.repoPaths [list [file normalize $::env(Q20_BOARD_REPO)]]
create_project q20_board $out -part xc7z020clg400-1
set_property board_part digilentinc.com:arty-z7-20:part0:1.1 [current_project]
set sources [list cr_integer_u32_q20_fixed55_popspec_look_candidate.sv cr_q20_normalize_stream.sv $divider cr_q20_hullnormfuse_parallel.sv cr_q20_vector4_twodrain_drainfix_candidate.sv cr_q20_vector4_twodrain_experiment.sv cr_q20_compact55_vector2_experiment.sv cr_q20_compact55_vector2_packet_experiment.sv cr_q20_compact55_axil.sv cr_q20_compact55_vector2_board_experiment.sv cr_q20_compact55_vector2_board_adapter.v]
foreach f $sources {if {![file isfile [file join $root rtl $f]]} {error "missing RTL: $f"}}
foreach f $sources {add_files -norecurse [file join $root rtl $f]}
update_compile_order -fileset sources_1
create_bd_design system
create_bd_cell -type ip -vlnv xilinx.com:ip:processing_system7:* ps7
apply_bd_automation -rule xilinx.com:bd_rule:processing_system7 -config {make_external "FIXED_IO, DDR" apply_board_preset "1" Master "Disable" Slave "Disable"} [get_bd_cells ps7]
set_property -dict [list CONFIG.PCW_USE_M_AXI_GP0 {1} CONFIG.PCW_USE_S_AXI_HP0 {1} CONFIG.PCW_FPGA0_PERIPHERAL_FREQMHZ {100}] [get_bd_cells ps7]
create_bd_cell -type module -reference cr_q20_compact55_vector2_board_adapter accel
create_bd_cell -type ip -vlnv xilinx.com:ip:axi_dma:* dma
set_property -dict [list CONFIG.c_include_sg {0} CONFIG.c_sg_length_width {14} CONFIG.c_m_axi_mm2s_data_width {64} CONFIG.c_m_axi_s2mm_data_width {64} CONFIG.c_m_axis_mm2s_tdata_width {64} CONFIG.c_s_axis_s2mm_tdata_width {64}] [get_bd_cells dma]
create_bd_cell -type ip -vlnv xilinx.com:ip:smartconnect:* ctrl
set_property -dict [list CONFIG.NUM_SI {1} CONFIG.NUM_MI {3}] [get_bd_cells ctrl]
create_bd_cell -type ip -vlnv xilinx.com:ip:smartconnect:* memory
set_property -dict [list CONFIG.NUM_SI {2} CONFIG.NUM_MI {1}] [get_bd_cells memory]
create_bd_cell -type ip -vlnv xilinx.com:ip:proc_sys_reset:* reset
create_bd_cell -type ip -vlnv xilinx.com:ip:axi_gpio:* soft_reset
set_property -dict [list CONFIG.C_GPIO_WIDTH {1} CONFIG.C_ALL_OUTPUTS {1} CONFIG.C_DOUT_DEFAULT {0x00000001}] [get_bd_cells soft_reset]
create_bd_cell -type ip -vlnv xilinx.com:ip:util_vector_logic:* reset_gate
set_property -dict [list CONFIG.C_SIZE {1} CONFIG.C_OPERATION {and}] [get_bd_cells reset_gate]
connect_bd_net [get_bd_pins ps7/FCLK_CLK0] [get_bd_pins ps7/M_AXI_GP0_ACLK] [get_bd_pins ps7/S_AXI_HP0_ACLK] [get_bd_pins ctrl/aclk] [get_bd_pins memory/aclk] [get_bd_pins reset/slowest_sync_clk] [get_bd_pins accel/clk] [get_bd_pins dma/s_axi_lite_aclk] [get_bd_pins dma/m_axi_mm2s_aclk] [get_bd_pins dma/m_axi_s2mm_aclk] [get_bd_pins soft_reset/s_axi_aclk]
connect_bd_net [get_bd_pins ps7/FCLK_RESET0_N] [get_bd_pins reset/ext_reset_in]
connect_bd_net [get_bd_pins reset/peripheral_aresetn] [get_bd_pins ctrl/aresetn] [get_bd_pins memory/aresetn] [get_bd_pins soft_reset/s_axi_aresetn] [get_bd_pins reset_gate/Op1]
connect_bd_net [get_bd_pins soft_reset/gpio_io_o] [get_bd_pins reset_gate/Op2]
connect_bd_net [get_bd_pins reset_gate/Res] [get_bd_pins accel/rst_n] [get_bd_pins dma/axi_resetn]
connect_bd_intf_net [get_bd_intf_pins ps7/M_AXI_GP0] [get_bd_intf_pins ctrl/S00_AXI]
connect_bd_intf_net [get_bd_intf_pins ctrl/M00_AXI] [get_bd_intf_pins accel/S_AXI]
connect_bd_intf_net [get_bd_intf_pins ctrl/M01_AXI] [get_bd_intf_pins dma/S_AXI_LITE]
connect_bd_intf_net [get_bd_intf_pins ctrl/M02_AXI] [get_bd_intf_pins soft_reset/S_AXI]
connect_bd_intf_net [get_bd_intf_pins dma/M_AXI_MM2S] [get_bd_intf_pins memory/S00_AXI]
connect_bd_intf_net [get_bd_intf_pins dma/M_AXI_S2MM] [get_bd_intf_pins memory/S01_AXI]
connect_bd_intf_net [get_bd_intf_pins memory/M00_AXI] [get_bd_intf_pins ps7/S_AXI_HP0]
connect_bd_intf_net [get_bd_intf_pins dma/M_AXIS_MM2S] [get_bd_intf_pins accel/S_AXIS]
connect_bd_intf_net [get_bd_intf_pins accel/M_AXIS] [get_bd_intf_pins dma/S_AXIS_S2MM]
assign_bd_address
validate_bd_design
save_bd_design
set wrapper [make_wrapper -files [get_files system.bd] -top]
add_files -norecurse $wrapper
set_property top system_wrapper [current_fileset]
update_compile_order -fileset sources_1
generate_target all [get_files system.bd]
set f [open [file join $out address_map.txt] w]
foreach seg [get_bd_addr_segs -of_objects [get_bd_addr_spaces ps7/Data]] {puts $f "$seg [get_property OFFSET $seg] [get_property RANGE $seg]"}
close $f
puts "Q20_VECTOR_BD_VALIDATED variant=$::env(Q20_VECTOR_VARIANT) $out"
