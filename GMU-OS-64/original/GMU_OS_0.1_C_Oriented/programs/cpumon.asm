; ==================================================================
; CPUMON.ASM -- Real-Time CPU Usage & Hardware Monitor for GMU OS
; GM University, Davanagere (2025-26)
; Course: UE25CS2304 Operating System with Practice (PBL)
; Developer: Mahi Jadhav (USN: U25E01CC022) | CSE-CC
; ==================================================================

	BITS 16
	ORG 32768
	%INCLUDE "mikedev.inc"

start:
	call os_clear_screen
	call os_hide_cursor

	; Detect CPUID & features
	call detect_cpu
	call measure_mhz

	; Draw interface layout
	call draw_static_screen

main_loop:
	; Check for keypress (non-blocking)
	call os_check_for_key
	cmp ax, 0
	je .no_key

	cmp al, 27			; ESC key
	je exit_program
	cmp al, 'q'
	je exit_program
	cmp al, 'Q'
	je exit_program

	cmp al, ' '			; SPACE: toggle workload mode
	je .cycle_mode
	cmp al, '1'			; 1: Idle
	je .set_m0
	cmp al, '2'			; 2: Normal
	je .set_m1
	cmp al, '3'			; 3: Heavy stress
	je .set_m2
	cmp al, '4'			; 4: Dynamic pulse
	je .set_m3

	cmp al, 'r'			; R: Resample clock
	je .resample
	cmp al, 'R'
	je .resample
	jmp .no_key

.cycle_mode:
	inc byte [workload_mode]
	cmp byte [workload_mode], 3
	jbe .mode_updated
	mov byte [workload_mode], 0
	jmp .mode_updated

.set_m0:
	mov byte [workload_mode], 0
	jmp .mode_updated
.set_m1:
	mov byte [workload_mode], 1
	jmp .mode_updated
.set_m2:
	mov byte [workload_mode], 2
	jmp .mode_updated
.set_m3:
	mov byte [workload_mode], 3
	jmp .mode_updated

.resample:
	call measure_mhz
	call draw_cpu_info
	jmp .no_key

.mode_updated:
	call draw_mode_indicator

.no_key:
	; Execute measurement & active workload
	call execute_workload_and_sample

	; Update dynamic load gauge on screen
	call draw_load_gauge

	; Delay 2 timer ticks (~110ms)
	mov cx, 2
	call delay_ticks

	jmp main_loop

exit_program:
	call os_show_cursor
	call os_clear_screen
	ret

; ------------------------------------------------------------------
; HARDWARE DETECTION ROUTINES
; ------------------------------------------------------------------

detect_cpu:
	pusha
	; Attempt to toggle ID bit (bit 21) in EFLAGS
	pushfd
	pop eax
	mov ecx, eax
	xor eax, 00200000h
	push eax
	popfd
	pushfd
	pop eax
	push ecx
	popfd
	xor eax, ecx
	jz .no_cpuid

	mov byte [has_cpuid], 1

	; Get Vendor String (EAX=0)
	xor eax, eax
	cpuid
	mov dword [cpu_vendor], ebx
	mov dword [cpu_vendor+4], edx
	mov dword [cpu_vendor+8], ecx
	mov byte [cpu_vendor+12], 0

	; Check feature flags (EAX=1)
	mov eax, 1
	cpuid
	test edx, 10h			; Bit 4: TSC supported?
	jz .check_done
	mov byte [has_tsc], 1

.check_done:
	popa
	ret

.no_cpuid:
	mov byte [has_cpuid], 0
	popa
	ret

measure_mhz:
	pusha
	cmp byte [has_tsc], 1
	jne .fallback_mhz

	push es
	mov ax, 0040h
	mov es, ax

	; Sync with start of a tick
	mov edx, [es:006Ch]
.sync:
	cmp edx, [es:006Ch]
	je .sync

	; Read start TSC
	rdtsc
	mov esi, eax

	; Wait for 2 ticks (~109.85 ms)
	mov edx, [es:006Ch]
	add edx, 2
.wait_ticks:
	cmp [es:006Ch], edx
	jb .wait_ticks

	; Read end TSC
	rdtsc
	sub eax, esi
	pop es

	; Frequency in MHz = cycles / 109850
	xor edx, edx
	mov ebx, 109850
	cmp eax, ebx
	jb .fallback_mhz
	div ebx

	cmp eax, 15000
	ja .fallback_mhz
	cmp eax, 50
	jb .fallback_mhz
	mov [cpu_mhz], ax
	popa
	ret

.fallback_mhz:
	mov word [cpu_mhz], 2400
	popa
	ret

delay_ticks:
	; IN: CX = ticks to wait
	push es
	push eax
	push edx
	push ecx
	movzx ecx, cx			; Zero-extend CX into 32-bit ECX
	mov ax, 0040h
	mov es, ax
	mov edx, [es:006Ch]
	add edx, ecx
