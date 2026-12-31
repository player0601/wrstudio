# builds wramx.dll for Will Rock 1.2 (its own address table; wrml\include\wr_addr.h is February's)
param([string]$Out = "$PSScriptRoot\build_1.2")
$env:Path = "C:\msys64\mingw32\bin;" + $env:Path
$m = Split-Path $PSScriptRoot
$pw = "$(Split-Path $m)\third_party\pawn\amx"
New-Item -ItemType Directory -Force "$Out\inc" | Out-Null
Copy-Item "$m\wrml\include\wr_addr_1.2.h" "$Out\inc\wr_addr.h" -Force
Copy-Item "$m\wrml\include\wrml.h" "$Out\inc\" -Force
$defs = '-DAMX_ANSIONLY', '-DAMX_NODYNALOAD', '-DHAVE_STDINT_H', '-DAMX_NOPROPLIST_', "-I$pw"
$newest = (Get-ChildItem "$Out\inc\*.h", "$PSScriptRoot\src\*.h", "$PSScriptRoot\src\*.inc" | Measure-Object LastWriteTime -Maximum).Maximum
$jobs = @()
foreach ($f in @(Get-ChildItem "$PSScriptRoot\src\*.cpp") + @('amx', 'amxcore', 'amxfloat', 'amxaux', 'amxdbg' | ForEach-Object { Get-Item "$pw\$_.c" })) {
    $o = "$Out\$($f.BaseName).o"
    if ((Test-Path $o) -and (Get-Item $o).LastWriteTime -gt $f.LastWriteTime -and ($f.Extension -eq '.c' -or (Get-Item $o).LastWriteTime -gt $newest)) { continue }
    $a = if ($f.Extension -eq '.c') { @('-O2', '-w') } else { @('-O2', '-std=gnu++17', '-Wall', '-Wno-unused-parameter', '-Wno-unused-function', '-march=i686', '-mno-sse', "-I$Out\inc", "-I$PSScriptRoot\src") }
    $jobs += Start-Process g++ -NoNewWindow -PassThru -RedirectStandardError "$Out\$($f.BaseName).err" -ArgumentList ($(if ($f.Extension -eq '.c') { @('-x', 'c') } else { @() }) + $a + $defs + @('-c', $f.FullName, '-o', $o))
    while (@($jobs | Where-Object { -not $_.HasExited }).Count -ge 4) { Start-Sleep -Milliseconds 50 }
}
foreach ($j in $jobs) { if (-not $j.WaitForExit(180000)) { "a compile did not end"; $j.Kill() } }
Get-ChildItem "$Out\*.err" | Where-Object Length | ForEach-Object { "== $($_.Name)"; Get-Content $_.FullName -TotalCount 25 }
g++ (Get-ChildItem "$Out\*.o").FullName -shared -s -static -static-libgcc -static-libstdc++ "-Wl,--kill-at" -o "$Out\wramx.dll"
if ($?) { Get-Item "$Out\wramx.dll" | ForEach-Object { "$($_.FullName) $($_.Length) bytes" } }
