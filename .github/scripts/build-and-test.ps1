# Configure, build, install and test SoWx on Windows, then build a small
# stand-alone project against the installed package. Used by the CI and
# runnable locally to reproduce a CI failure.
#
# Usage: build-and-test.ps1 -SharedLibs <ON|OFF>
#
# Environment variables:
#   SOWX_CI_COIN_DIR     Coin install prefix (required)
#   SOWX_CI_WX_ROOT      wxWidgets root directory (required)
#   SOWX_CI_BOOST_INCLUDE  Boost headers directory (optional: without it the
#                        Boost.Test unit tests are skipped)
#   SOWX_CI_BUILD_DIR    build directory           (default: cmake_build_dir)
#   SOWX_CI_INSTALL_DIR  install directory         (default: cmake_install_dir)
#   SOWX_CI_SMOKE_DIR    smoke test build directory (default: installed-package-smoke)
#
#   SOWX_CI_RUN_TESTS    run the unit tests after building them (default: ON).
#                        The CI workflow sets it to OFF: tests are built only.
#
# The unit tests use internal SoWx classes that a DLL does not export, so
# they are only built and run for the static library (-SharedLibs OFF).

param(
    [Parameter(Mandatory = $true)]
    [ValidateSet("ON", "OFF")]
    [string]$SharedLibs
)

$ErrorActionPreference = "Stop"

function Invoke-Checked {
    param([string]$Command, [string[]]$Arguments)
    & $Command @Arguments
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

function Get-RequiredEnv([string]$Name) {
    $value = [Environment]::GetEnvironmentVariable($Name)
    if (-not $value) { throw "Environment variable $Name is required." }
    return [System.IO.Path]::GetFullPath($value)
}

$repositoryDir = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot "../.."))
$buildDir   = if ($env:SOWX_CI_BUILD_DIR)   { $env:SOWX_CI_BUILD_DIR }   else { Join-Path $repositoryDir "cmake_build_dir" }
$installDir = if ($env:SOWX_CI_INSTALL_DIR) { $env:SOWX_CI_INSTALL_DIR } else { Join-Path $repositoryDir "cmake_install_dir" }
$smokeDir   = if ($env:SOWX_CI_SMOKE_DIR)   { $env:SOWX_CI_SMOKE_DIR }   else { Join-Path $repositoryDir "installed-package-smoke" }

$coinDir = Get-RequiredEnv "SOWX_CI_COIN_DIR"
$wxRoot  = Get-RequiredEnv "SOWX_CI_WX_ROOT"
$unitTests = if ($SharedLibs -eq "OFF") { "ON" } else { "OFF" }

$configureArguments = @(
    "-S", $repositoryDir,
    "-B", $buildDir,
    "-A", "x64",
    "-DCMAKE_INSTALL_PREFIX=$installDir",
    "-DCMAKE_PREFIX_PATH=$coinDir",
    "-DwxWidgets_ROOT_DIR=$wxRoot",
    "-DSOWX_BUILD_SHARED_LIBS=$SharedLibs",
    "-DSOWX_BUILD_UNIT_TESTS=$unitTests"
)
if ($unitTests -eq "ON" -and $env:SOWX_CI_BOOST_INCLUDE) {
    $boostInclude = [System.IO.Path]::GetFullPath($env:SOWX_CI_BOOST_INCLUDE)
    if (Test-Path $boostInclude) {
        $configureArguments += "-DBoost_INCLUDE_DIR=$boostInclude"
    } else {
        Write-Host "::warning::Boost headers not found in ${boostInclude}: Boost.Test unit tests skipped."
    }
}

Write-Host "::group::Configure"
Invoke-Checked cmake $configureArguments
Write-Host "::endgroup::"

Write-Host "::group::Build and install"
Invoke-Checked cmake @("--build", $buildDir, "--target", "INSTALL", "--config", "Release", "--parallel")
Write-Host "::endgroup::"

$runTests = if ($env:SOWX_CI_RUN_TESTS) { $env:SOWX_CI_RUN_TESTS } else { "ON" }
if ($runTests -notin @("ON", "OFF")) { throw "SOWX_CI_RUN_TESTS must be ON or OFF, got: $runTests" }

if ($unitTests -eq "ON" -and $runTests -eq "ON") {
    Write-Host "::group::Unit tests"
    # The test executables need the Coin and wxWidgets DLLs.
    $wxDllDir = Get-ChildItem -Path (Join-Path $wxRoot "lib") -Directory -Filter "*_dll" | Select-Object -First 1
    $env:PATH = "$(Join-Path $coinDir 'bin');$($wxDllDir.FullName);$env:PATH"
    # A missing DLL or a crash opens a modal system dialog, and the test
    # waits for it until its timeout: fail at once instead. The error mode
    # is inherited by the test processes.
    Add-Type -Namespace SoWxCI -Name Kernel32 -MemberDefinition @'
[System.Runtime.InteropServices.DllImport("kernel32.dll")]
public static extern uint SetErrorMode(uint mode);
'@
    # SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX
    [void][SoWxCI.Kernel32]::SetErrorMode(0x0001 -bor 0x0002 -bor 0x8000)
    # --no-tests=error: fail if no test was built instead of passing silently.
    # --timeout: a test waiting on a dialog must fail, not block the job.
    # BOOST_TEST_LOG_LEVEL: log each Boost.Test suite and case, to see where a test stopped.
    if (-not $env:BOOST_TEST_LOG_LEVEL) { $env:BOOST_TEST_LOG_LEVEL = "test_suite" }
    Invoke-Checked ctest @("--test-dir", $buildDir, "-C", "Release", "--output-on-failure", "--no-tests=error", "--timeout", "300")
    Write-Host "::endgroup::"
}

Write-Host "::group::Installed package smoke test"
Invoke-Checked cmake @(
    "-S", (Join-Path $repositoryDir "testsuite/installed-package-smoke"),
    "-B", $smokeDir,
    "-A", "x64",
    "-DCMAKE_PREFIX_PATH=$installDir;$coinDir",
    "-DwxWidgets_ROOT_DIR=$wxRoot"
)
Invoke-Checked cmake @("--build", $smokeDir, "--config", "Release", "--parallel")
Write-Host "::endgroup::"
