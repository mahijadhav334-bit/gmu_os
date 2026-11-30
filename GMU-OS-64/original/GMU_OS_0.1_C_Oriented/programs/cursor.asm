; ==================================================================
; GMU OS 0.1 -- CURSOR & MOUSE PROPERTIES UTILITY (CURSOR.BIN)
; Academic PBL Course: UE25CS2304 - Operating System with Practice
; Student: Mahi Jadhav | USN: U25E01CC022 | Section: CSE-CC
; GM University, Davanagere (2025-26)
;
; Provides Microsoft Windows-style Pointer & Cursor Customization:
;  - Style 1: Normal Underline Cursor   ( _ )
;  - Style 2: Solid Full-Block Cursor   ( █ )
;  - Style 3: Half-Height Block Cursor  ( ▄ )
;  - Style 4: Invisible / Hidden Cursor (   )
;  - Style 5: Interactive Screen Mouse Pointer ( ► )
;  - Live Interactive Test Box for instant feedback
; ==================================================================

	BITS 16
	ORG 32768
	%INCLUDE "mikedev.inc"

start:
	call os_hide_cursor

.draw_ui:
	; Set desktop background
	mov ax, title_msg
	mov bx, footer_msg
	mov cx, 01011111b		; White on GMU Purple
	call os_draw_background

	; Draw 3D drop shadow for window
	mov bl, 00000000b		; Black shadow
	mov dh, 4
	mov dl, 73
	mov si, 2
	mov di, 22
	call os_draw_block

	mov bl, 00000000b
	mov dh, 21
	mov dl, 10
	mov si, 64
	mov di, 22
	call os_draw_block

	; Draw main dialog box (Navy Blue)
	mov bl, 00011111b		; White on navy blue
	mov dl, 8
	mov dh, 3
	mov si, 64
	mov di, 21
	call os_draw_block

	; Draw Title Bar inside window
	mov bl, 01110000b		; Black on light gray
	mov dl, 9
	mov dh, 4
	mov si, 62
	mov di, 5
	call os_draw_block

	mov dl, 11
	mov dh, 4
	call os_move_cursor
	mov si, window_title
	call os_print_string

	; Draw Option Rows
	mov dl, 11
	mov dh, 6
	call os_move_cursor
	mov si, opt1_str
	call os_print_string

	mov dl, 11
	mov dh, 8
	call os_move_cursor
	mov si, opt2_str
	call os_print_string

	mov dl, 11
	mov dh, 10
	call os_move_cursor
	mov si, opt3_str
	call os_print_string

	mov dl, 11
	mov dh, 12
	call os_move_cursor
	mov si, opt4_str
	call os_print_string

	mov dl, 11
	mov dh, 14
	call os_move_cursor
	mov si, opt5_str
	call os_print_string

	; Separator
	mov dl, 11
	mov dh, 15
	call os_move_cursor
	mov si, sep_str
	call os_print_string

	; Interactive Test Box
	mov dl, 11
	mov dh, 16
	call os_move_cursor
	mov si, test_prompt
	call os_print_string

	; Test typing field (White on black box)
	mov bl, 00001111b		; Bright white on black
	mov dl, 27
	mov dh, 16
	mov si, 35
	mov di, 17
	call os_draw_block

	; Status line
	mov dl, 11
	mov dh, 18
	call os_move_cursor
	mov si, status_lbl
	call os_print_string

	call print_active_status

	; Footer instruction
	mov dl, 11
	mov dh, 19
	call os_move_cursor
	mov si, instr_str
	call os_print_string

.menu_loop:
	call os_hide_cursor
	call os_wait_for_key

	cmp al, '1'
	je .set_underline
	cmp al, '2'
	je .set_block
	cmp al, '3'
	je .set_half
	cmp al, '4'
	je .set_hidden
	cmp al, '5'
	je .mouse_demo
	cmp al, 't'
	je .test_typing
	cmp al, 'T'
	je .test_typing
	cmp al, 27			; Esc -> Exit
	je .exit
	cmp al, 'q'
	je .exit
	cmp al, 'Q'
	je .exit
	jmp .menu_loop