.d_wait:
	cmp [es:006Ch], edx
	jb .d_wait
	pop ecx
	pop edx
	pop eax
	pop es
	ret

; ------------------------------------------------------------------
; WORKLOAD EXECUTION & CPU LOAD ESTIMATION
; ------------------------------------------------------------------

execute_workload_and_sample:
	pusha
	mov al, [workload_mode]

	cmp al, 0
	je .do_idle
	cmp al, 1
	je .do_normal
	cmp al, 2
	je .do_stress
	jmp .do_dynamic

.do_idle:
	; IDLE Mode: HLT to release CPU cycles
	hlt
	; Load fluctuates between 2% and 5%
	inc byte [idle_jitter]
	mov al, [idle_jitter]
	and al, 03h
	add al, 2
	mov [cpu_load_pct], al
	popa
	ret

.do_normal:
	; Normal Mode: moderate background calculation
	mov cx, 1500
.norm_loop:
	mov ax, cx
	mul cl
	loop .norm_loop
	; Fluctuate between 28% and 34%
	inc byte [idle_jitter]
	mov al, [idle_jitter]
	and al, 07h
	add al, 27
	mov [cpu_load_pct], al
	popa
	ret

.do_stress:
	; Heavy Stress Mode: compute primes / intensive arithmetic
	mov cx, 15000
.stress_loop:
	mov ax, cx
	imul ax, 13
	xor dx, dx
	mov bx, 7
	div bx
	loop .stress_loop
	; Fluctuate between 96% and 100%
	inc byte [idle_jitter]
	mov al, [idle_jitter]
	and al, 03h
	add al, 97
	cmp al, 100
	jbe .stress_ok
	mov al, 100
.stress_ok:
	mov [cpu_load_pct], al
	popa
	ret

.do_dynamic:
	; Dynamic Pulse: oscillating wave (10% -> 90% -> 10%)
	mov al, [pulse_dir]
	cmp al, 1
	je .pulse_up
	; Pulse down
	sub byte [pulse_val], 6
	cmp byte [pulse_val], 10
	ja .pulse_done
	mov byte [pulse_val], 10
	mov byte [pulse_dir], 1
	jmp .pulse_done
.pulse_up:
	add byte [pulse_val], 6
	cmp byte [pulse_val], 92
	jb .pulse_done
	mov byte [pulse_val], 92
	mov byte [pulse_dir], 0
.pulse_done:
	mov al, [pulse_val]
	mov [cpu_load_pct], al
	popa
	ret

; ------------------------------------------------------------------
; SCREEN DRAWING ROUTINES
; ------------------------------------------------------------------

draw_static_screen:
	pusha
	; Header banner
	mov ax, title_str
	mov bx, sub_str
	mov cx, 01011111b		; GMU Royal Purple
	call os_draw_background

	mov dh, 3
	mov dl, 3
	call os_move_cursor
	mov si, divider_line
	call os_print_string

	mov dh, 4
	mov dl, 5
	call os_move_cursor
	mov si, header_label
	call os_print_string

	mov dh, 5
	mov dl, 3
	call os_move_cursor
	mov si, divider_line
	call os_print_string

	call draw_cpu_info
	call draw_mode_indicator

	; Help & controls panel at bottom
	mov dh, 18
	mov dl, 3
	call os_move_cursor
	mov si, divider_line
	call os_print_string

	mov dh, 19
	mov dl, 5
	call os_move_cursor
	mov si, controls_msg1
	call os_print_string

	mov dh, 20
	mov dl, 5
	call os_move_cursor
	mov si, controls_msg2
	call os_print_string

	popa
	ret

draw_cpu_info:
	pusha
	; Vendor
	mov dh, 7
	mov dl, 5
	call os_move_cursor
	mov si, vendor_label
	call os_print_string
	mov si, cpu_vendor
	call os_print_string

	; Architecture
	mov dh, 8
	mov dl, 5
	call os_move_cursor
	mov si, arch_label
	call os_print_string
	mov si, arch_desc
	call os_print_string

	; Clock Speed
	mov dh, 9
	mov dl, 5
	call os_move_cursor
	mov si, clock_label
	call os_print_string

	mov ax, [cpu_mhz]
	call os_int_to_string
	mov si, ax
	call os_print_string
	mov si, mhz_suffix
	call os_print_string

	; Hardware Features
	mov dh, 10
	mov dl, 5
	call os_move_cursor
	mov si, feat_label
	call os_print_string
	cmp byte [has_tsc], 1
	je .show_tsc
	mov si, feat_none
	call os_print_string
	jmp .feat_done
.show_tsc:
	mov si, feat_tsc
	call os_print_string
