param([string]$Port)

$ideCli = Join-Path $env:LOCALAPPDATA 'Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe'
$pathCli = Get-Command arduino-cli -ErrorAction SilentlyContinue
if (Test-Path -LiteralPath $ideCli) {
    $cli = $ideCli
} elseif ($pathCli) {
    $cli = $pathCli.Source
} else {
    throw 'Arduino CLI was not found. Install Arduino IDE or put arduino-cli on PATH.'
}

$config = Join-Path $env:USERPROFILE '.arduinoIDE\arduino-cli.yaml'
$configArgs = @()
if (Test-Path -LiteralPath $config) { $configArgs = @('--config-file', $config) }

$board = 'esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=default_8MB,CDCOnBoot=default'
$buildPath = Join-Path $env:TEMP 'ascend-crowpanel-build'
$sketch = Join-Path $PSScriptRoot 'firmware\Ascend_Fleet_Tracker'
& $cli @configArgs compile --fqbn $board --build-path $buildPath --build-property 'compiler.cpp.extra_flags=-DASCEND_CROWPANEL_7=1' $sketch
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
Write-Output "CrowPanel firmware built in $buildPath"
if ($Port) {
    & $cli @configArgs upload --fqbn $board --port $Port --input-dir $buildPath $sketch
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
