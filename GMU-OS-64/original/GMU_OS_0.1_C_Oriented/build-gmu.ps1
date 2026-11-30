# GMU OS 16-Bit Build Script for Windows (No ImDisk required)
$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path

$nasmCandidates = @(
    (Join-Path $scriptDir "..\..\..\nasm.exe"),
    "D:\GMU-OS-64\nasm.exe",
    "$env:LOCALAPPDATA\bin\NASM\nasm.exe",
    "$env:ProgramFiles\NASM\nasm.exe"
)
$nasm = $null
foreach ($cand in $nasmCandidates) {
    if (Test-Path $cand) { $nasm = (Resolve-Path $cand).Path; break }
}
if (!$nasm) {
    $cmd = Get-Command nasm.exe -ErrorAction SilentlyContinue
    if ($cmd) { $nasm = $cmd.Source }
}
if (!$nasm) {
    Write-Error "NASM executable not found! Please place nasm.exe in the repository root or install it."
    exit 1
}

Write-Host ">>> Building GMU OS 0.1 (16-bit)..." -ForegroundColor Cyan

# 1. Ensure clean floppy baseline backup
$flpPath = Join-Path $scriptDir "disk_images\gmuos.flp"
$flpBak = Join-Path $scriptDir "disk_images\gmuos.flp.clean_backup"
$origFlp = Join-Path $scriptDir "upstream_original\mikeos.flp"

if (!(Test-Path $flpBak) -and (Test-Path $origFlp)) {
    Copy-Item $origFlp $flpBak
    Write-Host "Created clean floppy backup: $flpBak" -ForegroundColor Green
}

# 2. Assemble bootloader
Write-Host "Assembling bootloader..." -ForegroundColor Yellow
$bootDir = Join-Path $scriptDir "source\bootload"
Push-Location $bootDir
try {
    & $nasm -O0 -f bin -o bootload.bin bootload.asm
} finally {
    Pop-Location
}

# 3. Assemble kernel
Write-Host "Assembling kernel..." -ForegroundColor Yellow
$srcDir = Join-Path $scriptDir "source"
Push-Location $srcDir
try {
    & $nasm -O0 -f bin -o kernel.bin kernel.asm
} finally {
    Pop-Location
}

# 4. Assemble sysinfo and cpumon utilities if present
$progDir = Join-Path $scriptDir "programs"
if (Test-Path (Join-Path $progDir "sysinfo.asm")) {
    Write-Host "Assembling SYSINFO.ASM..." -ForegroundColor Yellow
    Push-Location $progDir
    try {
        & $nasm -O0 -f bin -o sysinfo.bin sysinfo.asm
    } finally {
        Pop-Location
    }
}
if (Test-Path (Join-Path $progDir "cpumon.asm")) {
    Write-Host "Assembling CPUMON.ASM..." -ForegroundColor Yellow
    Push-Location $progDir
    try {
        & $nasm -O0 -f bin -o cpumon.bin cpumon.asm
    } finally {
        Pop-Location
    }
}
if (Test-Path (Join-Path $progDir "cursor.asm")) {
    Write-Host "Assembling CURSOR.ASM..." -ForegroundColor Yellow
    Push-Location $progDir
    try {
        & $nasm -O0 -f bin -o cursor.bin cursor.asm
    } finally {
        Pop-Location
    }
}
if (Test-Path (Join-Path $progDir "keyboard.asm")) {
    Write-Host "Assembling KEYBOARD.ASM..." -ForegroundColor Yellow
    Push-Location $progDir
    try {
        & $nasm -O0 -f bin -o keyboard.bin keyboard.asm
    } finally {
        Pop-Location
    }
}

# 5. Read baseline floppy image and update
Write-Host "Updating floppy image..." -ForegroundColor Yellow
$flpBytes = [System.IO.File]::ReadAllBytes($flpBak)

# Sector 0: Bootloader code (keep first 3 bytes jump and BPB from original floppy)
$bootBytes = [System.IO.File]::ReadAllBytes((Join-Path $bootDir "bootload.bin"))
[Array]::Copy($bootBytes, 62, $flpBytes, 62, 448)

