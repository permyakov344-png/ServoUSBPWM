param(
    [string]$Port = "",
    [string]$Fqbn = "esp32:esp32:esp32c3"
)

$ErrorActionPreference = "Stop"

try { [Console]::OutputEncoding = [System.Text.Encoding]::UTF8 } catch { }

$sketch = Join-Path $PSScriptRoot "firmware\ServoUSBPWM"

if (-not (Get-Command arduino-cli -ErrorAction SilentlyContinue)) {
    Write-Host "arduino-cli не найден. Установите:" -ForegroundColor Red
    Write-Host "  winget install ArduinoSA.CLI"
    exit 1
}

Write-Host "Проверяю ядро esp32..." -ForegroundColor Cyan
$cores = arduino-cli core list 2>&1 | Out-String
if ($cores -notmatch "esp32:esp32") {
    Write-Host "Ставлю ядро esp32 (это долго, один раз)..." -ForegroundColor Yellow
    arduino-cli core update-index
    arduino-cli core install esp32:esp32
}

Write-Host "Проверяю библиотеку ESP32Servo..." -ForegroundColor Cyan
$libs = arduino-cli lib list 2>&1 | Out-String
if ($libs -notmatch "ESP32Servo") {
    Write-Host "  ставлю ESP32Servo" -ForegroundColor Yellow
    arduino-cli lib install ESP32Servo
    if ($LASTEXITCODE -ne 0) {
        Write-Host "  не удалось — установите ESP32Servo вручную через Менеджер библиотек" -ForegroundColor Red
        exit 1
    }
}

if ($Port -eq "") {
    Write-Host "Ищу плату..." -ForegroundColor Cyan
    $json = arduino-cli board list --format json | ConvertFrom-Json
    $ports = @($json.detected_ports | Where-Object { $_.port.protocol -eq "serial" })
    $found = @($ports | Where-Object { $_.matching_boards -and $_.matching_boards.Count -gt 0 })

    if ($found.Count -gt 0) {
        $Port = $found[0].port.address
        Write-Host "  найдена плата на $Port" -ForegroundColor Green
    } else {
        $real = @($ports | Where-Object { $_.port.address -ne "COM1" })
        if ($real.Count -eq 1) {
            $Port = $real[0].port.address
            Write-Host "  плата не опознана, но порт один: $Port" -ForegroundColor Yellow
        }
    }

    if ($Port -eq "") {
        Write-Host "Плата не найдена. Подключите её по USB или укажите порт вручную:" -ForegroundColor Red
        Write-Host "  .\flash.ps1 COM5"
        Write-Host ""
        Write-Host "Все последовательные порты:"
        arduino-cli board list
        exit 1
    }
}

Write-Host "Собираю..." -ForegroundColor Cyan
arduino-cli compile --fqbn $Fqbn $sketch
if ($LASTEXITCODE -ne 0) { Write-Host "Сборка не удалась." -ForegroundColor Red; exit 1 }

Write-Host "Заливаю в $Port..." -ForegroundColor Cyan
arduino-cli upload --fqbn $Fqbn -p $Port $sketch
if ($LASTEXITCODE -ne 0) { Write-Host "Загрузка не удалась." -ForegroundColor Red; exit 1 }

Write-Host "Готово. Прошивка залита в $Port" -ForegroundColor Green
Write-Host "Дальше: подключитесь к Wi-Fi 'ServoC3' (пароль ServoTest1) и откройте http://192.168.4.1"
