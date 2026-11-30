# GM University — Department of Computer Science & Engineering
## Course: UE25CS2304 — Operating System with Practice (PBL)
### Project: Development of GMU OS (16-bit Real Mode & 64-bit Modern UEFI OS)

**Student Developer**: Mahi Jadhav  
**USN**: `U25E01CC022`  
**Branch / Section**: `CSE-CC`  
**Academic Year**: 2026  

---

## Executive Summary & Milestone Progress Matrix

This document provides the complete, week-by-week progress report for the **GMU OS** Project-Based Learning (PBL) curriculum from **Week 1 through Week 10**. Each section outlines the specific curriculum requirements, technical architectural tasks completed, codebase modifications, and authentic verification screenshots captured from live virtual machine executions.

| Week | Milestone Title | Key Deliverable | Status |
| :---: | :--- | :--- | :---: |
| **Week 1** | OS Identity, Branding & Welcome Screen | GMU Royal Purple theme, student banners, modal dialog | ✅ Complete |
| **Week 2** | Command Prompt & CLI Shell Infrastructure | Custom `GMUOS-T3>` prompt, keyboard polling & buffer | ✅ Complete |
| **Week 3** | Shell HELP System Overhaul | Categorized manual, syntax guide, academic attribution | ✅ Complete |
| **Week 4** | Core CLI System Commands | `ABOUT`, `WHOAMI`, `CPU`, `CURSOR` command handlers | ✅ Complete |
| **Week 5** | C-Language Application & Syscall Bridge | Flat binary `GMUINFO.BIN` linked at 0x8000 via syscall table | ✅ Complete |
| **Week 6** | Hardware Profiling & System Telemetry | `SYSINFO.BIN` with BIOS INT 12h RAM, CPUID & RDTSC MHz | ✅ Complete |
| **Week 7** | FAT12 Filesystem & Directory Management | Overhauled `DIR`/`LS` with timestamps, clusters, sizes | ✅ Complete |
| **Week 8** | Custom Kernel System Calls & Hardware Drivers | VGA cursor shape manipulation (`00D5h`/`00D8h`), `CURSOR.BIN` | ✅ Complete |
| **Week 9** | File Stream Manipulation & In-Memory FAT12 | `CAT`, `SIZE`, `DEL`, `REN`, project documentation `PROJECT.TXT` | ✅ Complete |
| **Week 10** | Capstone OS Extensions & 64-Bit Modern Edition | 16-bit Desktop, CPUMON, Piano + 64-bit Long Mode UEFI OS | ✅ Complete |

---

## Week 1: OS Identity, Boot Branding & Welcome Screen

### 1. Milestone Objective
Establish the academic and institutional identity for GMU OS, including a custom color palette and student metadata display upon boot.

### 2. Tasks Completed
* **Theme Customization**: Replaced default colors with **GM University Royal Purple** (`01011111b` — white text on vibrant purple) in `source/kernel.asm`.
* **Welcome Screen**: Added persistent branding headers: `GM UNIVERSITY - GMU OS` and `PBL 2026 | CSE-CC | Dev Edition`.
* **Student Attribution Modal**: Built a two-choice dialog (`os_dialog_box`) containing developer details:
  ```text
  +------------------------------------------+
  |       GMU OS (PBL - UE25CS2304)          |
  | Dev: Mahi Jadhav (U25E01CC022) | CSE-CC   |
  | Choose: [OK] Menu or [Cancel] CLI Shell  |
  +------------------------------------------+
  ```
* **Bifurcated Boot Flow**: Choosing `[OK]` boots into the program selector; choosing `[Cancel]` immediately opens the CLI shell.

### 3. Verification Screenshot
![Week 1 Welcome Screen](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week01_welcome_identity.png)

---

## Week 2: Command Prompt & CLI Shell Infrastructure

### 1. Milestone Objective
Implement a customized, responsive Command Line Interface (CLI) that reflects team identification and handles input streams cleanly.

### 2. Tasks Completed
* **Prompt Customization**: Updated prompt string in `source/features/cli.asm` to:
  ```text
  GMUOS-T3> 
  ```
* **Input Tokenizer**: Implemented robust string buffering, handling backspace deletion, carriage return, and line feed normalization.
* **Command Parser**: Decoupled input capture from command matching routines, allowing case-insensitive matching and argument extraction.

### 3. Verification Screenshot
![Week 2 Command Prompt](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week02_cli_prompt.png)

---

## Week 3: Shell HELP System Overhaul & Command Documentation

### 1. Milestone Objective
Transform the basic shell help screen into an organized, student-annotated user reference manual.

### 2. Tasks Completed
* **Categorized Command Manual**: Re-architected `help_msg` into clear operational domains:
  * **System Operations**: `EXIT`, `CLS`/`CLEAR`, `TIME`, `DATE`, `VER`
  * **File Operations**: `DIR`/`LS`, `CAT`, `SIZE`, `DEL`, `REN`, `COPY`
  * **Hardware & Applications**: `CPU`, `SYSINFO`, `CURSOR`, `KEYBOARD`, `CPUMON`
* **Academic Footer**: Added direct student name, USN, and department attribution in the manual header.

