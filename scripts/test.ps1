param([switch]$Capture,[switch]$WindowCapture,[switch]$FullHD,[switch]$Software,[int]$Seconds=32)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
New-Item -ItemType Directory -Force artifacts | Out-Null
& ./dist/ClipForge/core_tests.exe -o artifacts/unit.txt,txt
if($LASTEXITCODE){throw 'Core tests failed.'}
& ./dist/ClipForge/archive_tests.exe -o artifacts/archive.txt,txt
if($LASTEXITCODE){throw 'Archive (.cfclip) tests failed.'}
& ./dist/ClipForge/kill_tests.exe -o artifacts/kills.txt,txt
if($LASTEXITCODE){throw 'Kill detection tests failed.'}
& ./dist/ClipForge/share_tests.exe -o artifacts/share.txt,txt
if($LASTEXITCODE){throw 'Editing and sharing tests failed.'}
& ./dist/ClipForge/export_tests.exe -o artifacts/exports.txt,txt
if($LASTEXITCODE){throw 'Export tests failed.'}
& ./dist/ClipForge/speech_tests.exe -o artifacts/speech.txt,txt
if($LASTEXITCODE){throw 'Automatic subtitle tests failed.'}
& ./dist/ClipForge/crosshair_tests.exe -o artifacts/crosshair.txt,txt
# The window over a full-screen program is skipped where Windows keeps another one in front: say so.
Select-String artifacts/crosshair.txt -Pattern '^SKIP|^Totals' | ForEach-Object { Write-Host "Crosshair: $($_.Line)" }
if($LASTEXITCODE){throw 'Crosshair tests failed.'}
& ./scripts/test_interface.ps1
& ./scripts/test_crosshair_page.ps1
if($Capture -or $WindowCapture){
 $name=if($WindowCapture){'window-test'}else{'capture-test'}
 $data=Join-Path $PWD ("artifacts/"+$name+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss'))
 $arguments=@('--self-test','--headless','--test-seconds',"$Seconds",'--data-dir',('"'+$data+'"'))
 if($WindowCapture){$arguments+='--window-test'}
 if($FullHD){$arguments+='--test-1080'}
 if($Software){$arguments+='--software-test'}
 $p=Start-Process "$PWD/dist/ClipForge/ClipForge.exe" -ArgumentList $arguments -WindowStyle Hidden -PassThru
 if(!$p.WaitForExit(($Seconds+30)*1000)){ $p.Kill();throw 'Capture test timed out.' }
 if($p.ExitCode){throw "Capture application failed: $($p.ExitCode)"}
 $validation=@('scripts/validate_media.py',$data,'--seconds',$(if($Seconds -gt 60){60}else{15}))
 if($FullHD){$validation+=@('--width','1920','--height','1080','--fps','60')}
 python @validation
 if($LASTEXITCODE){throw 'Media validation failed.'}
 $env:CLIPFORGE_TEST_VIDEO=(Get-ChildItem "$data/clips" -Filter '*.mp4'|Select-Object -First 1).FullName
 $env:CLIPFORGE_TEST_WATERMARK=(Resolve-Path assets/branding/clipforge-logo-rond.png).Path
 $env:CLIPFORGE_TEST_OUTPUT=Join-Path $data 'export.mp4'
 if(!$FullHD){& ./dist/ClipForge/media_tests.exe -o "$data/media-tests.txt,txt"}
 if($LASTEXITCODE){throw 'Media integration tests failed.'}
}
Write-Host 'Requested checks passed.'
