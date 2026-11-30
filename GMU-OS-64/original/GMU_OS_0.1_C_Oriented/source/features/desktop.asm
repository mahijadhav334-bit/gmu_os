; ==================================================================
; GMU OS 0.1 -- MICROSOFT WINDOWS STYLE TASKBAR & START MENU DESKTOP
; Academic PBL Course: UE25CS2304 - Operating System with Practice
; Student: Mahi Jadhav | USN: U25E01CC022 | Section: CSE-CC
; GM University, Davanagere (2025-26)
;
; Features:
;  - Consistent 1:1 button mappings across Desktop, Taskbar, and Start Menu:
;      [1] File Explorer   [2] Text Editor   [3] Task Manager (CPU)
;      [4] Cursor Options  [5] System Info   [6] MS-DOS CLI
;      [7] All Programs    [8] Calculator    [9] About
;      [R] Restart         [X] Shut Down
;  - Full Arrow Key (Up/Down/Left/Right), Tab, and Enter navigation on Desktop.
;  - Microsoft Windows Taskbar (Row 24) with [Start (S)] button,
;    Quick Launch shortcuts ([1]..[6]), and System Tray RTC Clock.
;  - Windows 95/98 Style Start Menu Popup with vertical GMU OS banner.
;  - Instant return to Desktop on application exit (no lingering pauses).
; ==================================================================

gmu_desktop:
	cli
	mov ax, 0
	mov ss, ax
	mov sp, 0FFFFh			; Reset stack to clean baseline
	sti

	cld
	mov ax, 2000h
	mov ds, ax
	mov es, ax

	call os_hide_cursor
	mov byte [start_menu_open], 0

.redraw_all:
	call draw_windows_desktop
	call draw_windows_taskbar

.desktop_loop:
	call os_wait_for_key

	; --- Start Menu Keys ---
	cmp al, 's'
	je .toggle_start
	cmp al, 'S'
	je .toggle_start
	cmp al, ' '
	je .toggle_start

	; --- Arrow Key Navigation on Desktop ---
	cmp ah, 4Dh			; Right Arrow
	je .nav_right
	cmp al, 9			; Tab key
	je .nav_right
	cmp ah, 4Bh			; Left Arrow
	je .nav_left
	cmp ah, 50h			; Down Arrow
	je .nav_down
	cmp ah, 48h			; Up Arrow
	je .nav_up

	; --- Enter Key: Execute currently highlighted icon ---
	cmp al, 13
	je .exec_current_selection

	; --- Esc Key ---
	cmp al, 27
	je .toggle_start

	; --- Number Keys [1] to [8] (Matches Desktop & Taskbar) ---
	cmp al, '1'
	je .run_fileman
	cmp al, '2'
	je .run_edit
	cmp al, '3'
	je .run_cpumon
	cmp al, '4'
	je .run_cursor
	cmp al, '5'
	je .run_sysinfo
	cmp al, '6'
	je .run_cli
	cmp al, '7'
	je .run_keyboard
	cmp al, '8'
	je .run_calc
	cmp al, '9'
	je .run_programs
	cmp al, '0'
	je .show_about

	; --- Letter Shortcuts ---
	mov ah, al
	cmp ah, 'a'
	jb .desk_no_case
	cmp ah, 'z'
	ja .desk_no_case
	sub ah, 32
.desk_no_case:
	cmp ah, 'K'
	je .run_keyboard
	cmp ah, 'M'
	je .run_keyboard
	cmp ah, 'T'
	je .run_cpumon
	cmp ah, 'C'
	je .run_cursor
	cmp ah, 'D'
	je .run_cli
	cmp ah, 'E'
	je .run_edit
	cmp ah, 'F'
	je .run_fileman
	cmp ah, 'I'
	je .run_sysinfo
	cmp ah, 'B'
	je .run_calc
	cmp ah, 'P'
	je .run_programs
	cmp ah, 'A'
	je .show_about
	cmp ah, 'R'
	je .reboot_now
	cmp ah, 'X'
	je .shutdown_now
	cmp ah, 'H'
	je .show_help

	; --- Help Keys ---
	cmp ah, 3Bh			; F1 scan code
	je .show_help
	cmp al, '?'
	je .show_help

	jmp .desktop_loop

