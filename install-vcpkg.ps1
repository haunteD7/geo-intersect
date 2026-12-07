<#
.SYNOPSIS
    Installs vcpkg, runs "bootstrap-vcpkg.bat -disableMetrics", sets the
    VCPKG_ROOT environment variable and adds vcpkg to PATH.

.DESCRIPTION
    By default vcpkg is installed into %USERPROFILE%\vcpkg and the settings
    are written to the user scope (HKCU). To write to the system scope,
    start PowerShell as Administrator and pass -Machine.

.PARAMETER InstallDir
    vcpkg install directory. Default: $env:USERPROFILE\vcpkg

.PARAMETER RepoUrl
    vcpkg git repository URL.

.PARAMETER Machine
    Write VCPKG_ROOT and PATH to the system scope (requires Administrator).

.EXAMPLE
    .\install-vcpkg.ps1

.EXAMPLE
    .\install-vcpkg.ps1 -InstallDir 'D:\tools\vcpkg'

.EXAMPLE
    .\install-vcpkg.ps1 -Machine
#>
[CmdletBinding()]
param(
    [string]$InstallDir = (Join-Path $env:USERPROFILE 'vcpkg'),

    [string]$RepoUrl = 'https://github.com/microsoft/vcpkg.git',

    [switch]$Machine
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

function Write-Step { param([string]$Message) Write-Host "==> $Message" -ForegroundColor Cyan }
function Write-Note { param([string]$Message) Write-Host "    $Message" }

$Scope = if ($Machine) { 'Machine' } else { 'User' }

# --- checks -----------------------------------------------------------------
if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
    throw 'git not found in PATH. Install Git for Windows first: https://git-scm.com/download/win'
}

