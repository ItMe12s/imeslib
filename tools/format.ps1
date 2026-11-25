$root = Split-Path $PSScriptRoot
$dirs = "src", "include", "resources", "imeslibtester\src", "imeslibtester\include", "imeslibtester\resources" | ForEach-Object { "$root\$_" } | Where-Object { Test-Path $_ }
$exts = "*.c", "*.cc", "*.cpp", "*.cxx", "*.h", "*.hh", "*.hpp", "*.hxx", "*.inl", "*.m", "*.mm", "*.fsh", "*.vsh", "*.glsl", "*.frag", "*.vert"
Get-ChildItem $dirs -Include $exts -Recurse -File | ForEach-Object {
    $qualifier = if ($_.Extension -in ".fsh", ".vsh", ".glsl", ".frag", ".vert") { "Left" } else { "Right" }
    & "C:\Program Files\LLVM\bin\clang-format.exe" -i --qualifier-alignment=$qualifier $_.FullName
}