.nav_right:
	mov al, [selected_desktop_icon]
	mov ah, 1
	cmp al, 0
	je .set_icon
	mov ah, 2
	cmp al, 1
	je .set_icon
	mov ah, 3
	cmp al, 2
	je .set_icon
	mov ah, 7
	cmp al, 3
	je .set_icon
	mov ah, 4
	cmp al, 7
	je .set_icon
	mov ah, 5
	cmp al, 4
	je .set_icon
	mov ah, 6
	cmp al, 5
	je .set_icon
	mov ah, 8
	cmp al, 6
	je .set_icon
	mov ah, 0
	jmp .set_icon

.nav_left:
	mov al, [selected_desktop_icon]
	mov ah, 8
	cmp al, 0
	je .set_icon
	mov ah, 0
	cmp al, 1
	je .set_icon
	mov ah, 1
	cmp al, 2
	je .set_icon
	mov ah, 2
	cmp al, 3
	je .set_icon
	mov ah, 3
	cmp al, 7
	je .set_icon
	mov ah, 7
	cmp al, 4
	je .set_icon
	mov ah, 4
	cmp al, 5
	je .set_icon
	mov ah, 5
	cmp al, 6
	je .set_icon
	mov ah, 6
	jmp .set_icon

.nav_down:
	mov al, [selected_desktop_icon]
	mov ah, 1
	cmp al, 0
	je .set_icon
	mov ah, 4
	cmp al, 1
	je .set_icon
	mov ah, 5
	cmp al, 2
	je .set_icon
	mov ah, 6
	cmp al, 3
	je .set_icon
	mov ah, 8
	cmp al, 7
	je .set_icon
	mov ah, 0
	jmp .set_icon

.nav_up:
	mov al, [selected_desktop_icon]
	mov ah, 4
	cmp al, 0
	je .set_icon
	mov ah, 1
	cmp al, 4
	je .set_icon
	mov ah, 2
	cmp al, 5
	je .set_icon
	mov ah, 3
	cmp al, 6
	je .set_icon
	mov ah, 7
	cmp al, 8
	je .set_icon
	mov ah, 0

.set_icon:
	mov [selected_desktop_icon], ah
.redraw_sel:
	jmp .redraw_all

.exec_current_selection:
	mov al, [selected_desktop_icon]
	cmp al, 0
	je .toggle_start
	cmp al, 1
	je .run_fileman
	cmp al, 2
	je .run_edit
	cmp al, 3
	je .run_cpumon
	cmp al, 4
	je .run_cursor
	cmp al, 5
	je .run_sysinfo
	cmp al, 6
	je .run_cli
	cmp al, 7
	je .run_keyboard
	jmp .run_calc

.toggle_start:
	call show_start_menu
	jmp .redraw_all

.run_fileman:
	mov ax, bin_fileman
	jmp launch_named_bin

.run_edit:
	mov ax, bin_edit
	jmp launch_named_bin

.run_cpumon:
	mov ax, bin_cpumon
	jmp launch_named_bin

.run_cursor:
	mov ax, bin_cursor
	jmp launch_named_bin

.run_sysinfo:
	mov ax, bin_sysinfo
	jmp launch_named_bin

.run_cli:
	call os_clear_screen
	call os_command_line
	jmp gmu_desktop

.run_keyboard:
	mov ax, bin_keyboard
	jmp launch_named_bin

.run_programs:
	jmp app_selector

.run_calc:
	mov ax, bas_calc
	jmp launch_named_bas

.show_about:
	mov ax, about_dlg_1
	mov bx, about_dlg_2
	mov cx, about_dlg_3
	mov dx, 0
	call os_dialog_box
	jmp .redraw_all

.reboot_now:
	call os_clear_screen
	mov ax, 0040h
	mov ds, ax
	mov word [0072h], 1234h		; Warm BIOS reboot
	jmp 0FFFFh:0000h

.shutdown_now:
	call os_clear_screen
	mov dl, 20
	mov dh, 10
	call os_move_cursor
	mov si, shutdown_msg1
	call os_print_string

	mov dl, 17
	mov dh, 12
	call os_move_cursor
	mov si, shutdown_msg2
	call os_print_string

	call os_hide_cursor
.halt_loop:
	cli
	hlt
	jmp .halt_loop
	jmp .redraw_all

.show_help:
	mov ax, help_dlg_1
	mov bx, help_dlg_2
	mov cx, help_dlg_3
	mov dx, 0
	call os_dialog_box
	jmp .redraw_all


