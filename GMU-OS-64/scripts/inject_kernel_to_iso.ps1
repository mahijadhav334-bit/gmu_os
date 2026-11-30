param(
    [string]$IsoPath = "D:\GMU-OS-64\build\gmuos64-uefi.iso",
    [string]$KernelPath = "D:\GMU-OS-64\GMU-OS-64\build\gmuos64.elf",
    [string]$IsoRootKernel = "D:\GMU-OS-64\GMU-OS-64\iso_root\boot\gmuos64.elf"
)

$ErrorActionPreference = "Stop"

Write-Host "=== Packaging 64-Bit Kernel into UEFI ISO ==="

# 1. Update iso_root
if (Test-Path $KernelPath) {
    Copy-Item $KernelPath -Destination $IsoRootKernel -Force
    Write-Host "Copied $KernelPath to $IsoRootKernel"
} else {
    Write-Error "Kernel binary not found at $KernelPath"
    exit 1
}

# 2. Backup original ISO if backup doesn't exist yet
$bakPath = "$IsoPath.original.bak"
if (!(Test-Path $bakPath)) {
    Copy-Item $IsoPath -Destination $bakPath -Force
    Write-Host "Created backup of original ISO at $bakPath"
}

# Read base ISO bytes (from backup or fresh base)
$baseBytes = [System.IO.File]::ReadAllBytes($bakPath)
$kernelBytes = [System.IO.File]::ReadAllBytes($KernelPath)

$kernelLen = $kernelBytes.Length
$origIsoLen = $baseBytes.Length
$lba = [uint32]($origIsoLen / 2048)  # 1431

$kernelSectors = [uint32][Math]::Ceiling($kernelLen / 2048.0)
$newVolSize = $lba + $kernelSectors
$paddedKernelLen = $kernelSectors * 2048

Write-Host "Kernel Size: $kernelLen bytes ($kernelSectors sectors)"
Write-Host "New Extent LBA: $lba"
Write-Host "New Volume Size: $newVolSize sectors ($($newVolSize * 2048) bytes)"

# Function to write 32-bit both-endian (little endian then big endian)
function Set-BothEndian32([byte[]]$arr, [int]$offset, [uint32]$val) {
    $arr[$offset + 0] = [byte]($val -band 0xFF)
    $arr[$offset + 1] = [byte](($val -shr 8) -band 0xFF)
    $arr[$offset + 2] = [byte](($val -shr 16) -band 0xFF)
    $arr[$offset + 3] = [byte](($val -shr 24) -band 0xFF)

    $arr[$offset + 4] = [byte](($val -shr 24) -band 0xFF)
    $arr[$offset + 5] = [byte](($val -shr 16) -band 0xFF)
    $arr[$offset + 6] = [byte](($val -shr 8) -band 0xFF)
    $arr[$offset + 7] = [byte]($val -band 0xFF)
}

# 3. Update Sector 22 (ISO 9660 / Rock Ridge /BOOT directory record for GMUOS64.ELF)
# Offset 0xB0C0: Record length 124
Set-BothEndian32 $baseBytes 0xB0C2 ([uint32]$lba)
Set-BothEndian32 $baseBytes 0xB0CA ([uint32]$kernelLen)
Write-Host "Updated Sector 22 (ISO 9660 /BOOT record at 0xB0C0): LBA=$lba, Len=$kernelLen"

# 4. Update Sector 30 (Joliet /boot directory record for gmuos64.elf)
# Offset 0xF044: Record length 56
Set-BothEndian32 $baseBytes 0xF046 ([uint32]$lba)
Set-BothEndian32 $baseBytes 0xF04E ([uint32]$kernelLen)
Write-Host "Updated Sector 30 (Joliet /boot record at 0xF044): LBA=$lba, Len=$kernelLen"

# 5. Update Sector 16 (Primary Volume Descriptor) Volume Space Size at offset 0x8050
Set-BothEndian32 $baseBytes (16 * 2048 + 80) ([uint32]$newVolSize)
Write-Host "Updated Sector 16 (PVD VolSize at 0x8050): VolSize=$newVolSize"

# 6. Update Sector 18 (Supplementary Volume Descriptor / Joliet) Volume Space Size at offset 0x9050
Set-BothEndian32 $baseBytes (18 * 2048 + 80) ([uint32]$newVolSize)
Write-Host "Updated Sector 18 (SVD VolSize at 0x9050): VolSize=$newVolSize"

# 7. Construct new ISO
$outStream = [System.IO.File]::Create($IsoPath)
$outStream.Write($baseBytes, 0, $origIsoLen)
$outStream.Write($kernelBytes, 0, $kernelLen)

$padLen = $paddedKernelLen - $kernelLen
if ($padLen -gt 0) {
    $pad = New-Object byte[] $padLen
    $outStream.Write($pad, 0, $padLen)
}
$outStream.Close()

# Also sync to D:\GMU-OS-64\GMU-OS-64\build\gmuos64-uefi.iso
$subIso = "D:\GMU-OS-64\GMU-OS-64\build\gmuos64-uefi.iso"
Copy-Item $IsoPath -Destination $subIso -Force

$newInfo = Get-Item $IsoPath
Write-Host "SUCCESS: Generated UEFI ISO at $IsoPath ($($newInfo.Length) bytes)"
Write-Host "Synchronized to $subIso"
