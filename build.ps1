<#!
.SYNOPSIS
    编译 BBCR-ModMenu：libModMenu.so（功能）+ classes.dex（菜单 UI）

.DESCRIPTION
    1. 用 javac + d8 把 java/ 下的菜单代码（你自己的那份）编译成 dex
    2. 用 NDK 编译 JNI 库 libModMenu.so
    3. 校验 so 的导出符号与 Java 的 native 声明一致

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File build.ps1
    powershell -ExecutionPolicy Bypass -File build.ps1 -Ndk C:\Android\Sdk\ndk\27.0.12077973 -Api 24
    powershell -ExecutionPolicy Bypass -File build.ps1 -JavaHome "C:\Program Files\Java\jdk-17"
#>
param(
    [string]$Ndk = "",
    [int]$Api = 24
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$stage = Join-Path ([System.IO.Path]::GetTempPath()) "bbcr-jni-build"
$soOut = Join-Path $root "libModMenu.so"
$buildDir = Join-Path $root "build"

$sdk = if ($env:ANDROID_SDK_ROOT) { $env:ANDROID_SDK_ROOT } elseif ($env:ANDROID_HOME) { $env:ANDROID_HOME } else { Join-Path $env:LOCALAPPDATA "Android\Sdk" }
$bt = (Get-ChildItem (Join-Path $sdk "build-tools") -Directory | Sort-Object Name | Select-Object -Last 1).FullName
$platformJar = (Get-ChildItem (Join-Path $sdk "platforms") -Directory | Sort-Object Name -Descending |
    ForEach-Object { Join-Path $_.FullName "android.jar" } | Where-Object { Test-Path $_ } | Select-Object -First 1)

function Find-JavaHome {
    param([string]$Explicit)
    $candidates = @()
    if ($Explicit) { $candidates += $Explicit }
    if ($env:JAVA_HOME) { $candidates += $env:JAVA_HOME }
    foreach ($base in @(
        (Join-Path $env:LOCALAPPDATA "Programs\Android Studio"),
        "C:\Program Files\Android\Android Studio",
        "C:\Program Files\Java",
        "C:\Program Files\Eclipse Adoptium"
    )) {
        if (Test-Path $base) {
            Get-ChildItem $base -Recurse -Filter "javac.exe" -ErrorAction SilentlyContinue |
                ForEach-Object { $candidates += (Split-Path -Parent (Split-Path -Parent $_.FullName)) }
        }
    }
    foreach ($p in $candidates) {
        if ($p -and (Test-Path (Join-Path $p "bin\javac.exe"))) { return $p }
    }
    $cmd = Get-Command javac.exe -ErrorAction SilentlyContinue
    if ($cmd) { return (Split-Path -Parent (Split-Path -Parent $cmd.Source)) }
    return $null
}

$javaHome = Find-JavaHome -Explicit $JavaHome
if (-not $javaHome) { throw "JDK 未找到，请设置 JAVA_HOME 或用 -JavaHome 指定" }
$env:JAVA_HOME = $javaHome
$env:SKIP_JDK_VERSION_CHECK = "true"
$env:SKIP_JDK_VERSION_CHECK = "true"

function Find-Ndk {
    param([string]$Explicit)
    $candidates = @()
    if ($Explicit) { $candidates += $Explicit }
    if ($env:ANDROID_NDK_HOME) { $candidates += $env:ANDROID_NDK_HOME }
    if ($env:ANDROID_NDK_ROOT) { $candidates += $env:ANDROID_NDK_ROOT }
    $ndkDir = Join-Path $sdk "ndk"
    if (Test-Path $ndkDir) {
        Get-ChildItem $ndkDir -Directory | Where-Object { $_.Name -match '^2[789]\.' } |
            Sort-Object Name -Descending | ForEach-Object { $candidates += $_.FullName }
        Get-ChildItem $ndkDir -Directory | Sort-Object Name -Descending | ForEach-Object { $candidates += $_.FullName }
    }
    foreach ($p in $candidates) {
        if ($p -and (Test-Path (Join-Path $p "toolchains\llvm\prebuilt\windows-x86_64\bin\clang++.exe"))) { return $p }
    }
    return $null
}

$ndkPath = Find-Ndk -Explicit $Ndk
if (-not $ndkPath) { throw "Android NDK 未找到，请设置 ANDROID_NDK_HOME 或用 -Ndk 指定" }
$tc = Join-Path $ndkPath "toolchains\llvm\prebuilt\windows-x86_64"
$clang = Join-Path $tc "bin\clang++.exe"

Write-Host "== tools =="
Write-Host " ndk         : $ndkPath"
Write-Host " build-tools : $(Split-Path -Leaf $bt)"
Write-Host " java        : $javaHome"
Write-Host " api         : $Api"

# ---------------------------------------------------------------- 1. 菜单 dex
Write-Host "`n== java -> dex =="
Remove-Item $buildDir -Recurse -Force -ErrorAction SilentlyContinue
$classes = Join-Path $buildDir "classes"
New-Item -ItemType Directory -Force -Path $classes | Out-Null

$javaSources = @(Get-ChildItem (Join-Path $root "java") -Recurse -Filter *.java | ForEach-Object { $_.FullName })
Write-Host (" sources     : " + (($javaSources | ForEach-Object { Split-Path -Leaf $_ }) -join ", "))

# javac 的 deprecation 提示会写到 stderr，PowerShell 会把它当成错误记录，所以走 cmd 只看退出码
$javacLog = Join-Path $buildDir "javac.log"
$javacCmd = '"' + (Join-Path $javaHome "bin\javac.exe") + '" --release 11 -nowarn -encoding UTF-8 -classpath "' +
    $platformJar + '" -d "' + $classes + '" ' + (($javaSources | ForEach-Object { '"' + $_ + '"' }) -join ' ')
$javacRaw = cmd /c ($javacCmd + ' 2>&1')
$javacExit = $LASTEXITCODE
if ($javacRaw) { Set-Content -Path $javacLog -Value ($javacRaw -join [Environment]::NewLine) -Encoding UTF8 }
if ($javacExit -ne 0) {
    if ($javacRaw) { $javacRaw | ForEach-Object { Write-Host " $_" } }
    throw "javac 失败 ($javacExit)"
}

$dexDir = Join-Path $buildDir "dex"
New-Item -ItemType Directory -Force -Path $dexDir | Out-Null
$classFiles = @(Get-ChildItem $classes -Recurse -Filter *.class | ForEach-Object { $_.FullName })
& (Join-Path $bt "d8.bat") --release --min-api $Api --lib $platformJar --output $dexDir @classFiles
if ($LASTEXITCODE -ne 0) { throw "d8 失败 ($LASTEXITCODE)" }
Copy-Item (Join-Path $dexDir "classes.dex") (Join-Path $root "classes2.dex") -Force
Write-Host (" classes2.dex: {0:N0} bytes" -f (Get-Item (Join-Path $root "classes2.dex")).Length)

# ---------------------------------------------------------------- 2. JNI 库
Write-Host "`n== libModMenu.so =="
# clang 从带空格的路径编译时 libc++ 会炸，先把源码拷到无空格目录
Remove-Item $stage -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path $stage | Out-Null
Copy-Item (Join-Path $root "src\*") $stage -Force

$flags = @(
    "-std=c++17", "-O2", "-fPIC", "-shared",
    "-Wall", "-Wextra", "-Wno-unused-parameter",
    "-fvisibility=hidden", "-ffunction-sections", "-fdata-sections",
    "-DNDEBUG", "--target=aarch64-linux-android$Api",
    "-I$stage",
    (Join-Path $stage "And64InlineHook.cpp"),
    (Join-Path $stage "log.cpp"),
    (Join-Path $stage "il2cpp.cpp"),
    (Join-Path $stage "manager.cpp"),
    (Join-Path $stage "movement.cpp"),
    (Join-Path $stage "player.cpp"),
    (Join-Path $stage "items.cpp"),
    (Join-Path $stage "text.cpp"),

    (Join-Path $stage "worker.cpp"),
    (Join-Path $stage "jni.cpp"),
    "-static-libstdc++", "-Wl,--exclude-libs,ALL", "-Wl,--gc-sections",
    "-llog", "-ldl",
    "-o", $soOut
)
& $clang @flags
if ($LASTEXITCODE -ne 0) { throw "编译失败 ($LASTEXITCODE)" }

# ---------------------------------------------------------------- 3. 校验
$readelf = Join-Path $tc "bin\llvm-readelf.exe"
$nm = Join-Path $tc "bin\llvm-nm.exe"
Write-Host ("`nOK: libModMenu.so  {0:N0} bytes" -f (Get-Item $soOut).Length)
(& $readelf -h $soOut | Select-String "Machine").Line.Trim() | ForEach-Object { Write-Host " $_" }
& $readelf -d $soOut | Select-String "NEEDED" | ForEach-Object { Write-Host " $($_.Line.Trim())" }

$exported = @(& $nm -D --defined-only $soOut | Select-String " T Java_\w+" | ForEach-Object { ($_ -split '\s+')[-1] })
foreach ($m in $exported) { Write-Host " $m" }

# Java 里声明的 native 方法必须都能在 so 里找到
$missing = @()
$nativeJava = Get-Content (Join-Path $root "java\bbcr\mod\menu\Native.java") -Raw
foreach ($m in [regex]::Matches($nativeJava, 'native\s+\w+\s+(n\w+)\(')) {
    $symbol = "Java_bbcr_mod_menu_Native_" + $m.Groups[1].Value
    if ($exported -notcontains $symbol) { $missing += $symbol }
}
if ($missing.Count -gt 0) { throw ("JNI 符号缺失: " + ($missing -join ", ")) }
Write-Host " JNI symbols match Native.java"

# 未定义符号必须全部来自系统库，否则 dlopen 会失败（而且不会有任何日志）
$undef = @(& $nm -D -u $soOut | Select-String '^\s+U ' | ForEach-Object { ($_ -split '\s+')[-1] })
$badUndef = $undef | Where-Object { $_ -notmatch '@LIBC$|^__android_log_print$' }
if ($badUndef.Count -gt 0) { throw ("存在无法解析的符号，dlopen 会失败: " + ($badUndef -join ", ")) }
Write-Host " no unresolved non-system symbols"