; ==================================================================
; DRAW WINDOWS DESKTOP
; ==================================================================
draw_windows_desktop:
	pusha

	; Background surface (Rows 0-23)
	mov ax, desk_top_title
	mov bx, desk_footer_msg
	mov cx, 01011111b		; White on GMU Purple
	call os_draw_background

	; Draw 6 Desktop Icons
	mov cl, 1			; Icon index (1 to 6)
	mov si, desktop_icon_table
.icon_loop:
	lodsb
	cmp al, 0FFh			; End of table?
	je .draw_badge
	mov dl, al			; Column
	lodsb
	mov dh, al			; Row
	call os_move_cursor

	; Check if this icon is currently selected
	cmp cl, [selected_desktop_icon]
	jne .icon_normal

	; Highlighted icon: draw arrow pointer prefix '► '
	push ax
	mov al, 16			; CP437 right-pointing triangle '►'
	call os_print_char_direct
	pop ax
	jmp .print_icon_title

.icon_normal:
	push ax
	mov al, ' '
	call os_print_char_direct
	pop ax

.print_icon_title:
	lodsw
	push si
	mov si, ax
	call os_print_string
	pop si

	; Print description line (Row+1)
	lodsb
	mov dl, al
	lodsb
	mov dh, al
	call os_move_cursor
	lodsw
	push si
	mov si, ax
	call os_print_string
	pop si

	inc cl
	jmp .icon_loop

.draw_badge:
	; Drop Shadow for Info Card
	mov bl, 00000000b
	mov dh, 13
	mov dl, 77
	mov si, 2
	mov di, 23
	call os_draw_block

	mov bl, 00000000b
	mov dh, 22
	mov dl, 4
	mov si, 75
	mov di, 23
	call os_draw_block

	; Navy Blue Card Box
	mov bl, 00011111b		; White on Navy Blue
	mov dl, 2
	mov dh, 12
	mov si, 75
	mov di, 22
	call os_draw_block

	; Draw horizontal separator line in card (Row 14, Cols 4-73)
	mov dl, 4
	mov dh, 14
	call os_move_cursor
	mov cx, 70
.sep_loop:
	mov al, 196			; CP437 '-' box line
	call os_print_char_direct
	loop .sep_loop

	; Print Card text lines from table
	mov si, card_lines_table
.card_loop:
	lodsb
	cmp al, 0FFh
	je .badge_done
	mov dh, al			; Row
	mov dl, 4			; Col
	call os_move_cursor
	lodsw
	push si
	mov si, ax
	call os_print_string
	pop si
	jmp .card_loop

.badge_done:
	popa
	ret


; ==================================================================
; DRAW WINDOWS TASKBAR (ROW 24)
; ==================================================================
draw_windows_taskbar:
	pusha

	; Draw entire Taskbar background: Light Gray (01110000b)
	mov dl, 0
	mov dh, 24
	call os_move_cursor

	mov ah, 09h
	mov bh, 0
	mov cx, 80
	mov bl, 01110000b		; Black text on Light Gray
	mov al, ' '
	int 10h

	; Start Button color:
	; Default: White on Navy (00011111b)
	; Focused/Selected: Cyan on Blue (00111111b)
	; Pressed/Open: Inverted Black on White (11110000b)
	mov bl, 00011111b
	cmp byte [selected_desktop_icon], 0
	jne .chk_open
	mov bl, 00111111b		; Highlighted Start button
.chk_open:
	cmp byte [start_menu_open], 1
	jne .draw_btn
	mov bl, 11110000b		; Active open popup
.draw_btn:
	mov dl, 0
	mov dh, 24
	call os_move_cursor
	mov ah, 09h
	mov bh, 0
	mov cx, 13
	mov al, ' '
	int 10h

	mov dl, 1
	mov dh, 24
	call os_move_cursor
	mov si, start_btn_txt
	call os_print_string

	; Quick Launch shortcuts [1]Files [2]Edit [3]CPU [4]Cursor [5]Sys [6]CLI
	mov dl, 14
	mov dh, 24
	call os_move_cursor
	mov si, quick_launch_str
	call os_print_string

	; System Tray Clock (Right side)
	mov dl, 68
	mov dh, 24
	call os_move_cursor

	mov ah, 09h
	mov bh, 0
	mov cx, 12
	mov bl, 00000111b		; Dark inset tray
	mov al, ' '
	int 10h

	mov dl, 69
	mov dh, 24
	call os_move_cursor
	mov bx, taskbar_time_buf
	call os_get_time_string
	mov si, bx
	call os_print_string

	popa
	ret


