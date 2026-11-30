; ==================================================================
; GMU OS 0.1 -- PC SPEAKER MUSIC SYNTHESIZER & KEYBOARD (KEYBOARD.BIN)
; Academic PBL Course: UE25CS2304 - Operating System with Practice
; Student: Mahi Jadhav | USN: U25E01CC022 | Section: CSE-CC
; GM University, Davanagere (2025-26)
;
; Features:
;  - Real-time PC Speaker musical synthesizer via 8254 PIT (Port 42h/43h)
;    and 8255 System Control Port B (Port 61h).
;  - Case-insensitive key processing: works with Caps Lock ON or OFF.
;  - Dual Key Mappings:
;      White Keys: [Z] or [1] -> C4    [X] or [2] -> D4    [C] or [3] -> E4
;                  [V] or [4] -> F4    [B] or [5] -> G4    [N] or [6] -> A4
;                  [M] or [7] -> B4    [,] or [8] -> C5
;      Black Keys: [S] -> C#4   [D] -> D#4   [G] -> F#4   [H] -> G#4   [J] -> A#4
;  - Live on-screen Note & Frequency display with visual status.
;  - [P] Play Demo Song / Speaker Test feature.
;  - [Space] Mute / Silence speaker.
;  - [Esc] Clean exit back to GMU OS Desktop.
; ==================================================================

	BITS 16
	ORG 32768
	%INCLUDE "mikedev.inc"

start:
	call os_hide_cursor
	call os_clear_screen

	; Top title & bottom footer
	mov ax, mus_kbd_title_msg
	mov bx, mus_kbd_footer_msg
	mov cx, WHITE_ON_LIGHT_RED
	call os_draw_background

	; White box for piano keyboard canvas
	mov bl, BLACK_ON_WHITE
	mov dh, 3
	mov dl, 5
	mov si, 70
	mov di, 21
	call os_draw_block

	; Title inside window
	mov dl, 12
	mov dh, 4
	call os_move_cursor
	mov si, inner_title
	call os_print_string

	; Top line of piano frame
	mov dl, 24
	mov dh, 6
	call os_move_cursor
	mov ah, 0Eh
	mov al, 196
	mov cx, 31
.loop1:
	int 10h
	loop .loop1

	; Bottom line of piano frame
	mov dl, 24
	mov dh, 16
	call os_move_cursor
	mov ah, 0Eh
	mov al, 196
	mov cx, 31
.loop2:
	int 10h
	loop .loop2

	; Corners
	mov dl, 23
	mov dh, 6
	call os_move_cursor
	mov al, 218
	int 10h

	mov dl, 55
	mov dh, 6
	call os_move_cursor
	mov al, 191
	int 10h

	mov dl, 23
	mov dh, 16
	call os_move_cursor
	mov al, 192
	int 10h

	mov dl, 55
	mov dh, 16
	call os_move_cursor
	mov al, 217
	int 10h

	; Left & right side lines
	mov dl, 23
	mov dh, 7
	mov al, 179
.loop3:
	call os_move_cursor
	int 10h
	inc dh
	cmp dh, 16
	jne .loop3

	mov dl, 55
	mov dh, 7
	mov al, 179
.loop4:
	call os_move_cursor
	int 10h
	inc dh
	cmp dh, 16
	jne .loop4

	; Key-separating vertical lines (8 white keys)
	mov dl, 23
.biggerloop:
	add dl, 4
	mov dh, 7
	mov al, 179
.loop5:
	call os_move_cursor
	int 10h
	inc dh
	cmp dh, 16
	jne .loop5
	cmp dl, 51
	jne .biggerloop

	; Box joiners
	mov al, 194
	mov dh, 6
	mov dl, 27
.loop6:
	call os_move_cursor
	int 10h
	add dl, 4
	cmp dl, 55
	jne .loop6

	mov al, 193
	mov dh, 16
	mov dl, 27
