$root = Split-Path $PSScriptRoot
$dirs = "src", "include", "resources", "imeslibtester\src", "imeslibtester\include", "imeslibtester\resources" | ForEach-Object { "$root\$_" } | Where-Object { Test-Path $_ }
$exts = "*.c", "*.cc", "*.cpp", "*.cxx", "*.h", "*.hh", "*.hpp", "*.hxx", "*.inl", "*.m", "*.mm", "*.fsh", "*.vsh", "*.glsl", "*.frag", "*.vert"
$clang = Get-Command clang-format -ErrorAction SilentlyContinue
$clang = if ($clang) { $clang.Source } else { "C:\Program Files\LLVM\bin\clang-format.exe" }
Get-ChildItem $dirs -Include $exts -Recurse -File | ForEach-Object {
    $qualifier = if ($_.Extension -in ".fsh", ".vsh", ".glsl", ".frag", ".vert") { "Left" } else { "Right" }
    & $clang -i --qualifier-alignment=$qualifier $_.FullName
}