# FAT12 Helper Functions
function Add-Fat12File($flp, $fileName, $fileBytes) {
    $parts = $fileName.ToUpper().Split(".")
    $base = $parts[0].PadRight(8, ' ').Substring(0, 8)
    $ext = if ($parts.Length -gt 1) { $parts[1].PadRight(3, ' ').Substring(0, 3) } else { "   " }
    $fullName = $base + $ext
    $nameBytes = [System.Text.Encoding]::ASCII.GetBytes($fullName)

    $rootDirOffset = 19 * 512
    $targetDirEntry = -1
    $existingStartCluster = 0

    for ($i = 0; $i -lt 224; $i++) {
        $entryOffset = $rootDirOffset + ($i * 32)
        $firstByte = $flp[$entryOffset]
        
        $match = $true
        for ($b = 0; $b -lt 11; $b++) {
            if ($flp[$entryOffset + $b] -ne $nameBytes[$b]) { $match = $false; break }
        }
        if ($match) {
            $targetDirEntry = $entryOffset
            $existingStartCluster = [BitConverter]::ToUInt16($flp, $entryOffset + 26)
            break
        }
        if (($targetDirEntry -eq -1) -and ($firstByte -eq 0x00 -or $firstByte -eq 0xE5)) {
            $targetDirEntry = $entryOffset
        }
    }

    function Get-Fat($c) {
        $offset = 512 + [math]::Floor($c * 3 / 2)
        $w = [int]$flp[$offset] + ([int]$flp[$offset+1] -shl 8)
        if ($c % 2 -eq 0) { return ($w -band 0x0FFF) }
        else { return (($w -shr 4) -band 0x0FFF) }
    }
    function Set-Fat($c, $val) {
        for ($f = 0; $f -lt 2; $f++) {
            $offset = 512 + ($f * 4608) + [math]::Floor($c * 3 / 2)
            if ($c % 2 -eq 0) {
                $flp[$offset] = [byte]($val -band 0xFF)
                $flp[$offset+1] = [byte](([int]($flp[$offset+1] -band 0xF0) -bor (($val -shr 8) -band 0x0F)))
            } else {
                $flp[$offset] = [byte](([int]($flp[$offset] -band 0x0F) -bor (($val -shl 4) -band 0xF0)))
                $flp[$offset+1] = [byte](($val -shr 4) -band 0xFF)
            }
        }
    }

    if ($existingStartCluster -ge 2 -and $existingStartCluster -lt 2848) {
        $cur = $existingStartCluster
        while ($cur -ge 2 -and $cur -lt 0x0FF8) {
            $next = Get-Fat $cur
            Set-Fat $cur 0
            $cur = $next
        }
    }

    $clustersNeeded = [math]::Ceiling($fileBytes.Length / 512)
    if ($clustersNeeded -eq 0) { $clustersNeeded = 1 }

    $allocated = @()
    for ($c = 359; $c -lt 2848; $c++) {
        if ((Get-Fat $c) -eq 0) {
            $allocated += $c
            if ($allocated.Count -eq $clustersNeeded) { break }
        }
    }

    for ($idx = 0; $idx -lt $allocated.Count; $idx++) {
        $curCluster = $allocated[$idx]
        if ($idx -eq $allocated.Count - 1) {
            Set-Fat $curCluster 0x0FFF
        } else {
            Set-Fat $curCluster $allocated[$idx + 1]
        }

        $dataOffset = (33 + ($curCluster - 2)) * 512
        $chunkStart = $idx * 512
        $chunkLen = [math]::Min(512, $fileBytes.Length - $chunkStart)
        if ($chunkLen -gt 0) {
            [Array]::Copy($fileBytes, $chunkStart, $flp, $dataOffset, $chunkLen)
        }
        if ($chunkLen -lt 512) {
            [Array]::Clear($flp, $dataOffset + $chunkLen, 512 - $chunkLen)
        }
    }

    [Array]::Copy($nameBytes, 0, $flp, $targetDirEntry, 11)
    $flp[$targetDirEntry + 11] = 0x20
    $now = Get-Date
    $dosTime = [uint16](($now.Hour -shl 11) -bor ($now.Minute -shl 5) -bor ($now.Second / 2))
    $dosDate = [uint16]((($now.Year - 1980) -shl 9) -bor ($now.Month -shl 5) -bor $now.Day)
    [Array]::Copy([BitConverter]::GetBytes($dosTime), 0, $flp, $targetDirEntry + 22, 2)
    [Array]::Copy([BitConverter]::GetBytes($dosDate), 0, $flp, $targetDirEntry + 24, 2)
    [Array]::Copy([BitConverter]::GetBytes([uint16]$allocated[0]), 0, $flp, $targetDirEntry + 26, 2)
    [Array]::Copy([BitConverter]::GetBytes([uint32]$fileBytes.Length), 0, $flp, $targetDirEntry + 28, 4)
}

# 6. Inject KERNEL.BIN
Write-Host "Injecting KERNEL.BIN into FAT12 floppy..." -ForegroundColor Green
$kernelBytes = [System.IO.File]::ReadAllBytes((Join-Path $srcDir "kernel.bin"))
Add-Fat12File $flpBytes "KERNEL.BIN" $kernelBytes

# 7. Inject custom files
$filesToInject = @("SYSINFO.BIN", "CPUMON.BIN", "CURSOR.BIN", "KEYBOARD.BIN", "PROJECT.TXT", "QUIZ.BAS", "CALC.BAS", "GMUINFO.BIN", "GMU_OS.TXT")
foreach ($fname in $filesToInject) {
    $fpath = Join-Path $progDir $fname
    if (Test-Path $fpath) {
        Write-Host "Injecting $fname into FAT12 floppy..." -ForegroundColor Green
        $fb = [System.IO.File]::ReadAllBytes($fpath)
        Add-Fat12File $flpBytes $fname $fb
    }
}

$written = $false
try {
    [System.IO.File]::WriteAllBytes($flpPath, $flpBytes)
    $written = $true
} catch {
    Write-Host "[WARNING] gmuos.flp is in use by QEMU. Writing to gmuos_new.flp..." -ForegroundColor Yellow
    $flpNewPath = Join-Path $scriptDir "disk_images\gmuos_new.flp"
    [System.IO.File]::WriteAllBytes($flpNewPath, $flpBytes)
}

# Also write to root disk_images folder
try {
    $rootFlpDir = "D:\GMU-OS-64\disk_images"
    if (-not (Test-Path $rootFlpDir)) { New-Item -ItemType Directory -Path $rootFlpDir -Force | Out-Null }
    [System.IO.File]::WriteAllBytes((Join-Path $rootFlpDir "gmuos.flp"), $flpBytes)
} catch {}

# Also copy to external folder if accessible
try {
    $extFlp = "D:\GMU_OS_0.1_C_Oriented\GMU_OS_0.1_C_Oriented\disk_images\gmuos.flp"
    if (Test-Path "D:\GMU_OS_0.1_C_Oriented\GMU_OS_0.1_C_Oriented\disk_images") {
        [System.IO.File]::WriteAllBytes($extFlp, $flpBytes)
    }
} catch {}

Write-Host ">>> GMU OS 0.1 build successfully completed!" -ForegroundColor Green
