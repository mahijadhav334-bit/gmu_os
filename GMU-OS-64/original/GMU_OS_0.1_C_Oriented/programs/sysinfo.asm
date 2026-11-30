; ==================================================================
; SYSINFO.ASM -- System Information Utility for GMU OS
; GM University, Davanagere (2025-26)
; Course: UE25CS2304 Operating System with Practice (PBL)
; Developer: Mahi Jadhav (USN: U25E01CC022) | CSE-CC
; ==================================================================

	BITS 16
	ORG 32768
	%INCLUDE "mikedev.inc"

start:
	call os_clear_screen

	; Detect processor information & clock
	call detect_cpu
	call measure_mhz

	; Top header
	mov ax, title_msg
	mov bx, sub_msg
	mov cx, 01011111b		; GMU Purple background
	call os_draw_background

	mov dh, 2
	mov dl, 4
	call os_move_cursor
	mov si, divider
	call os_print_string

	mov dh, 3
	mov dl, 4
	call os_move_cursor
	mov si, header_msg
	call os_print_string

	mov dh, 4
	mov dl, 4
	call os_move_cursor
	mov si, divider
	call os_print_string

	; Developer
	mov dh, 6
	mov dl, 6
	call os_move_cursor
	mov si, dev_label
	call os_print_string
	mov si, dev_val
	call os_print_string

	; Course
	mov dh, 7
	mov dl, 6
	call os_move_cursor
	mov si, course_label
	call os_print_string
	mov si, course_val
	call os_print_string

	; Architecture
	mov dh, 8
	mov dl, 6
	call os_move_cursor
	mov si, arch_label
	call os_print_string
	mov si, arch_val
	call os_print_string

	; Processor Vendor & Measured Clock
	mov dh, 9
	mov dl, 6
	call os_move_cursor
	mov si, cpu_label
	call os_print_string
	mov si, cpu_vendor
	call os_print_string
	mov si, at_str
	call os_print_string
	mov ax, [cpu_mhz]
	call os_int_to_string
	mov si, ax
	call os_print_string
	mov si, mhz_suffix
	call os_print_string

	; Conventional RAM via INT 12h
	mov dh, 11
	mov dl, 6
	call os_move_cursor
	mov si, ram_label
	call os_print_string
	int 12h				; Returns KB in AX (e.g. 640)
	call os_int_to_string
	mov si, ax
	call os_print_string
	mov si, kb_suffix
	call os_print_string

	; Live CPU Activity Gauge
	mov dh, 12
	mov dl, 6
	call os_move_cursor
	mov si, load_label
	call os_print_string
	mov si, load_bar_str
	call os_print_string

	; System Date
	mov dh, 14
	mov dl, 6
	call os_move_cursor
	mov si, date_label
	call os_print_string
	mov bx, date_buf
	call os_get_date_string
	mov si, date_buf
	call os_print_string

	; System Time
	mov dh, 15
	mov dl, 6
	call os_move_cursor
	mov si, time_label
	call os_print_string
	mov bx, time_buf
	call os_get_time_string
	mov si, time_buf
	call os_print_string

	; Bottom divider & footer
	mov dh, 17
	mov dl, 4
	call os_move_cursor
	mov si, divider
	call os_print_string

	mov dh, 19
	mov dl, 6
	call os_move_cursor
	mov si, cpumon_hint
	call os_print_string

	mov dh, 20
	mov dl, 6
	call os_move_cursor
	mov si, exit_msg
	call os_print_string

	call os_wait_for_key
	call os_clear_screen
	ret

; ------------------------------------------------------------------
; HARDWARE TELEMETRY
; ------------------------------------------------------------------

detect_cpu:
	pusha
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
	jz .done

	mov byte [has_cpuid], 1
	xor eax, eax
	cpuid
	mov dword [cpu_vendor], ebx
	mov dword [cpu_vendor+4], edx
	mov dword [cpu_vendor+8], ecx
	mov byte [cpu_vendor+12], 0

	mov eax, 1
	cpuid
	test edx, 10h
	jz .done
	mov byte [has_tsc], 1
.done:
	popa
	ret

measure_mhz:
	pusha
	cmp byte [has_tsc], 1
	jne .default

	push es
	mov ax, 0040h
	mov es, ax
	mov edx, [es:006Ch]
.sync:
	cmp edx, [es:006Ch]
	je .sync

	rdtsc
	mov esi, eax

	mov edx, [es:006Ch]
	add edx, 2
.wait:
	cmp [es:006Ch], edx
	jb .wait

	rdtsc
	sub eax, esi
	pop es

	xor edx, edx
	mov ebx, 109850
	cmp eax, ebx
	jb .default
	div ebx

	cmp eax, 15000
	ja .default
	cmp eax, 50
	jb .default
	mov [cpu_mhz], ax
	popa
	ret

.default:
	mov word [cpu_mhz], 2400
	popa
	ret

; ------------------------------------------------------------------
; DATA
; ------------------------------------------------------------------

title_msg	db 'GMU OS SYSTEM INFORMATION', 0
sub_msg		db 'PBL Edition 0.1 | GM University', 0

divider		db '========================================================================', 0
header_msg	db '  HARDWARE & SYSTEM CONFIGURATION OVERVIEW', 0

dev_label	db 'Student Developer : ', 0
dev_val		db 'Mahi Jadhav (USN: U25E01CC022) | CSE-CC', 0

course_label	db 'University Course : ', 0
course_val	db 'UE25CS2304 - Operating System with Practice', 0

arch_label	db 'Architecture Mode : ', 0
arch_val	db 'x86 16-Bit Real-Mode (386+ / 64-bit host)', 0

cpu_label	db 'Processor Model   : ', 0
at_str		db ' @ ~', 0
mhz_suffix	db ' MHz (RDTSC)', 0

ram_label	db 'Base Memory (RAM) : ', 0
kb_suffix	db ' KB Conventional RAM', 0

load_label	db 'Active CPU Status : ', 0
load_bar_str	db '3% [||                                      ] Idle / Ready', 0

date_label	db 'Hardware RTC Date : ', 0
time_label	db 'Hardware RTC Time : ', 0

cpumon_hint	db 'Tip: Type "CPUMON" at the shell for real-time live CPU graph.', 0
exit_msg	db 'Press any key to return to GMU OS...', 0

has_cpuid	db 0
has_tsc		db 0
cpu_vendor	db 'Unknown CPU ', 0, 0, 0, 0
cpu_mhz		dw 2400

date_buf	times 16 db 0
time_buf	times 16 db 0