.loop7:
	call os_move_cursor
	int 10h
	add dl, 4
	cmp dl, 55
	jne .loop7

	; Black keys (5 accidentals)
	mov bl, WHITE_ON_BLACK
	mov dh, 6
	mov dl, 26
	mov si, 3
	mov di, 11
	call os_draw_block

	mov dh, 6
	mov dl, 30
	mov si, 3
	mov di, 11
	call os_draw_block

	mov dh, 6
	mov dl, 38
	mov si, 3
	mov di, 11
	call os_draw_block

	mov dh, 6
	mov dl, 42
	mov si, 3
	mov di, 11
	call os_draw_block

	mov dh, 6
	mov dl, 46
	mov si, 3
	mov di, 11
	call os_draw_block

	; White key labels
	mov ah, 0Eh
	mov dh, 15
	mov dl, 25
	call os_move_cursor
	mov al, 'Z'
	int 10h

	add dl, 4
	call os_move_cursor
	mov al, 'X'
	int 10h

	add dl, 4
	call os_move_cursor
	mov al, 'C'
	int 10h

	add dl, 4
	call os_move_cursor
	mov al, 'V'
	int 10h

	add dl, 4
	call os_move_cursor
	mov al, 'B'
	int 10h

	add dl, 4
	call os_move_cursor
	mov al, 'N'
	int 10h

	add dl, 4
	call os_move_cursor
	mov al, 'M'
	int 10h

	add dl, 4
	call os_move_cursor
	mov al, ','
	int 10h

	; Black key labels
	mov dh, 10
	mov dl, 27
	call os_move_cursor
	mov al, 'S'
	int 10h

	add dl, 4
	call os_move_cursor
	mov al, 'D'
	int 10h

	add dl, 8
	call os_move_cursor
	mov al, 'G'
	int 10h

	add dl, 4
	call os_move_cursor
	mov al, 'H'
	int 10h

	add dl, 4
	call os_move_cursor
	mov al, 'J'
	int 10h

	; Instruction hint
	mov dl, 8
	mov dh, 18
	call os_move_cursor
	mov si, hint_keys_str
	call os_print_string

	; Show initial silent status
	call show_silent_status

.main_loop:
	call os_wait_for_key

	; Convert uppercase to lowercase for case-insensitivity
	cmp al, 'A'
	jb .not_upper
	cmp al, 'Z'
	ja .not_upper
	add al, 32
.not_upper:

	; --- Check Exit ---
	cmp al, 27			; Esc -> exit
	je .exit
	cmp al, 'q'
	je .exit

	; --- Check Space (Mute) ---
	cmp al, ' '
	je .do_mute

	; --- Check Demo Song [P] ---
	cmp al, 'p'
	je .play_demo

	; --- Check White Keys (Letters or Numbers 1-8) ---
	cmp al, 'z'
	je .note_c4
	cmp al, '1'
	je .note_c4

	cmp al, 'x'
	je .note_d4
	cmp al, '2'
	je .note_d4

	cmp al, 'c'
	je .note_e4
	cmp al, '3'
	je .note_e4

	cmp al, 'v'
	je .note_f4
	cmp al, '4'
	je .note_f4

	cmp al, 'b'
	je .note_g4
	cmp al, '5'
	je .note_g4

	cmp al, 'n'
	je .note_a4
	cmp al, '6'
	je .note_a4

	cmp al, 'm'
	je .note_b4
	cmp al, '7'
	je .note_b4

	cmp al, ','
	je .note_c5
	cmp al, '8'
	je .note_c5

	; --- Check Black Keys (Sharps) ---
	cmp al, 's'
	je .note_cs4
	cmp al, 'd'
	je .note_ds4
	cmp al, 'g'
	je .note_fs4
	cmp al, 'h'
	je .note_gs4
	cmp al, 'j'
	je .note_as4

	jmp .main_loop

; --- Note Handlers (Mathematically Tuned PIT Divisors) ---
.note_c4:
	mov ax, 4560			; 261.6 Hz (C4)
	mov si, str_c4
	call play_note_with_status
	jmp .main_loop