$InstallDir = [System.IO.Path]::GetFullPath($InstallDir)
if ($InstallDir.Length -gt 3) { $InstallDir = $InstallDir.TrimEnd('\') }

$isAdmin = ([Security.Principal.WindowsPrincipal] [Security.Principal.WindowsIdentity]::GetCurrent()
    ).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if ($Machine -and -not $isAdmin) {
    throw '-Machine requires Administrator rights. Start PowerShell as Administrator.'
}

# --- clone / update ---------------------------------------------------------
$gitDir = Join-Path $InstallDir '.git'
if (Test-Path -LiteralPath $gitDir) {
    Write-Step "Existing repository found at $InstallDir - updating"
    & git -C $InstallDir pull --ff-only
    if ($LASTEXITCODE -ne 0) { throw "git pull exited with code $LASTEXITCODE" }
}
elseif (Test-Path -LiteralPath $InstallDir) {
    $existing = @(Get-ChildItem -LiteralPath $InstallDir -Force)
    if ($existing.Count -gt 0) {
        throw "$InstallDir exists and is not empty, but is not a git repository. Remove it or pass -InstallDir."
    }
    Write-Step "Cloning vcpkg into $InstallDir"
    & git clone --depth 1 $RepoUrl $InstallDir
    if ($LASTEXITCODE -ne 0) { throw "git clone exited with code $LASTEXITCODE" }
}
else {
    Write-Step "Cloning vcpkg into $InstallDir"
    New-Item -ItemType Directory -Path (Split-Path -Parent $InstallDir) -Force | Out-Null
    & git clone --depth 1 $RepoUrl $InstallDir
    if ($LASTEXITCODE -ne 0) { throw "git clone exited with code $LASTEXITCODE" }
}

# --- bootstrap --------------------------------------------------------------
$bootstrap = Join-Path $InstallDir 'bootstrap-vcpkg.bat'
if (-not (Test-Path -LiteralPath $bootstrap)) {
    throw "Missing $bootstrap - the repository looks incomplete."
}

Write-Step 'Running bootstrap-vcpkg.bat -disableMetrics'
& $bootstrap -disableMetrics
if ($LASTEXITCODE -ne 0) { throw "bootstrap-vcpkg.bat exited with code $LASTEXITCODE" }

$vcpkgExe = Join-Path $InstallDir 'vcpkg.exe'
if (-not (Test-Path -LiteralPath $vcpkgExe)) {
    throw "Bootstrap finished but $vcpkgExe is missing."
}

# --- VCPKG_ROOT -------------------------------------------------------------
Write-Step "Setting VCPKG_ROOT ($Scope) = $InstallDir"
[Environment]::SetEnvironmentVariable('VCPKG_ROOT', $InstallDir, $Scope)
Set-Item -Path "Env:VCPKG_ROOT" -Value $InstallDir

# --- PATH -------------------------------------------------------------------
# Read the raw registry value so that %USERPROFILE% and similar stay unexpanded.
function Get-RawPath {
    param([ValidateSet('User', 'Machine')][string]$Target)
    $root = if ($Target -eq 'Machine') { [Microsoft.Win32.Registry]::LocalMachine } else { [Microsoft.Win32.Registry]::CurrentUser }
    $key = $root.OpenSubKey('Environment', $false)
    if ($null -eq $key) { return '' }
    try {
        return [string]$key.GetValue('Path', '', [Microsoft.Win32.RegistryValueOptions]::DoNotExpandEnvironmentNames)
    }
    finally { $key.Close() }
}

function Set-RawPath {
    param(
        [ValidateSet('User', 'Machine')][string]$Target,
        [string]$Value
    )
    $root = if ($Target -eq 'Machine') { [Microsoft.Win32.Registry]::LocalMachine } else { [Microsoft.Win32.Registry]::CurrentUser }
    $key = $root.OpenSubKey('Environment', $true)
    if ($null -eq $key) { throw "Could not open the Environment key ($Target)." }
    try {
        $key.SetValue('Path', $Value, [Microsoft.Win32.RegistryValueKind]::ExpandString)
    }
    finally { $key.Close() }
}

$rawPath = Get-RawPath -Target $Scope
$entries = @($rawPath -split ';' | Where-Object { $_ -ne '' })

$alreadyThere = $entries | Where-Object { $_.TrimEnd('\') -ieq $InstallDir.TrimEnd('\') }
if ($alreadyThere) {
    Write-Step "PATH already contains $InstallDir"
}
else {
    Write-Step "Adding $InstallDir to PATH ($Scope)"
    $newPath = (@($entries) + $InstallDir) -join ';'
    Set-RawPath -Target $Scope -Value $newPath
    $entries = @($entries) + $InstallDir
}

# Update the PATH of the current process so vcpkg can be used right away
$procPath = @($env:Path -split ';' | Where-Object { $_ -ne '' })
if (-not ($procPath | Where-Object { $_.TrimEnd('\') -ieq $InstallDir.TrimEnd('\') })) {
    $env:Path = ($procPath + $InstallDir) -join ';'
}

# --- notify the system about the environment change -------------------------
if (-not ('Native.Env' -as [type])) {
    Add-Type -Namespace Native -Name Env -MemberDefinition @'
[DllImport("user32.dll", SetLastError = true, CharSet = CharSet.Auto)]
public static extern IntPtr SendMessageTimeout(IntPtr hWnd, uint Msg, UIntPtr wParam,
    string lParam, uint fuFlags, uint uTimeout, out UIntPtr lpdwResult);
'@
}

$HWND_BROADCAST = [IntPtr]0xffff
$WM_SETTINGCHANGE = 0x001A
$result = [UIntPtr]::Zero
[void][Native.Env]::SendMessageTimeout($HWND_BROADCAST, $WM_SETTINGCHANGE, [UIntPtr]::Zero,
    'Environment', 2, 5000, [ref]$result)

# --- verify -----------------------------------------------------------------
Write-Step 'Verifying the installation'
& $vcpkgExe version
if ($LASTEXITCODE -ne 0) { throw "vcpkg version exited with code $LASTEXITCODE" }

Write-Host ''
Write-Host 'Done.' -ForegroundColor Green
Write-Note "VCPKG_ROOT = $InstallDir  ($Scope)"
Write-Note "PATH       += $InstallDir  ($Scope)"
Write-Note 'Open a new terminal so the environment changes reach all processes.'
