# Embeds a Windows .ico into v0idrun.exe without any extra tooling.
# TCC cannot compile resources, so this uses the built-in Win32 UpdateResource API.
param(
    [Parameter(Mandatory=$true)][string]$Exe,
    [Parameter(Mandatory=$true)][string]$Ico
)

$ErrorActionPreference = 'Stop'

if (-not (Test-Path -LiteralPath $Exe)) { throw "EXE not found: $Exe" }
if (-not (Test-Path -LiteralPath $Ico)) { throw "ICO not found: $Ico" }

Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class IconResource {
    [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
    public static extern IntPtr BeginUpdateResource(string fileName, bool deleteExistingResources);
    [DllImport("kernel32.dll", SetLastError = true)]
    public static extern bool UpdateResource(IntPtr hUpdate, IntPtr type, IntPtr name, ushort language, byte[] data, uint dataSize);
    [DllImport("kernel32.dll", SetLastError = true)]
    public static extern bool EndUpdateResource(IntPtr hUpdate, bool discard);
}
"@

$bytes = [System.IO.File]::ReadAllBytes((Resolve-Path -LiteralPath $Ico).Path)
if ($bytes.Length -lt 6) { throw "ICO too small" }

$reserved = [BitConverter]::ToUInt16($bytes, 0)
$type     = [BitConverter]::ToUInt16($bytes, 2)
$count    = [BitConverter]::ToUInt16($bytes, 4)
if ($reserved -ne 0 -or $type -ne 1 -or $count -le 0) { throw "Not a valid .ico file" }
if ($bytes.Length -lt 6 + 16 * $count) { throw "Truncated .ico directory" }

$entries = @()
for ($i = 0; $i -lt $count; $i++) {
    $o = 6 + 16 * $i
    $len  = [BitConverter]::ToUInt32($bytes, $o + 8)
    $off  = [BitConverter]::ToUInt32($bytes, $o + 12)
    if ($off + $len -gt $bytes.Length) { throw "Invalid .ico entry $i" }
    $data = New-Object byte[] $len
    [Array]::Copy($bytes, [int]$off, $data, 0, [int]$len)
    $entries += [pscustomobject]@{
        B      = $bytes[$o]
        H      = $bytes[$o + 1]
        Colors = $bytes[$o + 2]
        Plane  = [BitConverter]::ToUInt16($bytes, $o + 4)
        Bits   = [BitConverter]::ToUInt16($bytes, $o + 6)
        Len    = $len
        Data   = $data
    }
}

$h = [IconResource]::BeginUpdateResource((Resolve-Path -LiteralPath $Exe).Path, $false)
if ($h -eq [IntPtr]::Zero) { throw "BeginUpdateResource failed (is the exe running?)" }

try {
    for ($i = 0; $i -lt $entries.Count; $i++) {
        $e = $entries[$i]
        $ok = [IconResource]::UpdateResource($h, [IntPtr]3, [IntPtr]($i + 1), 0, $e.Data, [uint32]$e.Len)
        if (-not $ok) { throw "UpdateResource(RT_ICON $($i + 1)) failed" }
    }

    # GRPICONDIR + GRPICONDIRENTRY[] (14 bytes each)
    $grp = New-Object byte[] (6 + 14 * $entries.Count)
    [Array]::Copy([BitConverter]::GetBytes([uint16]0), 0, $grp, 0, 2)
    [Array]::Copy([BitConverter]::GetBytes([uint16]1), 0, $grp, 2, 2)
    [Array]::Copy([BitConverter]::GetBytes([uint16]$entries.Count), 0, $grp, 4, 2)
    for ($i = 0; $i -lt $entries.Count; $i++) {
        $e = $entries[$i]
        $o = 6 + 14 * $i
        $grp[$o]     = $e.B
        $grp[$o + 1] = $e.H
        $grp[$o + 2] = $e.Colors
        $grp[$o + 3] = 0
        [Array]::Copy([BitConverter]::GetBytes([uint16]$e.Plane), 0, $grp, $o + 4, 2)
        [Array]::Copy([BitConverter]::GetBytes([uint16]$e.Bits),  0, $grp, $o + 6, 2)
        [Array]::Copy([BitConverter]::GetBytes([uint32]$e.Len),  0, $grp, $o + 8, 4)
        [Array]::Copy([BitConverter]::GetBytes([uint16]($i + 1)),0, $grp, $o + 12, 2)
    }
    $ok = [IconResource]::UpdateResource($h, [IntPtr]14, [IntPtr]1, 0, $grp, [uint32]$grp.Length)
    if (-not $ok) { throw "UpdateResource(RT_GROUP_ICON) failed" }

    if (-not [IconResource]::EndUpdateResource($h, $false)) { throw "EndUpdateResource failed" }
} catch {
    [void][IconResource]::EndUpdateResource($h, $true)
    throw
}

Write-Host "Embedded $($entries.Count) icon image(s) into $Exe"
