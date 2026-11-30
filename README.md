# GMU OS — Operating System Project Based Learning (PBL)

```
================================================================================
           GM UNIVERSITY, DAVANAGERE - KARNATAKA (2025-2026)
             Department of Computer Science & Engineering
         Course: UE25CS2304 — Operating System with Practice (PBL)
================================================================================
  Student Developer : Mahi Jadhav
  USN               : U25E01CC022
  Branch / Section  : CSE - CC
================================================================================
```

---

## 🚀 Quick Start (1-Click Launchers)

Double-click any of the numbered batch files directly from Windows File Explorer:

| Launcher File | Target System | Description |
| :--- | :--- | :--- |
| **`1_RUN_GMU_OS_16BIT.bat`** | **16-bit PBL OS** | Boots the primary course OS (`gmuos.flp`) in QEMU (`qemu-system-i386`). |
| **`2_BUILD_GMU_OS_16BIT.bat`** | **Rebuild 16-bit OS** | Assembles `bootload.asm`, `kernel.asm`, and `sysinfo.asm` with NASM, and updates the FAT12 disk image automatically. |
| **`3_RUN_GMU_OS_64BIT.bat`** | **64-bit Modern OS** | Boots the UEFI graphical desktop OS (`gmuos64-uefi.iso`) in QEMU (`qemu-system-x86_64`). |

*(Note: Standard aliases `run-16bit.bat`, `build-16bit.bat`, and `run.bat` are also maintained for full backward compatibility).*

---

## 📁 Repository Structure

```
D:\GMU-OS-64\
│
├── 1_RUN_GMU_OS_16BIT.bat         # [RUN] 16-bit Course PBL OS (QEMU i386)
├── 2_BUILD_GMU_OS_16BIT.bat       # [BUILD] Zero-dependency NASM + FAT12 build script
├── 3_RUN_GMU_OS_64BIT.bat         # [RUN] 64-bit Graphical UEFI OS (QEMU x86_64)
├── README.md                      # Master project documentation
├── nasm.exe                       # Netwide Assembler v3.02 portable binary
├── ndisasm.exe                    # Netwide Disassembler portable binary
│
└── GMU-OS-64/
    ├── original/
    │   └── GMU_OS_0.1_C_Oriented/ # Primary 16-bit PBL OS (Course Guideline)
    │       ├── build-gmu.ps1      # Pure PowerShell FAT12 disk injector (No ImDisk required!)
    │       ├── disk_images/       # Contains bootable gmuos.flp floppy image
    │       ├── source/            # Kernel & bootloader assembly source
    │       │   ├── bootload/      # Real-mode 512-byte MBR bootloader
    │       │   ├── features/      # CLI shell (cli.asm), screen (screen.asm), etc.
    │       │   └── kernel.asm     # Main OS kernel & system call table
    │       ├── programs/          # Applications (SYSINFO.BIN, QUIZ.BAS, EDIT, PONG...)
    │       └── c_src/             # C development files & headers (gmuos.h, gmuinfo.c)
    │
    ├── build/
    │   └── gmuos64-uefi.iso       # Bootable 64-bit UEFI CD-ROM ISO
    ├── kernel/                    # 64-bit Long-mode kernel source
    ├── applications/              # 64-bit GUI applications
    └── shell/                     # 64-bit desktop & window compositor
```

---

## 💻 System 1: 16-bit PBL Real-Mode OS (`GMU_OS_0.1_C_Oriented`)

This is the primary university submission OS matching the **UE25CS2304 PBL Technical Guideline**:

### Key Features & Customizations
- **Branded Welcome Screen**: Custom GM University header and student metadata dialog.
- **GMU Theme**: Background updated to official GMU Royal Purple (`01011111b`) and dialog boxes to high-contrast white-on-blue (`00011111b`).
- **Team Shell Prompt**: `GMUOS-T3> `
- **Enhanced Internal Commands**:
  - `HELP` : Structured command manual with usage examples.
  - `ABOUT` / `WHOAMI` : Displays student name, USN, department, and course details.
  - `CPU` : Displays processor telemetry (vendor, mode, RDTSC support, live load gauge).
  - `CLS` / `CLEAR` : Clears screen buffer.
  - `DIR` / `LS` : Detailed FAT12 file listing with dates, times, and sizes.
  - `CAT` : Views text files (e.g. `CAT PROJECT.TXT` or `CAT GMU_OS.TXT`).
  - `TIME` / `DATE` : Live Real-Time Clock (RTC) interrogation.
  - `VER` : Operating system kernel version.
  - `COPY`, `REN`, `DEL`, `SIZE` : Floppy file operations.
  - `EXIT` : Returns from CLI to graphical menu.

