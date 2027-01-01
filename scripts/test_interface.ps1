# Plays tests/controller.uiscript on the packaged application, with its own data folder and two made-up clips.
# The clipboard is used by the test. The window opens outside the screen.
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
$app=(Resolve-Path dist/ClipForge).Path
$data=Join-Path $PWD ('artifacts/interface-'+(Get-Date -Format 'yyyyMMdd-HHmmss'))
# An accent, an apostrophe and a "#", as in a real user folder. Written with codes: this file stays ASCII.
$clips="$data/Clips d'$([char]0xE9)t$([char]0xE9) #1"
New-Item -ItemType Directory -Force $clips | Out-Null
# 4 s of 320x240 grey and silence: the bundled FFmpeg has no test source of its own.
$video="$data/source.yuv";$sound="$data/source.pcm"
$grey=New-Object byte[] (320*240*3/2*30*4)
for($i=0;$i -lt $grey.Length;$i+=997){$grey[$i]=128}
[IO.File]::WriteAllBytes($video,$grey)
[IO.File]::WriteAllBytes($sound,(New-Object byte[] (48000*2*4)))
foreach($name in 'Alpha','Beta'){
 & "$app/tools/ffmpeg.exe" -v error -nostdin -y -f rawvideo -pix_fmt yuv420p -s 320x240 -r 30 -i $video -f s16le -ar 48000 -ac 1 -i $sound -c:v libx264 -g 15 -c:a aac "$clips/$name.mp4"
 if($LASTEXITCODE){throw "Could not make $name.mp4"}
}
& "$app/cfclip.exe" pack "$clips/Beta.mp4" "$clips/Beta.cfclip" --ffmpeg "$app/tools"
if($LASTEXITCODE){throw 'Could not make Beta.cfclip'}
Remove-Item "$clips/Beta.mp4",$video,$sound
# The library ignores files written in the last seconds.
Get-ChildItem $clips | ForEach-Object { $_.LastWriteTime=(Get-Date).AddMinutes(-5) }
$settings=@{clips=$clips.Replace('\','/');temporary="$data/temp".Replace('\','/');audio='disabled';microphone='disabled';onboarded=$true;newUiIntro=$true
 alwaysReplay=$false;autoCapture=$false;autoUpdate=$false;discordPresence=$false;startMinimized=$false}
[IO.File]::WriteAllText("$data/settings.json",($settings|ConvertTo-Json))
# ClipForge points "start with Windows" at the copy that runs: put the installed one back afterwards.
$run='HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$autostart=(Get-ItemProperty $run -ErrorAction SilentlyContinue).ClipForge
$script=(Resolve-Path tests/controller.uiscript).Path
$expected=@(Select-String -Path $script -Pattern '^\d+ eval ').Count
try{
 $p=Start-Process "$app/ClipForge.exe" -ArgumentList '--offscreen-window','--data-dir',('"'+$data+'"'),'--ui-script',('"'+$script+'"') -PassThru
 $null=$p.Handle
 if(!$p.WaitForExit(240000)){ $p.Kill();throw 'Interface test timed out.' }
}finally{
 if($autostart){Set-ItemProperty $run -Name ClipForge -Value $autostart}
}
$results=@(Get-Content "$data/clipforge.log" -Encoding utf8 | Where-Object { $_ -match 'ui-script: ' })
$failed=@($results | Where-Object { $_ -notmatch '=> true$' })
$failed | ForEach-Object { Write-Host "FAIL $_" }
Write-Host "Interface: $($results.Count-$failed.Count) of $expected checks passed."
if($failed.Count -or $results.Count -ne $expected){ Get-Content "$data/clipforge.log" -Encoding utf8 -Tail 60;throw 'Interface tests failed.' }
# The other formats, from the same clip. FFmpeg cannot read an animated WebP: its header is checked instead.
function Probe($path,$entries){ (& "$app/tools/ffprobe.exe" -v error -select_streams v:0 -show_entries "stream=$entries" -of csv=p=0 $path) -join '' }
foreach($file in @{'Alpha 2 Anim.gif'='gif,320,240';'Alpha 2 HEVC.mp4'='hevc,320,240';'Alpha 2 Cadre.mp4'='h264,160,120';'Alpha 2 Badge.mp4'='h264,320,240'}.GetEnumerator()){
 $path="$clips/Exports/$($file.Key)"
 if(!(Test-Path $path)){throw "Missing export: $($file.Key)"}
 $found=Probe $path 'codec_name,width,height'
 Write-Host "$($file.Key): $found"
 if($found -ne $file.Value){throw "$($file.Key) is $found instead of $($file.Value)"}
}
$webp=[IO.File]::ReadAllBytes("$clips/Exports/Alpha 2 Anim.webp")
$ascii=[Text.Encoding]::ASCII.GetString($webp)
if($ascii.Substring(0,4) -ne 'RIFF' -or $ascii.Substring(8,4) -ne 'WEBP' -or $ascii.IndexOf('ANMF') -lt 0){throw 'Alpha 2 Anim.webp is not an animated WebP'}
# The watermark is the light thing on the dark picture, bottom right.
$pixels="$data/badge.gray"
& "$app/tools/ffmpeg.exe" -v error -nostdin -y -i "$clips/Exports/Alpha 2 Badge.mp4" -frames:v 1 -f rawvideo -pix_fmt gray $pixels
$gray=[IO.File]::ReadAllBytes($pixels)
$light=@(0,0)
for($y=0;$y -lt 240;$y++){for($x=0;$x -lt 320;$x++){if($gray[$y*320+$x] -gt 150){$light[[int]($x -ge 160 -and $y -ge 120)]++}}}
Write-Host "Watermark: $($light[1]) light pixels in its corner, $($light[0]) elsewhere"
if($light[1] -lt 20 -or $light[0]*4 -gt $light[1]){throw 'The watermark is not in its corner'}
# Passages 0-1 s and 2-3 s at double speed, then the whole clip after the undo.
foreach($file in @{'Alpha 2 Test.mp4'=1.5;'Alpha 2 Test (2).mp4'=4;'Beta.mp4'=4}.GetEnumerator()){
 $path="$clips/Exports/$($file.Key)"
 if(!(Test-Path $path)){throw "Missing export: $($file.Key)"}
 $length=[double]::Parse((& "$app/tools/ffprobe.exe" -v error -show_entries format=duration -of csv=p=0 $path),[Globalization.CultureInfo]::InvariantCulture)
 Write-Host "$($file.Key): $length s"
 if([Math]::Abs($length-$file.Value) -gt 0.25){throw "$($file.Key) lasts $length s instead of $($file.Value) s"}
}
if($p.ExitCode){throw "The application ended with code $($p.ExitCode)"}
