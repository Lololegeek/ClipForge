# Plays tests/crosshair.uiscript on the packaged application, with its own data folder. The clipboard is used by the
# test. The window opens outside the screen. Pictures of the page are left in artifacts/crosshair.
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
$app=(Resolve-Path dist/ClipForge).Path
$data=Join-Path $PWD 'artifacts/crosshair'
if(Test-Path $data){Remove-Item $data -Recurse -Force}
New-Item -ItemType Directory -Force "$data/clips" | Out-Null
Copy-Item assets/branding/clipforge-logo-rond.png "$data/clips/Mon logo.png"
$settings=@{clips="$data/clips".Replace('\','/');temporary="$data/temp".Replace('\','/');audio='disabled';microphone='disabled';onboarded=$true;newUi=$true;newUiIntro=$true
 alwaysReplay=$false;autoCapture=$false;autoUpdate=$false;discordPresence=$false;startMinimized=$false}
[IO.File]::WriteAllText("$data/settings.json",($settings|ConvertTo-Json))
# ClipForge points "start with Windows" at the copy that runs: put the installed one back afterwards.
$run='HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$autostart=(Get-ItemProperty $run -ErrorAction SilentlyContinue).ClipForge
$script=(Resolve-Path tests/crosshair.uiscript).Path
$expected=@(Select-String -Path $script -Pattern '^\d+ (eval|on) ').Count
try{
 $p=Start-Process "$app/ClipForge.exe" -ArgumentList '--offscreen-window','--data-dir',('"'+$data+'"'),'--ui-script',('"'+$script+'"') -PassThru
 $null=$p.Handle
 if(!$p.WaitForExit(90000)){ $p.Kill();throw 'Crosshair page test timed out.' }
}finally{
 if($autostart){Set-ItemProperty $run -Name ClipForge -Value $autostart}
}
$log=@(Get-Content "$data/clipforge.log" -Encoding utf8)
$results=@($log | Where-Object { $_ -match 'ui-script: ' })
$failed=@($results | Where-Object { $_ -notmatch '=> true$' })
$failed | ForEach-Object { Write-Host "FAIL $_" }
Write-Host "Crosshair page: $($results.Count-$failed.Count) of $expected checks passed."
# An error in a file of the page does not stop the script: look for it.
$errors=@($log | Where-Object { $_ -match 'qrc:/ui/.*crosshair.*(Error|Cannot|Unable|loop)' })
$errors | ForEach-Object { Write-Host "QML $_" }
if($failed.Count -or $errors.Count -or $results.Count -ne $expected){ $log | Select-Object -Last 60;throw 'Crosshair page tests failed.' }
if($p.ExitCode){throw "The application ended with code $($p.ExitCode)"}