.note_cs4:
	mov ax, 4304			; 277.2 Hz (C#4)
	mov si, str_cs4
	call play_note_with_status
	jmp .main_loop

.note_d4:
	mov ax, 4063			; 293.7 Hz (D4)
	mov si, str_d4
	call play_note_with_status
	jmp .main_loop

.note_ds4:
	mov ax, 3835			; 311.1 Hz (D#4)
	mov si, str_ds4
	call play_note_with_status
	jmp .main_loop

.note_e4:
	mov ax, 3619			; 329.6 Hz (E4)
	mov si, str_e4
	call play_note_with_status
	jmp .main_loop

.note_f4:
	mov ax, 3416			; 349.2 Hz (F4)
	mov si, str_f4
	call play_note_with_status
	jmp .main_loop

.note_fs4:
	mov ax, 3224			; 370.0 Hz (F#4)
	mov si, str_fs4
	call play_note_with_status
	jmp .main_loop

.note_g4:
	mov ax, 3043			; 392.0 Hz (G4)
	mov si, str_g4
	call play_note_with_status
	jmp .main_loop

.note_gs4:
	mov ax, 2873			; 415.3 Hz (G#4)
	mov si, str_gs4
	call play_note_with_status
	jmp .main_loop

.note_a4:
	mov ax, 2711			; 440.0 Hz (A4)
	mov si, str_a4
	call play_note_with_status
	jmp .main_loop

.note_as4:
	mov ax, 2559			; 466.2 Hz (A#4)
	mov si, str_as4
	call play_note_with_status
	jmp .main_loop

.note_b4:
	mov ax, 2415			; 493.9 Hz (B4)
	mov si, str_b4
	call play_note_with_status
	jmp .main_loop

.note_c5:
	mov ax, 2280			; 523.3 Hz (C5)
	mov si, str_c5
	call play_note_with_status
	jmp .main_loop

.do_mute:
	call os_speaker_off
	call show_silent_status
	jmp .main_loop

.play_demo:
	call play_demo_melody
	jmp .main_loop

.exit:
	call os_speaker_off
	call os_clear_screen
	call os_show_cursor
	ret


; ------------------------------------------------------------------
; PLAY NOTE AND UPDATE STATUS DISPLAY
; IN: AX = PIT divisor, SI = Note description string
play_note_with_status:
	pusha
	push si
	call os_speaker_tone		; Turn on speaker with tone
	pop si

	; Clear status box (Row 19, Cols 8 to 72)
	mov bl, 00011111b		; White on Navy Blue
	mov dl, 8
	mov dh, 19
	mov si, 64
	mov di, 20
	call os_draw_block

	; Print note status
	mov dl, 10
	mov dh, 19
	call os_move_cursor
	mov si, playing_lbl
	call os_print_string

	popa
	pusha
	mov dl, 25
	mov dh, 19
	call os_move_cursor
	call os_print_string

	mov dl, 52
	mov dh, 19
	call os_move_cursor
	mov si, mute_hint_str
	call os_print_string

	popa
	ret

show_silent_status:
	pusha
	mov bl, 01110000b		; Black on Light Gray
	mov dl, 8
	mov dh, 19
	mov si, 64
	mov di, 20
	call os_draw_block

	mov dl, 10
	mov dh, 19
	call os_move_cursor
	mov si, silent_lbl
	call os_print_string

	mov dl, 48
	mov dh, 19
	call os_move_cursor
	mov si, play_hint_str
	call os_print_string

	popa
	ret


; ------------------------------------------------------------------
; PLAY DEMO MELODY (Ode to Joy theme)
play_demo_melody:
	pusha

	mov si, demo_tune_data
.tune_loop:
	lodsw
	cmp ax, 0			; End of tune?
	je .tune_done

	push ax
	mov ax, 4560
	mov si, str_demo
	call play_note_with_status
	pop ax

	call os_speaker_tone
	mov ax, 2			; Duration ~200ms
	call os_pause

	call os_speaker_off
	mov ax, 1			; Gap ~100ms
	call os_pause

	; Check if user pressed key to interrupt demo
	call os_check_for_key
	cmp al, 0
	jne .tune_done

	jmp .tune_loop

.tune_done:
	call os_speaker_off
	call show_silent_status
	popa
	ret


; ==================================================================
; DATA DEFINITIONS
; ==================================================================
	mus_kbd_title_msg	db 'GM UNIVERSITY - GMU OS 0.1 | PC SPEAKER MUSIC SYNTHESIZER', 0
	mus_kbd_footer_msg	db 'Dev: Mahi Jadhav | USN: U25E01CC022 | CSE-CC | [Esc] Return to Desktop', 0

	inner_title		db '=== PC SPEAKER PIANO KEYBOARD (UE25CS2304 OS PBL) ===', 0
	hint_keys_str		db 'Keys: [Z-M] or [1-8] White Keys | [S,D,G,H,J] Black | [P] Demo Song', 0

	playing_lbl		db 'Playing Note: [ ', 0
	silent_lbl		db 'Status: [ PC SPEAKER SILENT / MUTED ]', 0
	mute_hint_str		db '[Space: Silence note]', 0
	play_hint_str		db '[Press Z-M, 1-8, or P]', 0

	str_c4			db 'C4  - 261 Hz (Do)  ]', 0
	str_cs4			db 'C#4 - 277 Hz (Do#) ]', 0
	str_d4			db 'D4  - 293 Hz (Re)  ]', 0
	str_ds4			db 'D#4 - 311 Hz (Re#) ]', 0
	str_e4			db 'E4  - 329 Hz (Mi)  ]', 0
	str_f4			db 'F4  - 349 Hz (Fa)  ]', 0
	str_fs4			db 'F#4 - 370 Hz (Fa#) ]', 0
	str_g4			db 'G4  - 392 Hz (Sol) ]', 0
	str_gs4			db 'G#4 - 415 Hz (Sol#)]', 0
	str_a4			db 'A4  - 440 Hz (La)  ]', 0
	str_as4			db 'A#4 - 466 Hz (La#) ]', 0
	str_b4			db 'B4  - 493 Hz (Ti)  ]', 0
	str_c5			db 'C5  - 523 Hz (Do)  ]', 0
	str_demo		db 'Auto Demo Melody   ]', 0

	; Beethoven's Ode to Joy snippet (frequencies as divisors)
	; E4, E4, F4, G4, G4, F4, E4, D4, C4, C4, D4, E4, E4, D4, D4
	demo_tune_data:
		dw 3619, 3619, 3416, 3043, 3043, 3416, 3619, 4063
		dw 4560, 4560, 4063, 3619, 3619, 4063, 4063
		dw 0