### Built-in Applications & Injected Files
- **`CPUMON.BIN`**: **Interactive Real-Time CPU Monitor & Stress Tester**. Displays detected processor vendor, live core clock in MHz (via RDTSC calibrated against BIOS PIT), dynamic usage bar (`[====  ] XX%`), and allows live profile switching (`[1] Idle`, `[2] Normal`, `[3] Heavy Stress`, `[4] Dynamic Pulse`).
- **`CURSOR.BIN`**: **System Cursor & Pointer Control Applet**. Allows user to configure hardware text cursor styles (Solid Block, Underline, Half Block, Hidden) and demonstrates mouse arrow pointer emulation with live typing test area. Integrated with kernel syscalls `os_set_cursor_type` and `os_get_cursor_type`.
- **`KEYBOARD.BIN`**: **PC Speaker Real-Time Musical Synthesizer**. Uses Intel 8254 PIT (ports 42h/43h) and 8255 System Control Port B (port 61h) with DirectSound audio. Features case-insensitive input, dual key mappings (White keys: `Z-M` or `1-8`, Black keys: `S, D, G, H, J`), live note/frequency feedback, and Beethoven's *Ode to Joy* demo tune (`[P]`).
- **`SYSINFO.BIN`**: Hardware and system monitor assembled with NASM. Interrogates CPU Vendor, RDTSC clock speed, active CPU status, BIOS Conventional RAM (INT 12h), video text mode, RTC clock, and student developer info.
- **`GMUINFO.BIN`**: 16-bit C application demonstrating flat binary execution and OS syscall wrappers via `gmuos.h`.
- **`PROJECT.TXT`**: Full project documentation readable inside the OS using `CAT PROJECT.TXT` or `EDIT PROJECT.TXT`.
- **`QUIZ.BAS`**: Interactive OS knowledge trivia quiz executed by the kernel's built-in BASIC interpreter.
- **`CALC.BAS`**: Mathematical calculator application executed by the kernel's BASIC interpreter.
- **Other utilities**: `EDIT.BIN` (text editor), `PONG.BIN`, `HANGMAN.BIN`, `FILEMAN.BIN`.

---

## 🪟 Windows-Style Taskbar & Desktop GUI Subsystem

Engineered directly in `source/features/desktop.asm` with full keyboard arrow and shortcut navigation:
* **2×4 Desktop Grid**:
  * **Row 2**: `[1] File Explorer` | `[2] Text Editor` | `[3] Task Manager` | `[7] Music Piano`
  * **Row 6**: `[4] Cursor Opts` | `[5] System Info` | `[6] MS-DOS CLI` | `[8] Calculator`
* **Windows Taskbar (Row 24)**:
  * `[Start (S)]` button with 3D status highlighting.
  * Quick Launch bar: `| [1]File [2]Edit [3]CPU [4]Cur [5]Sys [6]CLI [7]Mus |`.
  * Real-Time Clock (RTC) system tray.
* **Windows 95/98 Start Menu Popup**:
  * 12 unified menu entries with vertical GMU OS brand banner and 3D shadow.
  * Direct 1:1 key bindings across Desktop, Taskbar, and Start Menu.
  * Direct return to desktop upon program exit with zero lingering pause.

---

## 🖥️ System 2: 64-bit Modern Graphical OS (`GMU-OS-64`)

An advanced 64-bit operating system created for practice and capstone demonstration:
- **Bootloader**: Limine UEFI boot protocol.
- **Video Subsystem**: High-resolution 32-bpp Linear Framebuffer graphics.
- **UI & Desktop**: Floating desktop dock, mouse cursor driver, and window manager.
- **Core Subsystems**: RAM filesystem, interactive terminal shell, and embedded games.

---

## 📋 Course Milestone Implementation Checklist (Weeks 1 to 10)

| Week | Target Feature | Status | Notes / Location |
| :---: | :--- | :---: | :--- |
| **Week 1** | Toolchain Setup & Environment | ✅ **Complete** | NASM v3.02 + QEMU + PowerShell pipeline operational. |
| **Week 2** | Bootloader & Kernel Customization | ✅ **Complete** | Purple GMU theme, customized banners in `kernel.asm`. |
| **Week 3** | CLI Shell Overhaul | ✅ **Complete** | Prompt changed to `GMUOS-T3> `, `HELP` overhaul in `cli.asm`. |
| **Week 4** | New CLI Commands (`ABOUT`, `WHOAMI`, `CPU`) | ✅ **Complete** | Metadata & hardware dispatchers implemented in `cli.asm`. |
| **Week 5** | C Application Integration | ✅ **Complete** | `GMUINFO.BIN` integrated and injected into FAT12 floppy. |
| **Week 6** | System Hardware Monitor (`SYSINFO`) | ✅ **Complete** | Live BIOS INT 12h memory, RTC, CPU vendor in `SYSINFO.BIN`. |
| **Week 7** | Enhanced Directory & File Tools | ✅ **Complete** | `LS`, `CAT PROJECT.TXT`, `SIZE`, and `CLEAR` aliases active. |
| **Week 8** | Zero-Driver Windows Build Pipeline & C API | ✅ **Complete** | In-memory FAT12 injector (`build-gmu.ps1`) + `gmuos.h` API wrappers. |
| **Week 9** | Documentation & Trivia Demonstration | ✅ **Complete** | `PROJECT.TXT` and `QUIZ.BAS` interactive game on disk. |
| **Week 10** | Capstone OS Extensions (GUI, Audio, Cursor) | ✅ **Complete** | Windows Taskbar & Start Menu, PC Speaker Synthesizer, Cursor options, CPU monitor. |

---

## 🛠️ Zero-Dependency Windows Build Architecture

Unlike traditional MikeOS guides that require Linux utilities (`dd`, `mkdosfs`) or deprecated Windows kernel drivers (`ImDisk`), this project includes a **pure PowerShell FAT12 binary injector** (`build-gmu.ps1`):
1. Reads `bootload.bin` and updates the MBR boot code (preserving BIOS Parameter Block / BPB).
2. Updates `KERNEL.BIN` at Sector 33 (Offset 16896) and updates the root directory file length.
3. Automatically parses FAT12 cluster chains, frees old allocations, and injects custom application files into available sectors.
4. Updates FAT1 and FAT2 allocation tables and DOS 8.3 timestamps in memory before writing back to disk.

---
*GM University, Davanagere — Department of Computer Science & Engineering*
