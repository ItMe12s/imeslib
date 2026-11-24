$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot
foreach ($dir in $root, "$root\imeslibtester") {
    if ($dir -ne $root -or -not (Test-Path "$dir\build\CMakeCache.txt")) {
        cmake -S $dir -B "$dir\build" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
        if ($LASTEXITCODE) { exit $LASTEXITCODE }
    }
    cmake --build "$dir\build"
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
}
