# collect_logs.ps1
# Captura logs del kernel/Android desde un telefono conectado por USB (ADB)
# y, opcionalmente, los sube a la rama actual del repositorio.
#
# Uso (PowerShell, desde la raiz del repositorio):
#   powershell -ExecutionPolicy Bypass -File tools\collect_logs.ps1
#   powershell -ExecutionPolicy Bypass -File tools\collect_logs.ps1 -Push
#
# Requisitos: platform-tools (adb) en el PATH y depuracion USB activa.

param(
    [switch]$Push
)

$ErrorActionPreference = "Continue"
$stamp = Get-Date -Format "yyyyMMdd-HHmmss"
$outDir = Join-Path "logs" $stamp
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

function Require-Command($name) {
    if (-not (Get-Command $name -ErrorAction SilentlyContinue)) {
        Write-Error "No se encontro '$name' en el PATH. Instala SDK Platform-Tools."
        exit 1
    }
}

Require-Command "adb"

Write-Host "Dispositivos ADB:"
$devices = adb devices | Select-String -Pattern "`tdevice$"
if (-not $devices) {
    Write-Error "No hay dispositivo en estado 'device'. Revisa USB y la depuracion USB."
    exit 1
}
adb devices | Out-File -FilePath (Join-Path $outDir "adb_devices.txt") -Encoding utf8

Write-Host "Capturando uname, propiedades y logcat..."
adb shell uname -a | Out-File (Join-Path $outDir "uname.txt") -Encoding utf8
adb shell getprop | Out-File (Join-Path $outDir "getprop.txt") -Encoding utf8
adb logcat -d | Out-File (Join-Path $outDir "logcat.txt") -Encoding utf8
adb logcat -b kernel -d | Out-File (Join-Path $outDir "logcat_kernel.txt") -Encoding utf8

Write-Host "Capturando dmesg y last_kmsg (si existe)..."
adb shell "su -c dmesg 2>/dev/null || dmesg" | Out-File (Join-Path $outDir "dmesg.txt") -Encoding utf8
adb shell "cat /proc/last_kmsg 2>/dev/null" | Out-File (Join-Path $outDir "last_kmsg.txt") -Encoding utf8
adb shell "cat /sys/fs/pstore/console-ramoops-0 2>/dev/null" | Out-File (Join-Path $outDir "pstore_console.txt") -Encoding utf8

Write-Host "Generando bugreport (puede tardar)..."
adb bugreport (Join-Path $outDir "bugreport.zip") | Out-Null

Write-Host "Logs guardados en: $outDir"

if ($Push) {
    $branch = git rev-parse --abbrev-ref HEAD
    Write-Host "Subiendo a la rama actual: $branch"
    git add $outDir
    git commit -m "logs: captura $stamp"
    git push origin $branch
}
