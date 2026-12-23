# Скрипт швидкої перезбірки Release x64 за допомогою локального компілятора MSVC v143
$ErrorActionPreference = "Stop"

. "C:\Users\bloominghaze\.gemini\antigravity\scratch\msvc\env.ps1"

$root = $PSScriptRoot
$src = Join-Path $root "src"
$objDir = Join-Path $root "out\obj"
$vcpkg = "C:\Users\bloominghaze\Desktop\компграфика курсач\Kursach\out\build\vs-x64\vcpkg_installed\x64-windows-static-md"

New-Item -ItemType Directory -Force -Path $objDir | Out-Null
$files = Get-ChildItem "$src\*.cpp" | ForEach-Object { $_.FullName }

& cl.exe /nologo /O2 /MD /EHsc /std:c++17 /utf-8 /W4 /permissive- `
    /DNOMINMAX /DWIN32_LEAN_AND_MEAN /D_CRT_SECURE_NO_WARNINGS `
    /I"$src" /I"$vcpkg\include" /Fo"$objDir\" /Fe"$root\ChemLab.exe" $files `
    /link /LIBPATH:"$vcpkg\lib" `
    glfw3.lib glad.lib glm.lib assimp-vc143-mt.lib `
    kubazip.lib libminizips.lib libzs.lib poly2tri.lib polyclipping.lib pugixml.lib `
    opengl32.lib gdi32.lib user32.lib shell32.lib advapi32.lib kernel32.lib

if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
Write-Host "Збірку успішно завершено: $root\ChemLab.exe"
