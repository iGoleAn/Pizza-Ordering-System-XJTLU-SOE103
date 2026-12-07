param(
    [ValidateSet('All','A','B','C','D','E')][string]$Module = 'All',
    [ValidateSet('Auto','MSVC','GCC')][string]$Compiler = 'Auto'
)
$ErrorActionPreference = 'Stop'
$src = $PSScriptRoot
$cl = Get-Command cl.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
$gcc = Get-Command gcc.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
$vc = 'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat'
$haveMsvc = $cl -or (Test-Path -LiteralPath $vc)
if ($Compiler -eq 'Auto') {
    $Compiler = if ($haveMsvc) { 'MSVC' } else { 'GCC' }
}
if ($Compiler -eq 'MSVC' -and -not $haveMsvc) {
    throw 'MSVC was not found. Open a Visual Studio Developer Command Prompt or run with -Compiler GCC.'
}
if ($Compiler -eq 'GCC' -and -not $gcc) {
    throw 'gcc.exe was not found on PATH. Run Get-Command gcc in the terminal where GCC works, or open a Visual Studio Developer Command Prompt.'
}

$run = Join-Path ([IO.Path]::GetTempPath()) ('PizzaTests-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $run | Out-Null
Write-Host "Compiler: $Compiler"
Write-Host "Test evidence: $run"
$selected = if ($Module -eq 'All') { 'A','B','C','D','E' } else { @($Module) }
$summary = Join-Path $run 'summary.txt'

$shared = @('A/input.c','A/datafile.c')
$orderSources = $shared + @('B/menu.c','C/customer.c','D/order.c')
$targets = [ordered]@{}
if ($selected -contains 'B') {
    $targets['test_menu.exe'] = $shared + @('B/menu.c','B/test_menu.c')
}
if ($selected -contains 'C') {
    $targets['test_customer.exe'] = $shared + @('C/customer.c','C/test_customer.c')
}
if ($selected -contains 'A' -or $selected -contains 'D') {
    $targets['pizza.exe'] = $orderSources + @('A/main.c','E/sales.c')
}
if ($selected -contains 'D') {
    $targets['test_order.exe'] = $orderSources + @('D/test_order.c')
}
if ($selected -contains 'E') {
    $targets['test_sales.exe'] = $orderSources + @('E/sales.c','E/test_sales.c')
}

Push-Location -LiteralPath $run
try {
    "Compiler: $Compiler" | Set-Content -LiteralPath build.log
    if ($Compiler -eq 'GCC') {
        foreach ($target in $targets.Keys) {
            $sources = @($targets[$target] | ForEach-Object { Join-Path $src $_ })
            "Building $target" | Tee-Object -FilePath build.log -Append
            & $gcc.Source -std=c90 -pedantic -Wall -Wextra -Werror @sources -o $target 2>&1 |
                Tee-Object -FilePath build.log -Append
            if ($LASTEXITCODE -ne 0) { throw "Compilation failed. See $run\build.log." }
        }
    } else {
        $build = @('@echo off')
        if (-not $cl) {
            $build += ('call "{0}" >nul' -f $vc)
            $build += 'if errorlevel 1 exit /b 1'
        }
        foreach ($target in $targets.Keys) {
            $sources = ($targets[$target] | ForEach-Object { '"{0}"' -f (Join-Path $src $_) }) -join ' '
            $build += "cl /nologo /W4 /WX /TC /D_CRT_SECURE_NO_WARNINGS $sources /Fe:$target || exit /b 1"
        }
        $build | Set-Content -LiteralPath build.cmd -Encoding ascii
        cmd.exe /d /c build.cmd | Tee-Object -FilePath build.log -Append
        if ($LASTEXITCODE -ne 0) { throw "Compilation failed. See $run\build.log." }
    }
} finally { Pop-Location }
function Invoke-Pizza {
    param([string]$Label, [string[]]$InputLines, [int]$ExitCode = 0, [string]$Executable = 'pizza.exe')
    $lines = $InputLines | & (Join-Path $run $Executable)
    $actual = $LASTEXITCODE
    $lines | Set-Content -LiteralPath "$Label.log" -Encoding utf8
    if ($actual -ne $ExitCode) {
        throw "$Label exited with $actual, expected $ExitCode. See $Label.log."
    }
    return ($lines -join "`n")
}

function Check-Result {
    param([string]$Case, [bool]$Passed, [string]$Expected)
    $status = if ($Passed) { 'PASS' } else { 'FAIL' }
    $message = "[$status] $Case - $Expected"
    $message | Tee-Object -FilePath $summary -Append
    if (-not $Passed) { throw $message }
}

$failed = @()
foreach ($part in $selected) {
    $folder = Join-Path $run $part
    New-Item -ItemType Directory -Path $folder | Out-Null
    Push-Location -LiteralPath $folder
    try {
        switch ($part) {
            'B' {
                & (Join-Path $run 'test_menu.exe') | Tee-Object -FilePath test_menu.log
                Check-Result 'B suite' ($LASTEXITCODE -eq 0) 'Menu driver returned success'
            }
            'C' {
                & (Join-Path $run 'test_customer.exe') | Tee-Object -FilePath test_customer.log
                Check-Result 'C suite' ($LASTEXITCODE -eq 0) 'Customer driver returned success'
            }
            'D' {
                New-Item -ItemType Directory -Path unit | Out-Null
                Push-Location unit
                try {
                    & (Join-Path $run 'test_order.exe') | Tee-Object -FilePath test_order.log
                    Check-Result 'D unit suite' ($LASTEXITCODE -eq 0) 'Direct order driver returned success'
                } finally { Pop-Location }
                & (Join-Path $src 'D\test_D.ps1')
            }
            default { & (Join-Path $src "$part\test_$part.ps1") }
        }
    } catch {
        $failed += $part
        "[FAIL] $part suite - $_" | Tee-Object -FilePath $summary -Append
    } finally { Pop-Location }
}
Write-Host "Evidence saved in $run"
if ($failed.Count) { exit 1 }

