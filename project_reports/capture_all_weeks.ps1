Add-Type -AssemblyName System.Drawing

function Convert-PpmToPng($ppmPath, $pngPath) {
    if (-not (Test-Path $ppmPath)) { return $false }
    $fs = [System.IO.File]::OpenRead($ppmPath)
    $reader = New-Object System.IO.BinaryReader($fs)
    
    $header = ""
    $nlCount = 0
    while ($nlCount -lt 3) {
        $b = $reader.ReadByte()
        $c = [char]$b
        $header += $c
        if ($c -eq "`n") { $nlCount++ }
    }
    
    $tokens = $header -split '\s+' | Where-Object { $_ -ne "" }
    $w = [int]$tokens[1]
    $h = [int]$tokens[2]
    
    $rawBytes = $reader.ReadBytes($w * $h * 3)
    $reader.Close()
    $fs.Close()
    
    $bmp = New-Object System.Drawing.Bitmap($w, $h, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $rect = New-Object System.Drawing.Rectangle(0, 0, $w, $h)
    $bmpData = $bmp.LockBits($rect, [System.Drawing.Imaging.ImageLockMode]::WriteOnly, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    
    $stride = $bmpData.Stride
    $ptr = $bmpData.Scan0
    $bgra = New-Object byte[] ($stride * $h)
    
    for ($y = 0; $y -lt $h; $y++) {
        $srcRow = $y * $w * 3
        $dstRow = $y * $stride
        for ($x = 0; $x -lt $w; $x++) {
            $r = $rawBytes[$srcRow + $x * 3]
            $g = $rawBytes[$srcRow + $x * 3 + 1]
            $b = $rawBytes[$srcRow + $x * 3 + 2]
            $bgra[$dstRow + $x * 3] = $b
            $bgra[$dstRow + $x * 3 + 1] = $g
            $bgra[$dstRow + $x * 3 + 2] = $r
        }
    }
    
    [System.Runtime.InteropServices.Marshal]::Copy($bgra, 0, $ptr, $bgra.Length)
    $bmp.UnlockBits($bmpData)
    $bmp.Save($pngPath, [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
    Remove-Item $ppmPath -ErrorAction SilentlyContinue
    return $true
}

$outDir = "D:/GMU-OS-64/project_reports/screenshots"

# -------------------------------------------------------------
# Part 1: 16-Bit OS Milestones (Weeks 1 to 9 + Week 10 Subsystems)
# -------------------------------------------------------------
Write-Output "=== Starting 16-bit QEMU session ==="
$qemu386 = "C:\Program Files\qemu\qemu-system-i386.exe"
$flp = "D:\GMU-OS-64\GMU-OS-64\original\GMU_OS_0.1_C_Oriented\disk_images\gmuos.flp"

$psi = New-Object System.Diagnostics.ProcessStartInfo
$psi.FileName = $qemu386
$psi.Arguments = "-m 16 -drive format=raw,file=`"$flp`",if=floppy,index=0 -boot order=a -display none -monitor stdio"
$psi.RedirectStandardInput = $true
$psi.RedirectStandardOutput = $false
$psi.UseShellExecute = $false
$proc = [System.Diagnostics.Process]::Start($psi)

function Send-Cmd($cmd) {
    $proc.StandardInput.WriteLine($cmd)
    Start-Sleep -Milliseconds 450
}

function Capture-Screen($name) {
    $ppm = "$outDir/$name.ppm"
    $png = "$outDir/$name.png"
    Send-Cmd "screendump $ppm"
    Start-Sleep -Milliseconds 400
    Convert-PpmToPng $ppm $png | Out-Null
    Write-Output "Saved: $png ($((Get-Item $png).Length) bytes)"
}

function Type-Text($text) {
    foreach ($ch in $text.ToCharArray()) {
        if ($ch -ge 'a' -and $ch -le 'z') {
            Send-Cmd "sendkey $ch"
        } elseif ($ch -ge 'A' -and $ch -le 'Z') {
            $lower = "$ch".ToLower()
            Send-Cmd "sendkey shift-$lower"
        } elseif ($ch -ge '0' -and $ch -le '9') {
            Send-Cmd "sendkey $ch"
        } elseif ($ch -eq ' ') {
            Send-Cmd "sendkey spc"
        } elseif ($ch -eq '.') {
            Send-Cmd "sendkey dot"
        } elseif ($ch -eq '-') {
            Send-Cmd "sendkey minus"
        }
        Start-Sleep -Milliseconds 60
    }
    Send-Cmd "sendkey ret"
    Start-Sleep -Milliseconds 600
}

# 1. Boot up -> Week 1: Welcome Screen & Identity
Start-Sleep -Milliseconds 1800
Capture-Screen "week01_welcome_identity"

# 2. Select Cancel (Right arrow + Enter) to enter CLI
Send-Cmd "sendkey right"
Send-Cmd "sendkey ret"
Start-Sleep -Milliseconds 700

# Week 2: Command Prompt (GMUOS-T3>)
Capture-Screen "week02_cli_prompt"

# Week 3: HELP System
Type-Text "help"
Capture-Screen "week03_shell_help"

# Week 4: ABOUT command
Type-Text "about"
Capture-Screen "week04_about_command"

# Week 5: C application (GMUINFO)
Type-Text "gmuinfo"
Capture-Screen "week05_c_application"

# Week 6: Hardware Sysinfo
Type-Text "sysinfo"
Capture-Screen "week06_hardware_sysinfo"

# Week 7: FAT12 DIR listing
Type-Text "dir"
Capture-Screen "week07_fat12_dir"

# Week 8: CURSOR options
Type-Text "cursor"
Start-Sleep -Milliseconds 500
Capture-Screen "week08_cursor_subsystem"
# Exit cursor applet (Esc or Q)
Send-Cmd "sendkey esc"
Start-Sleep -Milliseconds 500

# Week 9: CAT project.txt
Type-Text "cat project.txt"
Capture-Screen "week09_file_cat_project"

# Week 10 (16-bit): CPUMON
Type-Text "cpumon"
Start-Sleep -Milliseconds 500
Capture-Screen "week10_16bit_cpumon"
Send-Cmd "sendkey esc"
Start-Sleep -Milliseconds 500

# Week 10 (16-bit): Piano Synthesizer
Type-Text "keyboard"
Start-Sleep -Milliseconds 500
Capture-Screen "week10_16bit_piano"
Send-Cmd "sendkey esc"
Start-Sleep -Milliseconds 500

# Week 10 (16-bit): Graphical Desktop Menu
Type-Text "exit"
Start-Sleep -Milliseconds 500
Send-Cmd "sendkey ret"
Start-Sleep -Milliseconds 800
Capture-Screen "week10_16bit_desktop"

Send-Cmd "quit"
$proc.WaitForExit(3000)

# -------------------------------------------------------------
# Part 2: 64-Bit Modern UEFI OS (Week 10 Capstone Architecture)
# -------------------------------------------------------------
Write-Output "=== Starting 64-bit QEMU session ==="
$qemu64 = "C:\Program Files\qemu\qemu-system-x86_64.exe"
$edk2 = "D:\GMU-OS-64\build\edk2-x86_64-code.fd"
$iso = "D:\GMU-OS-64\build\gmuos64-uefi.iso"

$psi64 = New-Object System.Diagnostics.ProcessStartInfo
$psi64.FileName = $qemu64
$psi64.Arguments = "-drive if=pflash,format=raw,readonly=on,file=`"$edk2`" -cdrom `"$iso`" -m 512M -display none -monitor stdio"
$psi64.RedirectStandardInput = $true
$psi64.RedirectStandardOutput = $false
$psi64.UseShellExecute = $false
$proc64 = [System.Diagnostics.Process]::Start($psi64)

function Send-Cmd64($cmd) {
    $proc64.StandardInput.WriteLine($cmd)
    Start-Sleep -Milliseconds 450
}

function Capture-Screen64($name) {
    $ppm = "$outDir/$name.ppm"
    $png = "$outDir/$name.png"
    Send-Cmd64 "screendump $ppm"
    Start-Sleep -Milliseconds 400
    Convert-PpmToPng $ppm $png | Out-Null
    Write-Output "Saved: $png ($((Get-Item $png).Length) bytes)"
}

# Wait for UEFI + Limine + 64-bit kernel to initialize desktop
Start-Sleep -Milliseconds 4000
Capture-Screen64 "week10_64bit_desktop"

# Open File Explorer ([1])
Send-Cmd64 "sendkey 1"
Start-Sleep -Milliseconds 800
Capture-Screen64 "week10_64bit_file_manager"

# Press Enter on WELCOME.TXT to open Text Editor
Send-Cmd64 "sendkey ret"
Start-Sleep -Milliseconds 800
Capture-Screen64 "week10_64bit_text_editor"

# Exit Text Editor (Esc)
Send-Cmd64 "sendkey esc"
Start-Sleep -Milliseconds 500
# Exit File Explorer (Esc)
Send-Cmd64 "sendkey esc"
Start-Sleep -Milliseconds 500

# Open Cursor Options ([4])
Send-Cmd64 "sendkey 4"
Start-Sleep -Milliseconds 600
Capture-Screen64 "week10_64bit_cursor_options"
Send-Cmd64 "sendkey esc"
Start-Sleep -Milliseconds 500

# Open GMU Strike Space Shooter ([8])
Send-Cmd64 "sendkey 8"
Start-Sleep -Milliseconds 600
# Start game with Enter
Send-Cmd64 "sendkey ret"
Start-Sleep -Milliseconds 700
# Fire lasers
Send-Cmd64 "sendkey spc"
Start-Sleep -Milliseconds 200
Send-Cmd64 "sendkey right"
Start-Sleep -Milliseconds 200
Send-Cmd64 "sendkey spc"
Start-Sleep -Milliseconds 300
Capture-Screen64 "week10_64bit_shooter_game"

# Open Start Menu ([S])
Send-Cmd64 "sendkey esc"
Start-Sleep -Milliseconds 600
Send-Cmd64 "sendkey s"
Start-Sleep -Milliseconds 500
Capture-Screen64 "week10_64bit_start_menu"

Send-Cmd64 "quit"
$proc64.WaitForExit(3000)

Write-Output "=== ALL SCREENSHOTS GENERATED SUCCESSFULLY ==="
