# setup.ps1 - fetch the toolchain and analysis tools into tools/.
#
#   powershell -ExecutionPolicy Bypass -File tools\setup.ps1
#
# Idempotent: anything already present is left alone. Needs git, tar
# (built into Windows 10+), Python 3.10+ and mingw32-make on PATH.
#
# Not fetched here (already in the repository, see docs/libraries.md):
#   3rdparty/glut, 3rdparty/freealut, 3rdparty/openal, 3rdparty/ddk
# The original game binary goes to orig/abh.exe (not distributed).
$ErrorActionPreference = 'Stop'
$tools = $PSScriptRoot

# Compiler: VC6 SP6 binaries (CL 12.00.8804, C1/C2 12.00.9782, LINK 6.00.8447).
$msvcUrl = 'https://github.com/OmniBlade/decomp.me/releases/download/msvcwin9x/msvc6.6.tar.gz'
$msvc = Join-Path $tools 'msvc6'
if (-not (Test-Path (Join-Path $msvc 'Bin\CL.EXE'))) {
    $tgz = Join-Path $tools 'msvc6.6.tar.gz'
    if (-not (Test-Path $tgz)) { Invoke-WebRequest $msvcUrl -OutFile $tgz }
    New-Item -ItemType Directory -Force $msvc | Out-Null
    tar -xzf $tgz -C $msvc
}

# Headers and libraries (VC98\Include, VC98\Lib incl. LIBCD.LIB).
$vc98 = Join-Path $tools 'MSVC600'
if (-not (Test-Path (Join-Path $vc98 'VC98\Lib\LIBCD.LIB'))) {
    git clone --depth 1 https://github.com/itsmattkc/MSVC600.git $vc98
}

# reccmp, pinned, plus the local patches (empty string literal matching,
# VC6 incremental-link thunk table, immediates in relocated images).
$reccmp = Join-Path $tools 'reccmp'
$reccmpRev = 'a0f494c0fe4d7fb06e0ae4a7f65f74a628540aec'
if (-not (Test-Path (Join-Path $reccmp '.git'))) {
    git clone https://github.com/isledecomp/reccmp.git $reccmp
    git -C $reccmp checkout $reccmpRev
    git -C $reccmp apply (Join-Path $tools 'patches\reccmp-empty-string.patch')
    git -C $reccmp apply (Join-Path $tools 'patches\reccmp-ilt-thunks.patch')
    git -C $reccmp apply (Join-Path $tools 'patches\reccmp-reloc-immediates.patch')
}

# Python environment: reccmp (editable) + capstone for the helper scripts.
$venv = Join-Path $tools 'venv'
if (-not (Test-Path (Join-Path $venv 'Scripts\python.exe'))) {
    python -m venv $venv
    & (Join-Path $venv 'Scripts\python.exe') -m pip install -e $reccmp capstone
}

# Per-user reccmp config pointing at the original binary.
$user = Join-Path (Split-Path $tools) 'reccmp-user.yml'
if (-not (Test-Path $user)) {
    "targets:`n  ABH:`n    path: orig/abh.exe" | Out-File -Encoding ascii $user
}
Write-Host 'setup done. Put the original abh.exe in orig/, then: mingw32-make compare'