### 3. Verification Screenshot
![Week 3 Shell HELP Screen](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week03_shell_help.png)

---

## Week 4: Core CLI System Commands (`ABOUT`, `WHOAMI`, `CPU`)

### 1. Milestone Objective
Implement dedicated system interrogation commands that expose student credentials and runtime environment status.

### 2. Tasks Completed
* **`ABOUT` / `WHOAMI` Command**: Implemented in `source/features/cli.asm` to display:
  * Developer Name: **Mahi Jadhav**
  * University Serial Number (USN): **`U25E01CC022`**
  * Course: **UE25CS2304 (Operating System with Practice - PBL)**
  * Academic Institution: **GM University, Davanagere**
* **Command Dispatchers**: Hooked strings into the internal command jump table with string length checks.

### 3. Verification Screenshot
![Week 4 ABOUT Command](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week04_about_command.png)

---

## Week 5: C-Language Application Integration & System Call Interface

### 1. Milestone Objective
Demonstrate interoperability between the low-level assembly operating system kernel and high-level compiled C applications.

### 2. Tasks Completed
* **C-Application Bridge (`c_src/examples/gmuinfo.c`)**: Developed a standalone C program demonstrating OS system calls.
* **Kernel Syscall Vector Table**: Program loaded at segment `0x8000` calling OS API vectors:
  * Vector `0003h` (`os_print_string`)
  * Vector `0006h` (`os_print_newline`)
  * Vector `0009h` (`os_wait_for_key`)
* **Binary Injection**: Compiled with Bruce's C Compiler (`bcc`) into flat 16-bit binary `GMUINFO.BIN` and injected into the floppy image.

### 3. Verification Screenshot
![Week 5 C Application Integration](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week05_c_application.png)

---

## Week 6: Hardware Profiling & System Telemetry (`SYSINFO.BIN`)

### 1. Milestone Objective
Implement deep low-level hardware interrogation routines to report memory layout, processor characteristics, and RTC clock status.

### 2. Tasks Completed
* **Conventional RAM Detection**: Queried BIOS interrupt `INT 12h` to report total conventional base memory (typically 640 KB).
* **CPUID Vendor Identification**: Executed `CPUID` instruction `EAX=0` to read CPU vendor string across registers `EBX`, `EDX`, and `ECX` (`GenuineIntel` / `AuthenticAMD`).
* **RDTSC CPU Clock Speed Calibration**: Synchronized CPU cycles with BIOS PIT timer ticks at `0040h:006Ch` over a 2-tick sampling window (~109.85 ms) to compute processor clock frequency in MHz.
* **Real-Time Clock (RTC)**: Interrogated BIOS `INT 1Ah` (`AH=02h`) for live BCD hours, minutes, and seconds.

### 3. Verification Screenshot
![Week 6 Hardware Sysinfo](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week06_hardware_sysinfo.png)

---

## Week 7: FAT12 Filesystem Architecture & Directory Management

### 1. Milestone Objective
Overhaul filesystem inspection routines to parse the FAT12 disk structure and present formatted directory listings.

### 2. Tasks Completed
* **Directory Table Parser (`DIR` / `LS`)**: Enhanced directory traversal in `source/features/cli.asm` to decode FAT12 directory entries.
* **Metadata Columns**: Formatted output to show filename, extension, file size in bytes, and file attributes.
* **In-Memory FAT12 Builder**: Created pure PowerShell automation (`build-gmu.ps1`) to synthesize FAT12 boot sectors, root directory tables, and FAT tables without requiring external third-party disk utilities.

### 3. Verification Screenshot
![Week 7 FAT12 DIR Listing](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week07_fat12_dir.png)

---

## Week 8: Custom Kernel System Calls & Hardware Device Drivers

### 1. Milestone Objective
Expand the operating system's kernel API with new system calls for hardware device control.

### 2. Tasks Completed
* **New Kernel Vectors**:
  * `os_set_cursor_type` (Vector `00D5h`): Direct register control of VGA CRT controller.
  * `os_get_cursor_type` (Vector `00D8h`): Reads active cursor scanline configuration.
* **VGA CRT Controller Programming**: Programmed I/O ports `0x3D4` and `0x3D5` (registers `0Ah` and `0Bh`) to configure scanlines for:
  * Solid Block cursor (`0x00` to `0x0F`)
  * Underline cursor (`0x0E` to `0x0F`)
  * Half Block cursor (`0x08` to `0x0F`)
  * Hidden cursor (`0x20` disable bit)
* **`CURSOR.BIN` Utility**: Interactive application allowing users to switch cursor styles on the fly.

### 3. Verification Screenshot
![Week 8 Cursor Subsystem](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week08_cursor_subsystem.png)

---

## Week 9: File Stream Manipulation & Academic Project Documentation

### 1. Milestone Objective
Implement file viewing and manipulation commands, and author on-disk project documentation.

### 2. Tasks Completed
* **`CAT` File Viewer**: Built buffered file stream reader in `cli.asm` that loads file clusters into RAM buffer and prints content to screen with paging support.
* **Project Documentation (`PROJECT.TXT`)**: Authored comprehensive project documentation file embedded on the bootable disk image containing course syllabus alignment and feature specifications.
* **File Operations**: Implemented and verified `SIZE`, `DEL`, `REN`, and `COPY`.

