# build.ps1 -- WRStudio.exe, with Scintilla 5.5.2 and Lexilla 5.5.4 (scintilla.org) linked in.
# Needs C:\msys64\mingw32 and third_party\scintilla552, third_party\lexilla554 (the two zips, unpacked).
# The library is compiled once into build\; after that only WRStudio itself is.
param([int]$Jobs = 3)
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$env:Path = "C:\msys64\mingw32\bin;" + $env:Path
$sc = "$here\third_party\scintilla552\scintilla"; $lx = "$here\third_party\lexilla554\lexilla"; $o = "$here\build"
New-Item -ItemType Directory -Force $o | Out-Null
$flags = "-std=c++17 -Os -DNDEBUG -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -ffunction-sections -fdata-sections -w -include cstdint -include cassert"
$inc = "-I`"$sc\include`" -I`"$sc\src`" -I`"$sc\win32`" -I`"$lx\include`" -I`"$lx\lexlib`""
$src = @(Get-ChildItem "$sc\src\*.cxx") + @(Get-ChildItem "$sc\win32\*.cxx" | Where-Object { $_.Name -ne 'ScintillaDLL.cxx' }) + @(Get-ChildItem "$lx\lexlib\*.cxx") + @(Get-Item "$lx\lexers\LexCPP.cxx") + @(Get-Item "$here\cpplexer.cpp")
$todo = @($src | Where-Object { $x = "$o\$($_.BaseName).o"; -not (Test-Path $x) -or (Get-Item $x).LastWriteTime -lt $_.LastWriteTime })
$run = @()
foreach ($f in $todo) {
    while (@($run | Where-Object { -not $_.HasExited }).Count -ge $Jobs) { Start-Sleep -Milliseconds 100 }
    $run += Start-Process g++ -ArgumentList "$flags $inc -c `"$($f.FullName)`" -o `"$o\$($f.BaseName).o`"" -NoNewWindow -PassThru
}
$run | ForEach-Object { $_.WaitForExit() }
$miss = @($src | Where-Object { -not (Test-Path "$o\$($_.BaseName).o") })
if ($miss.Count) { "not compiled: $($miss.Name -join ', ')"; exit 1 }
Push-Location $here
windres wrstudio.rc -O coff -o "$o\res.o"
Pop-Location
if (-not (Test-Path "$o\res.o")) { exit 1 }
$objs = @($src | ForEach-Object { "$o\$($_.BaseName).o" })
g++ -std=gnu++17 -Os -Wall -Wno-unused-function -Wno-cast-function-type "-I$sc\include" "-I$lx\include" "-I$here" "$here\wrstudio.cpp" $objs "$o\res.o" -o "$o\WRStudio.exe" -static -mwindows -s "-Wl,--gc-sections" -lcomctl32 -lcomdlg32 -lgdi32 -lshell32 -lole32 -loleaut32 -luuid -limm32 -lmsimg32 -ladvapi32
if ($LASTEXITCODE) { exit 1 }
"built $o\WRStudio.exe $((Get-Item "$o\WRStudio.exe").Length) bytes"