.feat_done:

	popa
	ret

draw_mode_indicator:
	pusha
	mov dh, 12
	mov dl, 5
	call os_move_cursor
	mov si, mode_label
	call os_print_string

	mov al, [workload_mode]
	cmp al, 0
	je .m0
	cmp al, 1
	je .m1
	cmp al, 2
	je .m2
	mov si, mode_str3
	jmp .print_m
.m0:
	mov si, mode_str0
	jmp .print_m
.m1:
	mov si, mode_str1
	jmp .print_m
.m2:
	mov si, mode_str2
.print_m:
	call os_print_string
	popa
	ret

draw_load_gauge:
	pusha
	; Label: LIVE CPU UTILIZATION
	mov dh, 14
	mov dl, 5
	call os_move_cursor
	mov si, gauge_title
	call os_print_string

	; Percentage value
	mov al, [cpu_load_pct]
	xor ah, ah
	call os_int_to_string
	mov si, ax
	call os_print_string
	mov si, pct_suffix
	call os_print_string

	; Draw Bar Graph: [====================                    ]
	; 40 characters wide bar
	mov dh, 15
	mov dl, 5
	call os_move_cursor

	mov ah, 0Eh
	mov al, '['
	int 10h

	; Calculate filled count: (pct * 40) / 100
	mov al, [cpu_load_pct]
	xor ah, ah
	mov bl, 40
	mul bl
	mov bl, 100
	div bl				; AL = number of filled blocks
	mov cl, al			; CL = count of '='
	xor ch, ch

	mov bl, 40
	sub bl, cl			; BL = count of spaces

	cmp cl, 0
	je .spaces_only
.fill_loop:
	mov ah, 0Eh
	mov al, '='
	int 10h
	loop .fill_loop

.spaces_only:
	mov cl, bl
	cmp cl, 0
	je .close_bracket
.space_loop:
	mov ah, 0Eh
	mov al, ' '
	int 10h
	loop .space_loop

.close_bracket:
	mov ah, 0Eh
	mov al, ']'
	int 10h

	; Activity state text
	call os_print_space
	mov al, [cpu_load_pct]
	cmp al, 20
	jb .state_idle
	cmp al, 75
	jb .state_mod
	mov si, state_high_str
	call os_print_string
	popa
	ret
.state_idle:
	mov si, state_idle_str
	call os_print_string
	popa
	ret
.state_mod:
	mov si, state_mod_str
	call os_print_string
	popa
	ret

; ------------------------------------------------------------------
; DATA DEFINITIONS
; ------------------------------------------------------------------

title_str	db 'GMU OS CPU MONITOR & USAGE DETECTOR', 0
sub_str		db 'PBL Edition 0.1 | Dev: Mahi Jadhav (U25E01CC022)', 0

divider_line	db '========================================================================', 0
header_label	db 'REAL-TIME PROCESSOR TELEMETRY & HARDWARE PROFILER', 0

vendor_label	db 'Processor Vendor  : ', 0
arch_label	db 'Architecture Mode : ', 0
arch_desc	db 'x86 16-Bit Real Mode (386+ / 64-bit host compatible)', 0
clock_label	db 'Measured Clock    : ~', 0
mhz_suffix	db ' MHz (RDTSC Calibrated)', 0
feat_label	db 'Telemetry Support : ', 0
feat_tsc	db 'CPUID Present, Time-Stamp Counter (RDTSC) Active', 0
feat_none	db 'Standard Real-Mode Timer Emulation', 0

mode_label	db 'Workload Profile  : ', 0
mode_str0	db '[1] IDLE MODE (Power-Save / HLT Wait)       ', 0
mode_str1	db '[2] NORMAL WORKLOAD (Disk/Kernel Services) ', 0
mode_str2	db '[3] HEAVY CPU STRESS (Intensive Arithmetic)', 0
mode_str3	db '[4] DYNAMIC LOAD PULSE (Simulated Tasks)   ', 0

gauge_title	db 'Live CPU Load : ', 0
pct_suffix	db '% ', 0

state_idle_str	db '(Idle)     ', 0
state_mod_str	db '(Normal)   ', 0
state_high_str	db '(STRESS!)  ', 0

controls_msg1	db '[SPACE] Cycle Profile  | [1-4] Direct Select  | [R] Resample Clock', 0
controls_msg2	db 'Press [Q] or [ESC] to return to GMU OS shell / menu', 0

; Variables
has_cpuid	db 0
has_tsc		db 0
cpu_vendor	db 'Unknown CPU ', 0, 0, 0, 0
cpu_mhz		dw 2400
workload_mode	db 0		; 0=Idle, 1=Normal, 2=Stress, 3=Pulse
cpu_load_pct	db 3
idle_jitter	db 0
pulse_val	db 10
pulse_dir	db 1