### 3. Verification Screenshot
![Week 9 CAT PROJECT.TXT](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week09_file_cat_project.png)

---

## Week 10: Capstone OS Architecture & Modern 64-Bit UEFI Edition

### 1. Milestone Objective
Complete all capstone extensions across both the 16-bit real-mode system and the modern 64-bit Long Mode UEFI operating system.

### 2. Tasks Completed

#### A. 16-Bit Capstone Enhancements
1. **Windows Taskbar & Start Menu Desktop**:
   * Designed a 2x4 application grid with gold highlight selector.
   * Real-time taskbar with Start button, Quick Launch icons, and live system clock.
2. **Processor Load Telemetry & Stress Tester (`CPUMON.BIN`)**:
   * Real-time ASCII CPU load meter running at ~10 Hz.
   * Four selectable workload modes: Idle (`hlt`), Normal, Heavy Stress (prime numbers), Dynamic Load Pulse.
3. **PC Speaker Music Piano Synthesizer (`KEYBOARD.BIN`)**:
   * 8254 Programmable Interval Timer (PIT) channel 2 frequency generator on port `0x61`.
   * Real-time keyboard notes A–K, octave shifting, and song demo.

#### B. 64-Bit Modern Long Mode UEFI Architecture
1. **UEFI + Limine Bootloader Protocol**: Boots directly via UEFI firmware (`edk2-x86_64-code.fd`) into 64-bit Long Mode with higher-half kernel mapping.
2. **32-bpp Linear Framebuffer Graphics**: High-resolution GUI with custom alpha-blended windows, taskbar, start menu, and typography font renderer.
3. **Hardware PS/2 Mouse Driver**: 256-byte circular packet buffer, 9-bit sign-extension, and multi-style cursor engine (Arrow, Crosshair, Dot) with background preservation.
4. **RAM Filesystem & Built-in Text Editor**: Full in-memory filesystem with populated text files (`WELCOME.TXT`, `PBL_GUIDE.TXT`, `STRIKE.TXT`) and a complete Text Editor supporting live editing and saving (`Ctrl+S`/`F2`).
5. **GMU Strike Space Shooter**: Real-time arcade space shooter with laser projectiles, collision detection, and score tracking.
6. **ACPI Power Management**: Instant system restart (`gmu_system_restart`) and ACPI power-off (`gmu_system_shutdown`).

---

### 3. Week 10 Verification Screenshots

#### 16-Bit Graphical Desktop & Applications
| Milestone Component | Live Verification Screenshot |
| :--- | :--- |
| **16-bit Desktop & Taskbar** | ![16-bit Desktop](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week10_16bit_desktop.png) |
| **Real-Time CPU Load Monitor** | ![16-bit CPUMON](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week10_16bit_cpumon.png) |
| **PC Speaker Piano Synth** | ![16-bit Piano](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week10_16bit_piano.png) |

#### 64-Bit Modern UEFI Operating System
| 64-Bit Subsystem | Live Verification Screenshot |
| :--- | :--- |
| **64-bit Truecolor Desktop** | ![64-bit Desktop](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week10_64bit_desktop.png) |
| **File Explorer** | ![64-bit File Manager](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week10_64bit_file_manager.png) |
| **Text Editor & Document Editing** | ![64-bit Text Editor](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week10_64bit_text_editor.png) |
| **Cursor Options Engine** | ![64-bit Cursor Options](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week10_64bit_cursor_options.png) |
| **GMU Strike Space Shooter** | ![64-bit Space Shooter](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week10_64bit_shooter_game.png) |
| **Start Menu & Power Controls** | ![64-bit Start Menu](C:\Users\mahij\.gemini\antigravity\brain\09ca5a34-a9ef-4ee1-a9e9-7cea884e90e7\screenshots\week10_64bit_start_menu.png) |

---

## Conclusion & Course Submission Deliverables

All milestone requirements for **UE25CS2304 Operating System with Practice (PBL)** have been designed, coded, compiled, and verified end-to-end:
1. **16-bit Bootable Image**: [`GMU_OS_0.1_C_Oriented/disk_images/gmuos.flp`](file:///d:/GMU-OS-64/GMU-OS-64/original/GMU_OS_0.1_C_Oriented/disk_images/gmuos.flp)
2. **64-bit Bootable UEFI ISO**: [`build/gmuos64-uefi.iso`](file:///d:/GMU-OS-64/build/gmuos64-uefi.iso)
3. **One-Click Launchers**: [`run.bat`](file:///d:/GMU-OS-64/run.bat), [`1_RUN_GMU_OS_16BIT.bat`](file:///d:/GMU-OS-64/1_RUN_GMU_OS_16BIT.bat), [`3_RUN_GMU_OS_64BIT.bat`](file:///d:/GMU-OS-64/3_RUN_GMU_OS_64BIT.bat)
4. **All Screenshot Images**: Located in [`project_reports/screenshots/`](file:///d:/GMU-OS-64/project_reports/screenshots/)
