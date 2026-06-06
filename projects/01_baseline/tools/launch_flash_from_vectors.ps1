param(
    [string]$ProbeUid = "SN.33FF4D5074",
    [string]$PyOcdTarget = "cortex_m",
    [string]$FlashBase = "0x08000000",
    [switch]$SkipHardwareReset
)

$ErrorActionPreference = "Stop"

$prepareCommand = if ($SkipHardwareReset) { "halt" } else { "reset halt HARDWARE" }
$vectorOutput = & py -3 -m pyocd commander -u $ProbeUid -t $PyOcdTarget -M attach -W -c $prepareCommand -c "read32 $FlashBase 8" 2>&1
$vectorText = ($vectorOutput | Out-String)
if ($LASTEXITCODE -ne 0) {
    throw "pyOCD vector read failed:`n$vectorText"
}

$escapedBase = [regex]::Escape($FlashBase.ToLower().Replace("0x", ""))
$match = [regex]::Match($vectorText.ToLower(), "$escapedBase\s*:\s*([0-9a-f]{8})\s+([0-9a-f]{8})")
if (-not $match.Success) {
    throw "Unable to parse flash vectors from pyOCD output:`n$vectorText"
}

$initialSp = "0x" + $match.Groups[1].Value
$resetHandler = "0x" + $match.Groups[2].Value
Write-Host "Flash vector initial_sp=$initialSp reset_handler=$resetHandler"

& py -3 -m pyocd commander -u $ProbeUid -t $PyOcdTarget -M attach -W `
    -c $prepareCommand `
    -c "write32 0xE000ED08 $FlashBase" `
    -c "wreg sp $initialSp" `
    -c "wreg pc $resetHandler" `
    -c "wreg xpsr 0x01000000" `
    -c "wreg primask 0" `
    -c "wreg faultmask 0" `
    -c "wreg basepri 0" `
    -c "go"
if ($LASTEXITCODE -ne 0) {
    throw "pyOCD flash-vector launch failed"
}