; ==================================================================
; SHOW WINDOWS START MENU POPUP
; ==================================================================
show_start_menu:
	pusha
	mov byte [start_menu_open], 1
	call draw_windows_taskbar

	; 3D Drop Shadow
	mov bl, 00000000b
	mov dh, 10
	mov dl, 43
	mov si, 2
	mov di, 23
	call os_draw_block

	; Start Menu Box: Light Gray (01110000b), Cols 0 to 42, Rows 10 to 23
	mov bl, 01110000b
	mov dl, 0
	mov dh, 10
	mov si, 43
	mov di, 23
	call os_draw_block

	; Vertical "GMU OS" Accent Stripe (Cols 0 to 3, Rows 10 to 23)
	mov bl, 00011111b
	mov dl, 0
	mov dh, 10
	mov si, 4
	mov di, 23
	call os_draw_block

	; Print Vertical Letters 'G', 'M', 'U', ' ', 'O', 'S'
	mov si, vert_brand_str
	mov dh, 12
.vert_loop:
	lodsb
	cmp al, 0
	je .vert_done
	mov dl, 1
	call os_move_cursor
	call os_print_char_direct
	inc dh
	jmp .vert_loop
.vert_done:

	mov byte [selected_start_item], 0

.draw_items:
	call render_all_start_items

.menu_key_wait:
	call os_wait_for_key

	cmp ah, 48h			; Up Arrow
	je .menu_up
	cmp ah, 50h			; Down Arrow
	je .menu_down

	; Single-digit shortcuts '1' to '9'
	cmp al, '1'
	jb .check_other_keys
	cmp al, '9'
	ja .check_other_keys
	sub al, '1'
	mov [selected_start_item], al
	jmp .exec_selected

.check_other_keys:
	cmp al, 13			; Enter
	je .exec_selected
	cmp al, 27			; Esc
	je .close_menu

	mov ah, al
	cmp ah, 'a'
	jb .s_no_case
	cmp ah, 'z'
	ja .s_no_case
	sub ah, 32
.s_no_case:
	cmp ah, 'S'
	je .close_menu
	cmp ah, '0'
	je .sel_about
	cmp ah, 'A'
	je .sel_about
	cmp ah, 'K'
	je .sel_piano
	cmp ah, 'M'
	je .sel_piano
	cmp ah, 'R'
	je .sel_reboot
	cmp ah, 'X'
	je .sel_shutdown

	jmp .menu_key_wait

.sel_piano:
	mov byte [selected_start_item], 6
	jmp .exec_selected
.sel_about:
	mov byte [selected_start_item], 9
	jmp .exec_selected
.sel_reboot:
	mov byte [selected_start_item], 10
	jmp .exec_selected
.sel_shutdown:
	mov byte [selected_start_item], 11
	jmp .exec_selected

.menu_up:
	mov al, [selected_start_item]
	cmp al, 0
	je .wrap_down
	dec byte [selected_start_item]
	jmp .draw_items
.wrap_down:
	mov byte [selected_start_item], 11
	jmp .draw_items

.menu_down:
	mov al, [selected_start_item]
	cmp al, 11
	jae .wrap_top
	inc byte [selected_start_item]
	jmp .draw_items
.wrap_top:
	mov byte [selected_start_item], 0
	jmp .draw_items

.exec_selected:
	mov al, [selected_start_item]
	cmp al, 0
	je .m_fileman
	cmp al, 1
	je .m_edit
	cmp al, 2
	je .m_cpumon
	cmp al, 3
	je .m_cursor
	cmp al, 4
	je .m_sysinfo
	cmp al, 5
	je .m_cli
	cmp al, 6
	je .m_keyboard
	cmp al, 7
	je .m_calc
	cmp al, 8
	je .m_all_progs
	cmp al, 9
	je .m_about
	cmp al, 10
	je .m_reboot
	jmp .m_shutdown

.m_fileman:
	popa
	mov ax, bin_fileman
	jmp launch_named_bin

.m_edit:
	popa
	mov ax, bin_edit
	jmp launch_named_bin

.m_cpumon:
	popa
	mov ax, bin_cpumon
	jmp launch_named_bin

.m_cursor:
	popa
	mov ax, bin_cursor
	jmp launch_named_bin

.m_sysinfo:
	popa
	mov ax, bin_sysinfo
	jmp launch_named_bin

.m_cli:
	popa
	call os_clear_screen
	call os_command_line
	jmp gmu_desktop

.m_keyboard:
	popa
	mov ax, bin_keyboard
	jmp launch_named_bin

