param([string[]]$Paths)
$root = Split-Path $PSScriptRoot
if (-not $Paths) {
    $Paths = "src", "include", "resources", "imeslibtester/resources" | ForEach-Object { Join-Path $root $_ } | Where-Object { Test-Path $_ }
}
$python = if ($env:OS -eq "Windows_NT") { "python" } else { "python3" }
& $python -I (Join-Path $PSScriptRoot "check_portability.py") @Paths --prelude (Join-Path $root "src/shader/Program.cpp") --platform (Join-Path $root "src/render/Hooks.cpp") --effect
$status = $LASTEXITCODE
& $python -I (Join-Path $PSScriptRoot "check_glsl.py")
if ($LASTEXITCODE -ne 0) { $status = $LASTEXITCODE }
& $python -I (Join-Path $PSScriptRoot "check_graphs.py")
if ($LASTEXITCODE -ne 0) { $status = $LASTEXITCODE }
exit $status
