$ErrorActionPreference = 'Stop'
$package = @(Get-ChildItem packages/qtgo-*-windows-x86_64.exe)
if ($package.Count -ne 1) { throw 'Expected one Windows installer' }
$version = $package[0].Name -replace '^qtgo-|-windows-x86_64\.exe$', ''
$root = "$env:LOCALAPPDATA\Programs\QtGo"
$program = "$root\bin\qtgo.exe"
$shortcut = "$env:APPDATA\Microsoft\Windows\Start Menu\Programs\QtGo.lnk"
$uninstall = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\io.github.nirogu.qtgo_is1'
$classes = 'HKCU:\Software\Classes'
$settings = 'HKCU:\Software\QtGo\QtGo'
if ((Test-Path $root) -or (Test-Path $settings)) { throw 'Expected a clean runner' }

function Invoke-Installer($file) {
  $process = Start-Process $file -ArgumentList '/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART' -PassThru
  if (!$process.WaitForExit(120000) -or $process.ExitCode -ne 0) {
    throw "Installer failed or timed out: $file"
  }
}

function Test-InstalledGame {
  Get-ChildItem Env: | Where-Object Name -Match '^(QT_|QML)' | Remove-Item
  cmake "-DPROGRAM=$program" "-DVERSION=$version" "-DLICENSES=$root\licenses" -P "$PSScriptRoot/check-standalone.cmake"
  if ($LASTEXITCODE) { throw 'Installed package checks failed' }
  $env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
  $app = Start-Process $program -ArgumentList '-- "棋譜 test.sgf"' -WorkingDirectory $PWD.Path -PassThru
  try {
    for ($i = 0; $i -lt 100; $i++) {
      if ($app.HasExited) { throw 'QtGo quit during startup' }
      $engine = Get-CimInstance Win32_Process -Filter "ParentProcessId=$($app.Id) AND Name='gnugo.exe'"
      if ($engine.ExecutablePath -eq "$root\bin\gnugo.exe" -and $engine.CommandLine -match ' --boardsize 9 ') {
        Start-Sleep -Seconds 1
        if ($app.HasExited) { throw 'QtGo quit after loading the game' }
        Get-Process -Id $engine.ProcessId | Out-Null
        return
      }
      Start-Sleep -Milliseconds 100
    }
    throw 'QtGo failed to load the SGF with the bundled engine'
  } finally {
    if (!$app.HasExited) { $app.Kill($true); $app.WaitForExit() }
  }
}

New-Item $settings -Force | Out-Null
Set-ItemProperty $settings -Name coordinates -Value 'true'
function Confirm-Preferences {
  if ((Get-ItemPropertyValue $settings coordinates) -ne 'true') { throw 'Lost user preferences' }
}
foreach ($attempt in 1..2) {
  Invoke-Installer $package[0].FullName
  if (!(Test-Path $shortcut)) { throw 'Missing Start menu shortcut' }
  $entry = Get-ItemProperty $uninstall
  if ($entry.DisplayVersion -ne $version) { throw 'Unexpected installed version' }
  $openWith = Get-ItemPropertyValue "$classes\.sgf\OpenWithProgids" 'QtGo.SGF'
  $command = (Get-Item "$classes\QtGo.SGF\shell\open\command").GetValue('')
  if ($openWith -ne '' -or $command -ne ('"{0}" -- "%1"' -f $program)) { throw 'Incorrect SGF registration' }
  Confirm-Preferences
}
foreach ($runtime in 'msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll') {
  if (!(Test-Path "$root\bin\$runtime")) { throw "Missing $runtime" }
}
$work = New-Item -ItemType Directory -Path "$env:RUNNER_TEMP\qtgo-check"
Push-Location $work
try {
  Test-InstalledGame
} finally {
  Pop-Location
  Remove-Item $work -Recurse -Force
}
Invoke-Installer $entry.UninstallString.Trim('"')
if ((Test-Path $shortcut) -or (Test-Path $program)) { throw 'Incomplete uninstall' }
Confirm-Preferences
Remove-ItemProperty $settings -Name coordinates