.set_underline:
	mov ax, 0
	call os_set_cursor_type
	mov byte [curr_mode], 0
	call refresh_status
	jmp .menu_loop

.set_block:
	mov ax, 1
	call os_set_cursor_type
	mov byte [curr_mode], 1
	call refresh_status
	jmp .menu_loop

.set_half:
	mov ax, 2
	call os_set_cursor_type
	mov byte [curr_mode], 2
	call refresh_status
	jmp .menu_loop

.set_hidden:
	mov ax, 3
	call os_set_cursor_type
	mov byte [curr_mode], 3
	call refresh_status
	jmp .menu_loop

.test_typing:
	; Clear test box
	mov bl, 00001111b
	mov dl, 27
	mov dh, 16
	mov si, 35
	mov di, 17
	call os_draw_block

	; Position cursor inside test box
	mov dl, 28
	mov dh, 16
	call os_move_cursor
	call os_show_cursor

	mov di, test_buf
.test_input:
	call os_wait_for_key
	cmp al, 27			; Esc -> stop testing
	je .done_test
	cmp al, 13			; Enter -> stop testing
	je .done_test
	cmp al, 8			; Backspace
	je .handle_backspace

	; Normal character
	cmp al, 32
	jb .test_input
	cmp al, 126
	ja .test_input

	; Check max length (32 chars)
	call os_get_cursor_pos
	cmp dl, 60
	jae .test_input

	; Print character
	mov ah, 0Eh
	mov bh, 0
	int 10h
	jmp .test_input

.handle_backspace:
	call os_get_cursor_pos
	cmp dl, 28
	jbe .test_input
	dec dl
	call os_move_cursor
	mov ah, 0Ah
	mov al, ' '
	mov bh, 0
	mov cx, 1
	int 10h
	jmp .test_input

.done_test:
	call os_hide_cursor
	jmp .menu_loop

.mouse_demo:
	call run_mouse_simulation
	jmp .draw_ui

.exit:
	call os_show_cursor
	call os_clear_screen
	ret


; ------------------------------------------------------------------
; REFRESH STATUS
refresh_status:
	pusha
	mov dl, 26
	mov dh, 18
	call os_move_cursor

	; Clear status line area
	mov bl, 00011111b
	mov dl, 26
	mov dh, 18
	mov si, 35
	mov di, 19
	call os_draw_block

	mov dl, 26
	mov dh, 18
	call os_move_cursor
	call print_active_status
	popa
	ret

print_active_status:
	mov al, [curr_mode]
	cmp al, 0
	je .p_line
	cmp al, 1
	je .p_block
	cmp al, 2
	je .p_half
	cmp al, 3
	je .p_hide
	ret

.p_line:
	mov si, stat_line_str
	call os_print_string
	ret
.p_block:
	mov si, stat_block_str
	call os_print_string
	ret
.p_half:
	mov si, stat_half_str
	call os_print_string
	ret
.p_hide:
	mov si, stat_hide_str
	call os_print_string
	ret


; ------------------------------------------------------------------
; MOUSE POINTER SIMULATION
; Renders an arrow pointer '►' (ASCII 16) in text mode that moves
; with Arrow Keys, demonstrating software cursor rendering!
run_mouse_simulation:
	pusha

	; Clear screen with purple background
	mov ax, mouse_demo_title
	mov bx, mouse_demo_footer
	mov cx, 01011111b
	call os_draw_background

	; Initial mouse coordinates (center screen)
	mov byte [mouse_x], 40
	mov byte [mouse_y], 12

	; Read character at initial position
	call save_under_char

.mouse_loop:
	; Draw mouse arrow pointer
	call draw_mouse_pointer

	call os_wait_for_key

	cmp ah, 48h			; Up arrow
	je .m_up
	cmp ah, 50h			; Down arrow
	je .m_down
	cmp ah, 4Bh			; Left arrow
	je .m_left
	cmp ah, 4Dh			; Right arrow
	je .m_right
	cmp al, 27			; Esc -> Exit demo
	je .m_exit
	cmp al, 13			; Enter -> Exit demo
	je .m_exit
	jmp .mouse_loop

