param([string]$DllPath)

$ErrorActionPreference = 'Stop'

if (-not $DllPath) {
    $DllPath = Join-Path (Split-Path -Parent $PSScriptRoot) 'bin\byakaDLhookx64Release.dll'
}

if (-not (Test-Path -LiteralPath $DllPath)) {
    Write-Host "DLL not found: $DllPath"
    exit 1
}

Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;

public static class ByakaInjector
{
    [DllImport("kernel32.dll", SetLastError = true)]
    public static extern IntPtr OpenProcess(int access, bool inherit, int pid);

    [DllImport("kernel32.dll", SetLastError = true)]
    public static extern IntPtr VirtualAllocEx(IntPtr process, IntPtr address, uint size, uint type, uint protect);

    [DllImport("kernel32.dll", SetLastError = true)]
    public static extern bool WriteProcessMemory(IntPtr process, IntPtr address, byte[] buffer, uint size, out IntPtr written);

    [DllImport("kernel32.dll", CharSet = CharSet.Unicode)]
    public static extern IntPtr GetModuleHandle(string name);

    [DllImport("kernel32.dll", CharSet = CharSet.Ansi)]
    public static extern IntPtr GetProcAddress(IntPtr module, string name);

    [DllImport("kernel32.dll", SetLastError = true)]
    public static extern IntPtr CreateRemoteThread(IntPtr process, IntPtr attributes, uint stack, IntPtr start, IntPtr parameter, uint flags, IntPtr threadId);

    [DllImport("kernel32.dll", SetLastError = true)]
    public static extern uint WaitForSingleObject(IntPtr handle, uint milliseconds);

    [DllImport("kernel32.dll")]
    public static extern bool CloseHandle(IntPtr handle);
}
'@

$process = Get-Process -Name 'tf_win64' -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $process) {
    Write-Host 'TF2 not running, starting through Steam...'
    Start-Process 'steam://rungameid/440'
    for ($i = 0; $i -lt 240; $i++) {
        Start-Sleep -Milliseconds 500
        $process = Get-Process -Name 'tf_win64' -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($process) { break }
    }
}

if (-not $process) {
    Write-Host 'TF2 process not found. Launch the game first.'
    exit 1
}

$dllFull = [IO.Path]::GetFullPath($DllPath)
$bytes = [Text.Encoding]::Unicode.GetBytes($dllFull + [char]0)

$handle = [ByakaInjector]::OpenProcess(0x1F0FFF, $false, $process.Id)
if ($handle -eq [IntPtr]::Zero) {
    Write-Host "OpenProcess failed: $([Runtime.InteropServices.Marshal]::GetLastWin32Error())"
    exit 1
}

$memory = [ByakaInjector]::VirtualAllocEx($handle, [IntPtr]::Zero, [uint32]$bytes.Length, 0x1000, 0x04)
if ($memory -eq [IntPtr]::Zero) {
    Write-Host "VirtualAllocEx failed: $([Runtime.InteropServices.Marshal]::GetLastWin32Error())"
    [ByakaInjector]::CloseHandle($handle) | Out-Null
    exit 1
}

$written = [IntPtr]::Zero
if (-not [ByakaInjector]::WriteProcessMemory($handle, $memory, $bytes, [uint32]$bytes.Length, [ref]$written)) {
    Write-Host "WriteProcessMemory failed: $([Runtime.InteropServices.Marshal]::GetLastWin32Error())"
    [ByakaInjector]::CloseHandle($handle) | Out-Null
    exit 1
}

$kernel32 = [ByakaInjector]::GetModuleHandle('kernel32.dll')
$loadLibrary = [ByakaInjector]::GetProcAddress($kernel32, 'LoadLibraryW')
if ($loadLibrary -eq [IntPtr]::Zero) {
    Write-Host 'LoadLibraryW not found'
    [ByakaInjector]::CloseHandle($handle) | Out-Null
    exit 1
}

$thread = [ByakaInjector]::CreateRemoteThread($handle, [IntPtr]::Zero, 0, $loadLibrary, $memory, 0, [IntPtr]::Zero)
if ($thread -eq [IntPtr]::Zero) {
    Write-Host "CreateRemoteThread failed: $([Runtime.InteropServices.Marshal]::GetLastWin32Error())"
    [ByakaInjector]::CloseHandle($handle) | Out-Null
    exit 1
}

[ByakaInjector]::WaitForSingleObject($thread, 5000) | Out-Null
[ByakaInjector]::CloseHandle($thread) | Out-Null
[ByakaInjector]::CloseHandle($handle) | Out-Null

Write-Host "Injected into tf_win64.exe (PID $($process.Id)): $dllFull"
