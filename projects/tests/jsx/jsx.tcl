# openMSX script: a JSX or JSX-C controller in the two joystick ports, for
# jsx.rom. The program writes the ID of the device in the port 2Eh (bit 7:
# JSX-C).
#
# The device has a counter: the byte 0 is its ID, then its axes and rows.
#   JSX    the pin 8 LOW resets it; the next byte comes when the pin 6 gets
#          HIGH with the pin 8 HIGH
#   JSX-C  the pin 8 LOW for 0.5 ms resets it; the next byte comes when the
#          pin 8 gets HIGH

set jsx_installed 0
set jsx_id 0
set jsx_c 0
set jsx_latch 0
set jsx_r15 0
array set jsx_count {0 -1 1 -1}
array set jsx_low {0 0 1 0}

# After each IN A,(A2h) of the program: the byte of the device in A
proc jsx_install {} {
	for {set a 0x4000} {$a < 0xBFFE} {incr a} {
		if {[debug read memory $a] == 0xDB && [debug read memory [expr {$a + 1}]] == 0xA2} {
			debug set_bp [expr {$a + 2}] {} {if {$::jsx_latch == 14} {reg A [jsx_byte]}}
		}
	}
	set ::jsx_installed 1
}

proc jsx_connect {value} {
	if {!$::jsx_installed} {jsx_install}
	set ::jsx_c [expr {$value >> 7}]
	set ::jsx_id [expr {$value & 0x3F}]
	array set ::jsx_count {0 -1 1 -1}
}

# R#15: pins 6 and 8 of the port 1 are the bits 0 and 4, the ones of the port 2
# the bits 2 and 5
proc jsx_pins {value} {
	foreach {port b6 b8} {0 0 4 1 2 5} {
		set old6 [expr {$::jsx_r15 >> $b6 & 1}]
		set old8 [expr {$::jsx_r15 >> $b8 & 1}]
		set new6 [expr {$value >> $b6 & 1}]
		set new8 [expr {$value >> $b8 & 1}]
		if {$::jsx_c} {
			if {$old8 && !$new8} {set ::jsx_low($port) [machine_info time]}
			if {!$old8 && $new8} {
				if {[machine_info time] - $::jsx_low($port) > 0.0005} {set ::jsx_count($port) -1}
				incr ::jsx_count($port)
			}
		} elseif {!$new8} {
			set ::jsx_count($port) -1
		} elseif {!$old6 && $new6} {
			incr ::jsx_count($port)
		}
	}
	set ::jsx_r15 $value
}

proc jsx_byte {} {
	set k $::jsx_count([expr {$::jsx_r15 >> 6 & 1}])
	if {$k < 0} {return 0x3F}
	if {$k == 0} {return $::jsx_id}
	expr {($k * 7 + $::jsx_id) & 0x3F}
}

debug set_watchpoint write_io 0xA0 {} {set ::jsx_latch $::wp_last_value}
debug set_watchpoint write_io 0xA1 {} {if {$::jsx_latch == 15} {jsx_pins $::wp_last_value}}
debug set_watchpoint write_io 0x2E {} {jsx_connect $::wp_last_value}