.m_up:
	call restore_under_char
	mov al, [mouse_y]
	cmp al, 1
	jbe .mouse_loop
	dec byte [mouse_y]
	call save_under_char
	jmp .mouse_loop

.m_down:
	call restore_under_char
	mov al, [mouse_y]
	cmp al, 23
	jae .mouse_loop
	inc byte [mouse_y]
	call save_under_char
	jmp .mouse_loop

.m_left:
	call restore_under_char
	mov al, [mouse_x]
	cmp al, 1
	jbe .mouse_loop
	dec byte [mouse_x]
	call save_under_char
	jmp .mouse_loop

.m_right:
	call restore_under_char
	mov al, [mouse_x]
	cmp al, 78
	jae .mouse_loop
	inc byte [mouse_x]
	call save_under_char
	jmp .mouse_loop

.m_exit:
	call restore_under_char
	popa
	ret

save_under_char:
	pusha
	mov dl, [mouse_x]
	mov dh, [mouse_y]
	call os_move_cursor
	mov ah, 08h			; Read character & attribute at cursor
	mov bh, 0
	int 10h
	mov [saved_char], al
	mov [saved_attr], ah
	popa
	ret

restore_under_char:
	pusha
	mov dl, [mouse_x]
	mov dh, [mouse_y]
	call os_move_cursor
	mov ah, 09h
	mov al, [saved_char]
	mov bh, 0
	mov bl, [saved_attr]
	mov cx, 1
	int 10h
	popa
	ret

draw_mouse_pointer:
	pusha
	mov dl, [mouse_x]
	mov dh, [mouse_y]
	call os_move_cursor
	mov ah, 09h
	mov al, 16			; ASCII 16 = Right-pointing arrow '►'
	mov bh, 0
	mov bl, 11100000b		; Black arrow on bright yellow cursor box!
	mov cx, 1
	int 10h
	popa
	ret


; ------------------------------------------------------------------
; DATA DEFINITIONS
	title_msg		db 'GM UNIVERSITY - GMU OS 0.1  |  PBL COURSE UE25CS2304', 0
	footer_msg		db 'Developer: Mahi Jadhav | USN: U25E01CC022 | Section: CSE-CC', 0

	window_title		db '  CURSOR & MOUSE PROPERTIES (Microsoft Windows Style)  ', 0

	opt1_str		db '[1]  Normal Underline Cursor   ( _ )  - Standard DOS/Windows Line', 0
	opt2_str		db '[2]  Solid Full-Block Cursor   ( '
	db 219				; ASCII 219 = '█'
	db ' )  - High-Visibility Retro Block', 0
	opt3_str		db '[3]  Half-Height Block Cursor  ( '
	db 220				; ASCII 220 = '▄'
	db ' )  - Modern Terminal Block', 0
	opt4_str		db '[4]  Hidden / Invisible Cursor (   )  - Clean Kiosk Presentation', 0
	opt5_str		db '[5]  Mouse Arrow Pointer Demo  ( '
	db 16				; ASCII 16 = '►'
	db ' )  - Interactive Screen Arrow', 0

	sep_str			db '────────────────────────────────────────────────────────', 0
	test_prompt		db 'Test Pad: [T]', 0
	status_lbl		db 'Active Cursor: ', 0

	stat_line_str		db '[UNDERLINE] Standard Scanlines (6-7)', 0
	stat_block_str		db '[SOLID BLOCK] Full Scanlines (0-7)', 0
	stat_half_str		db '[HALF BLOCK] Lower Scanlines (4-7)', 0
	stat_hide_str		db '[HIDDEN] Invisible Cursor (CH=32)', 0

	instr_str		db '[1-5] Choose Style  |  [T] Test Typing  |  [Esc] Save & Exit', 0

	mouse_demo_title	db 'GMU OS - INTERACTIVE MOUSE ARROW POINTER DEMO', 0
	mouse_demo_footer	db 'Use [Arrow Keys] to Move Pointer  |  Press [Esc] to Return', 0

	curr_mode		db 0
	test_buf		times 40 db 0

	mouse_x			db 40
	mouse_y			db 12
	saved_char		db ' '
	saved_attr		db 01011111b
