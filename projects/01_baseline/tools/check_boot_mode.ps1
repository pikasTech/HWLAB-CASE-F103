param(
    [string]$ProbeUid = "SN.33FF4D5074",
    [string]$PyOcdTarget = "stm32f103rc",
    [string]$Port = "COM8"
)

$ErrorActionPreference = "Stop"

$resetOutput = & py -3 -m pyocd commander -u $ProbeUid -t $PyOcdTarget -M attach -W `
    -c "reset halt HARDWARE" `
    -c "read32 0xE0042000" `
    -c "read32 0x00000000 8" `
    -c "read32 0x08000000 8" `
    -c "read32 0x1FFFF000 8" `
    -c "reg pc sp" `
    -c "go" 2>&1
$resetText = ($resetOutput | Out-String)

$bootAckHex = ""
try {
    $serial = [System.IO.Ports.SerialPort]::new($Port, 115200, [System.IO.Ports.Parity]::Even, 8, [System.IO.Ports.StopBits]::One)
    $serial.DtrEnable = $false
    $serial.RtsEnable = $false
    $serial.ReadTimeout = 500
    $serial.WriteTimeout = 500
    $serial.Open()
    Start-Sleep -Milliseconds 100
    $serial.Write([byte[]](0x7F), 0, 1)
    Start-Sleep -Milliseconds 200
    $count = $serial.BytesToRead
    if ($count -gt 0) {
        $buf = New-Object byte[] $count
        [void]$serial.Read($buf, 0, $count)
        $bootAckHex = (($buf | ForEach-Object { $_.ToString("X2") }) -join " ")
    }
} finally {
    if ($serial -and $serial.IsOpen) { $serial.Close() }
    if ($serial) { $serial.Dispose() }
}

[pscustomobject]@{
    resetProbeUid = $ProbeUid
    pyocdTarget = $PyOcdTarget
    serialPort = $Port
    resetProbeOutput = $resetText.Trim()
    usartBootloaderSyncHex = $bootAckHex
    normalFlashBootExpected = "0x00000000 vector should match 0x08000000, and USART bootloader sync should not return 0x79"
} | ConvertTo-Json -Depth 3