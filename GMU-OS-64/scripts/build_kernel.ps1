param(
    [string]$ZigPath = "D:\GMU-OS-64\zig-x86_64-windows-0.17.1\zig.exe",
    [string]$RootDir = "D:\GMU-OS-64\GMU-OS-64"
)

$ErrorActionPreference = "Stop"

Set-Location $RootDir
$BuildDir = Join-Path $RootDir "build"
if (!(Test-Path $BuildDir)) {
    New-Item -ItemType Directory -Path $BuildDir | Out-Null
}

$CFlags = @(
    "-target", "x86_64-freestanding",
    "-ffreestanding",
    "-fno-stack-protector",
    "-fno-pic",
    "-fno-pie",
    "-mcmodel=kernel",
    "-mno-red-zone",
    "-mno-mmx",
    "-mno-sse",
    "-mno-sse2",
    "-O2",
    "-Wall",
    "-Wextra",
    "-Iinclude"
)

$Sources = @(
    @{ Src = "kernel/core/string.c"; Obj = "build/string.o" },
    @{ Src = "kernel/core/main.c"; Obj = "build/main.o" },
    @{ Src = "kernel/arch/x86_64/interrupts/idt.c"; Obj = "build/idt.o" },
    @{ Src = "kernel/arch/x86_64/interrupts/interrupt.c"; Obj = "build/interrupt.o" },
    @{ Src = "kernel/arch/x86_64/interrupts/timer.c"; Obj = "build/timer.o" },
    @{ Src = "kernel/arch/x86_64/interrupts/isr_stubs.S"; Obj = "build/isr_stubs.o"; IsAsm = $true },
    @{ Src = "kernel/drivers/audio/speaker.c"; Obj = "build/speaker.o" },
    @{ Src = "kernel/drivers/video/framebuffer.c"; Obj = "build/framebuffer.o" },
    @{ Src = "kernel/graphics/draw.c"; Obj = "build/draw.o" },
    @{ Src = "kernel/graphics/desktop.c"; Obj = "build/desktop.o" },
    @{ Src = "kernel/graphics/font.c"; Obj = "build/font.o" },
    @{ Src = "kernel/drivers/input/keyboard.c"; Obj = "build/keyboard.o" },
    @{ Src = "kernel/drivers/input/ps2.c"; Obj = "build/ps2.o" },
    @{ Src = "kernel/drivers/input/mouse.c"; Obj = "build/mouse.o" },
    @{ Src = "kernel/fs/fs.c"; Obj = "build/fs.o" },
    @{ Src = "applications/app_manager.c"; Obj = "build/app_manager.o" },
    @{ Src = "applications/file_manager/file_manager.c"; Obj = "build/file_manager.o" },
    @{ Src = "applications/editor/editor.c"; Obj = "build/editor.o" },
    @{ Src = "applications/games/shooter/shooter.c"; Obj = "build/shooter.o" },
    @{ Src = "applications/music/piano.c"; Obj = "build/piano.o" },
    @{ Src = "applications/cpumon/cpumon.c"; Obj = "build/cpumon.o" },
    @{ Src = "applications/cursor/cursor_options.c"; Obj = "build/cursor_options.o" },
    @{ Src = "shell/shell.c"; Obj = "build/shell.o" }
)

Write-Host "=== Compiling GMU OS 64 Kernel Objects ==="
$Objects = @()
foreach ($item in $Sources) {
    $src = $item.Src
    $obj = $item.Obj
    $Objects += $obj

    Write-Host "  CC $src -> $obj"
    if ($item.IsAsm) {
        & $ZigPath cc -target x86_64-freestanding -c $src -o $obj
    } else {
        & $ZigPath cc @CFlags -c $src -o $obj
    }
    if ($LASTEXITCODE -ne 0) {
        Write-Error "Failed to compile $src"
        exit 1
    }
}

Write-Host "=== Linking gmuos64.elf ==="
$KernelElf = "build/gmuos64.elf"
$LdArgs = @(
    "ld.lld",
    "-m", "elf_x86_64",
    "-nostdlib",
    "-static",
    "-z", "max-page-size=0x1000",
    "-T", "kernel/linker.ld",
    "-o", $KernelElf
) + $Objects

& $ZigPath @LdArgs
if ($LASTEXITCODE -ne 0) {
    Write-Error "Failed to link kernel ELF"
    exit 1
}

$elfInfo = Get-Item $KernelElf
Write-Host "SUCCESS: Kernel built! Size: $($elfInfo.Length) bytes ($($elfInfo.FullName))"