.m_calc:
	popa
	mov ax, bas_calc
	jmp launch_named_bas

.m_all_progs:
	popa
	jmp app_selector

.m_about:
	popa
	mov ax, about_dlg_1
	mov bx, about_dlg_2
	mov cx, about_dlg_3
	mov dx, 0
	call os_dialog_box
	jmp gmu_desktop

.m_reboot:
	popa
	call os_clear_screen
	mov ax, 0040h
	mov ds, ax
	mov word [0072h], 1234h		; Warm BIOS reboot
	jmp 0FFFFh:0000h

.m_shutdown:
	popa
	call os_clear_screen
	mov dl, 20
	mov dh, 10
	call os_move_cursor
	mov si, shutdown_msg1
	call os_print_string

	mov dl, 17
	mov dh, 12
	call os_move_cursor
	mov si, shutdown_msg2
	call os_print_string

	call os_hide_cursor
.halt_loop:
	cli
	hlt
	jmp .halt_loop

.close_menu:
	mov byte [start_menu_open], 0
	popa
	ret


; ==================================================================
; RENDER ALL START MENU ITEMS
; ==================================================================
render_all_start_items:
	pusha

	mov cx, 12			; 12 menu items
	mov dh, 11			; Starting row
	mov byte [.item_idx], 0

.item_loop:
	push cx
	push dx

	mov dl, 4
	call os_move_cursor

	mov bl, 01110000b		; Default: Black on Light Gray
	mov al, [.item_idx]
	cmp al, [selected_start_item]
	jne .draw_item_bg
	mov bl, 01011111b		; Highlighted: White on Purple

.draw_item_bg:
	mov ah, 09h
	mov bh, 0
	mov cx, 38
	mov al, ' '
	int 10h

	; Print item text
	mov al, [.item_idx]
	mov ah, 0
	shl ax, 1
	mov bx, ax
	mov si, [start_items_table + bx]
	mov dl, 5
	call os_move_cursor

	; Set BL attribute for text output
	mov bl, 01110000b
	mov al, [.item_idx]
	cmp al, [selected_start_item]
	jne .print_txt
	mov bl, 01011111b

.print_txt:
	call os_print_string

	pop dx
	pop cx

	inc dh
	inc byte [.item_idx]
	loop .item_loop

	popa
	ret

	.item_idx db 0

os_print_char_direct:
	pusha
	mov ah, 0Eh
	mov bh, 0
	int 10h
	popa
	ret


; ==================================================================
; APPLICATION LAUNCHERS (Clean, direct return to desktop)
; ==================================================================
launch_named_bin:
	mov cx, 32768
	call os_load_file
	jc .failed_bin

	call os_clear_screen
	mov ax, 0
	mov bx, 0
	mov cx, 0
	mov dx, 0
	mov si, 0
	mov di, 0
	call 32768			; Execute application
	call os_clear_screen
	jmp gmu_desktop

.failed_bin:
	mov ax, load_fail_msg1
	mov bx, 0
	mov cx, 0
	mov dx, 0
	call os_dialog_box
	jmp gmu_desktop

launch_named_bas:
	mov cx, 32768
	call os_load_file
	jc .failed_bas

	call os_clear_screen
	mov ax, 32768
	mov si, 0
	call os_run_basic
	mov si, program_finished_msg
	call os_print_string
	call os_wait_for_key
	call os_clear_screen
	jmp gmu_desktop

.failed_bas:
	mov ax, load_fail_msg1
	mov bx, 0
	mov cx, 0
	mov dx, 0
	call os_dialog_box
	jmp gmu_desktop


; ==================================================================
; DATA DEFINITIONS
; ==================================================================
	desk_top_title		db ' GM UNIVERSITY - GMU OS 0.1  [UE25CS2304 PBL]             [F1: Help]', 0
	desk_footer_msg		db ' Developer: Mahi Jadhav | USN: U25E01CC022 | Section: CSE-CC (2025-26)', 0

	desktop_icon_table:
		db 2, 2
		dw ic_t1
		db 2, 3
		dw ic_d1

		db 22, 2
		dw ic_t2
		db 22, 3
		dw ic_d2

		db 41, 2
		dw ic_t3
		db 41, 3
		dw ic_d3

		db 2, 6
		dw ic_t4
		db 2, 7
		dw ic_d4

		db 22, 6
		dw ic_t5
		db 22, 7
		dw ic_d5

		db 41, 6
		dw ic_t6
		db 41, 7
		dw ic_d6

		db 60, 2
		dw ic_t7
		db 60, 3
		dw ic_d7

		db 60, 6
		dw ic_t8
		db 60, 7
		dw ic_d8

		db 0FFh

	ic_t1 db '[1] File Explorer', 0
	ic_d1 db '    Browse Disk', 0
	ic_t2 db '[2] Text Editor', 0
	ic_d2 db '    WordPad / Edit', 0
	ic_t3 db '[3] Task Manager', 0
	ic_d3 db '    CPU Telemetry', 0

	ic_t4 db '[4] Cursor Opts', 0
	ic_d4 db '    Custom Cursor', 0
	ic_t5 db '[5] System Info', 0
	ic_d5 db '    Hardware Spec', 0
	ic_t6 db '[6] MS-DOS CLI', 0
	ic_d6 db '    Command Prompt', 0

	ic_t7 db '[7] Music Piano', 0
	ic_d7 db '    Synthesizer', 0
	ic_t8 db '[8] Calculator', 0
	ic_d8 db '    Math Basic', 0

	card_lines_table:
		db 13
		dw card_l1
		db 15
		dw card_l2
		db 17
		dw card_l3
		db 19
		dw card_l4
		db 20
		dw card_l5
		db 0FFh

	card_l1 db 'GM UNIVERSITY - OPERATING SYSTEM WITH PRACTICE (UE25CS2304)', 0
	card_l2 db 'Developer : Mahi Jadhav        USN : U25E01CC022        Sec : CSE-CC', 0
	card_l3 db 'Project   : Windows-Style Graphical Taskbar, Desktop & Synthesizer OS', 0
	card_l4 db 'Shortcuts : [S] Start Menu  [1-8] Apps  [K/M] Music Piano  [C] Cursor', 0
	card_l5 db 'Nav Keys  : [Arrows] Select Icon       [Enter] Open App   [F1] Help', 0

	start_btn_txt		db '[Start (S)]', 0
	quick_launch_str	db '| [1]File [2]Edit [3]CPU [4]Cur [5]Sys [6]CLI [7]Mus |', 0
	taskbar_time_buf	times 16 db 0
	vert_brand_str		db 'GMU OS', 0

	start_items_table:
		dw s_item_0, s_item_1, s_item_2, s_item_3
		dw s_item_4, s_item_5, s_item_6, s_item_7
		dw s_item_8, s_item_9, s_item_10, s_item_11

	s_item_0	db ' [1] File Explorer', 0
	s_item_1	db ' [2] Text Editor', 0
	s_item_2	db ' [3] Task Manager (CPU)', 0
	s_item_3	db ' [4] Cursor Options >', 0
	s_item_4	db ' [5] Hardware Info', 0
	s_item_5	db ' [6] MS-DOS Prompt', 0
	s_item_6	db ' [7] Music Synthesizer >', 0
	s_item_7	db ' [8] Calculator', 0
	s_item_8	db ' [9] All Programs >', 0
	s_item_9	db ' [0] About GMU OS', 0
	s_item_10	db ' [R] Restart Computer', 0
	s_item_11	db ' [X] Shut Down OS', 0

	help_dlg_1	db 'GMU OS Windows Desktop Help:', 0
	help_dlg_2	db 'Press [S] or [Space] to open Start Menu.', 0
	help_dlg_3	db 'Use Arrows+Enter, [1-8], or [K] Music.', 0

	about_dlg_1	db 'GM University Davanagere - OS PBL', 0
	about_dlg_2	db 'Mahi Jadhav | USN: U25E01CC022 | CSE-CC', 0
	about_dlg_3	db 'Windows-Style Taskbar & Cursor OS (2025-26)', 0

	load_fail_msg1	db 'Unable to load program from floppy!', 0
	shutdown_msg1	db 'It is now safe to turn off your computer.', 0
	shutdown_msg2	db 'GMU OS 0.1 has halted safely. Developer: Mahi Jadhav', 0

	bin_fileman	db 'FILEMAN.BIN', 0
	bin_edit	db 'EDIT.BIN', 0
	bin_cpumon	db 'CPUMON.BIN', 0
	bin_cursor	db 'CURSOR.BIN', 0
	bin_sysinfo	db 'SYSINFO.BIN', 0
	bin_keyboard	db 'KEYBOARD.BIN', 0
	bas_calc	db 'CALC.BAS', 0

	start_menu_open		db 0
	selected_start_item	db 0
	selected_desktop_icon	db 0
