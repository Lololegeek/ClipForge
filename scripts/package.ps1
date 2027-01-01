param([switch]$SkipZip)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
Set-Location $root
$out=Join-Path $root 'dist/ClipForge'
foreach($stale in @("$out/tools","$out/licenses/Qt-SBOM")){ if(Test-Path $stale){ Remove-Item $stale -Recurse -Force } }
New-Item -ItemType Directory -Force $out,"$out/obs/bin/64bit","$out/obs/obs-plugins/64bit","$out/obs/data","$out/tools","$out/licenses" | Out-Null
Copy-Item build/ClipForge.exe $out -Force
Copy-Item assets/ClipForge.ico $out -Force
# Only load the multimedia modules used by ClipForge; never load the OBS frontend.
Get-ChildItem .deps/obs/bin/64bit -File | Where-Object { $_.Extension -eq '.dll' -or $_.Name -in @('obs-ffmpeg-mux.exe','obs-amf-test.exe','obs-nvenc-test.exe','obs-qsv-test.exe') } | Copy-Item -Destination "$out/obs/bin/64bit" -Force
Copy-Item .deps/obs/bin/64bit/obs.dll $out -Force
Copy-Item .deps/obs/bin/64bit/obs-ffmpeg-mux.exe,.deps/obs/bin/64bit/obs-amf-test.exe,.deps/obs/bin/64bit/obs-qsv-test.exe,.deps/obs/bin/64bit/obs-nvenc-test.exe $out -Force
Get-ChildItem .deps/obs/bin/64bit -Filter '*.dll' | Where-Object { $_.Name -notlike 'Qt*' } | Copy-Item -Destination $out -Force
foreach($name in @('obs-ffmpeg','obs-x264','win-capture','win-wasapi','obs-qsv11','obs-nvenc','image-source')) {
 $dll=".deps/obs/obs-plugins/64bit/$name.dll"
 if(Test-Path $dll){Copy-Item $dll "$out/obs/obs-plugins/64bit" -Force}
 if(Test-Path ".deps/obs/data/obs-plugins/$name"){New-Item -ItemType Directory -Force "$out/obs/data/obs-plugins" | Out-Null;Copy-Item ".deps/obs/data/obs-plugins/$name" "$out/obs/data/obs-plugins" -Recurse -Force}
}
Copy-Item .deps/obs/data/libobs "$out/obs/data" -Recurse -Force
# Shared FFmpeg build: ffmpeg.exe and ffprobe.exe are tiny and use one set of DLLs (the static build stored ~150 MB twice).
# .deps/ffmpeg-mini is our trimmed build (only the codecs/filters ClipForge uses); .deps/ffmpeg-shared is the full gyan build.
$ffDir=if(Test-Path .deps/ffmpeg-mini/bin){'.deps/ffmpeg-mini/bin'}elseif(Test-Path .deps/ffmpeg-shared/bin){'.deps/ffmpeg-shared/bin'}else{$null}
if($ffDir){ Copy-Item "$ffDir/*" "$out/tools" -Force }
else { foreach($tool in @('ffmpeg','ffprobe')) { $command=Get-Command "$tool.exe";Copy-Item $command.Source "$out/tools/$tool.exe" -Force } }
# A stale or partial FFmpeg silently turns "Compression haute (AV1)" into a plain copy: say so while packaging.
$encoders=& "$out/tools/ffmpeg.exe" -hide_banner -encoders
foreach($name in 'libsvtav1','libopus'){ if(!($encoders -match " $name ")){ Write-Warning "FFmpeg has no $name encoder: AV1 high compression will not work (see packaging/ffmpeg-mini/README.md)." } }
& .deps/Qt/6.8.3/msvc2022_64/bin/windeployqt.exe --release --no-translations --qmldir "$root/ui" "$out/ClipForge.exe"
if($LASTEXITCODE){throw 'Qt deployment failed.'}
$vs=& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -property installationPath
$crt=Get-ChildItem "$vs/VC/Redist/MSVC" -Filter msvcp140.dll -Recurse | Where-Object { $_.FullName -match '\\x64\\Microsoft\.VC\d+\.CRT\\' -and $_.FullName -notmatch '\\onecore\\' } | Sort-Object FullName -Descending | Select-Object -First 1
if(!$crt){throw 'MSVC app-local redistributable DLLs not found.'}
Copy-Item "$($crt.DirectoryName)/*.dll" $out -Force
# Automatic subtitles: whisper.cpp's Parakeet engine and the OpenMP runtime it needs. The model is downloaded on demand.
$openmp=Get-ChildItem (Split-Path $crt.DirectoryName -Parent) -Filter vcomp140.dll -Recurse | Select-Object -First 1
if(!$openmp){throw 'MSVC OpenMP redistributable not found.'}
New-Item -ItemType Directory -Force "$out/tools/speech" | Out-Null
Copy-Item .deps/parakeet/* "$out/tools/speech" -Exclude ggml-vulkan.dll -Force
# Loaded only to run on the graphics card (src/speech/Transcriber.cpp).
if(Test-Path .deps/parakeet/ggml-vulkan.dll){New-Item -ItemType Directory -Force "$out/tools/speech/gpu" | Out-Null;Copy-Item .deps/parakeet/ggml-vulkan.dll "$out/tools/speech/gpu" -Force}
else{Write-Warning 'ggml-vulkan.dll is missing: subtitles will only use the processor (packaging/parakeet/build-vulkan.ps1).'}
Copy-Item $openmp.FullName "$out/tools/speech" -Force
Copy-Item packaging/parakeet/LICENSE-whisper.cpp.txt "$out/licenses/whisper.cpp.txt" -Force
# Developer tests use the same libraries as the portable build.
Copy-Item build/core_tests.exe $out -Force
Copy-Item build/media_tests.exe $out -Force
Copy-Item build/archive_tests.exe,build/kill_tests.exe,build/share_tests.exe,build/export_tests.exe,build/speech_tests.exe,build/crosshair_tests.exe,build/cfclip.exe $out -Force
Copy-Item build/ClipForgeFixture.exe $out -Force
Copy-Item .deps/Qt/6.8.3/msvc2022_64/plugins/platforms/qoffscreen.dll "$out/platforms" -Force
Copy-Item .deps/Qt/6.8.3/msvc2022_64/bin/Qt6Test.dll $out -Force
Copy-Item README.md,LICENSE,THIRD_PARTY.md $out -Force
Copy-Item .deps/obs-source/obs-studio-32.2.2-sources/COPYING "$out/licenses/OBS-GPL.txt" -Force
if(Test-Path .deps/release-notices/qt-everywhere-src-6.8.3/qtbase/LICENSES){
 Copy-Item .deps/release-notices/qt-everywhere-src-6.8.3/qtbase/LICENSES "$out/licenses/Qt" -Recurse -Force
}
if(Test-Path .deps/release-notices/ffmpeg-7.1.1){
 if(Test-Path "$out/licenses/FFmpeg"){Remove-Item "$out/licenses/FFmpeg" -Recurse -Force}
 Copy-Item .deps/release-notices/ffmpeg-7.1.1 "$out/licenses/FFmpeg" -Recurse -Force
 & "$out/tools/ffmpeg.exe" -version | Set-Content "$out/licenses/FFmpeg-build.txt" -Encoding utf8
}
Copy-Item docs "$out/docs" -Recurse -Force
# De-duplicate: DLLs identical to the root copy are resolved from the app folder. Only the graphics modules OBS loads by path must stay in obs/bin/64bit.
foreach($dup in Get-ChildItem "$out/obs/bin/64bit" -Filter '*.dll' -File){
 if($dup.Name -in @('libobs-d3d11.dll','libobs-opengl.dll')){continue}
 $rootCopy=Join-Path $out $dup.Name
 if((Test-Path $rootCopy) -and ((Get-FileHash $rootCopy).Hash -eq (Get-FileHash $dup.FullName).Hash)){Remove-Item $dup.FullName -Force}
}
@('[Paths]','Plugins=.','QmlImports=qml') | Set-Content "$out/qt.conf" -Encoding ascii
$files=Get-ChildItem $out -Recurse -File
Write-Host ('Package size: {0:N0} MB in {1} files' -f (($files|Measure-Object Length -Sum).Sum/1MB),$files.Count)
$files|Sort-Object Length -Descending|Select-Object -First 25|ForEach-Object{Write-Host ('{0,8:N1} MB  {1}' -f ($_.Length/1MB),$_.FullName.Substring($out.Length+1))}
if(!$SkipZip){$zipTool=if(Test-Path 'C:\Program Files\7-Zip\7z.exe'){'C:\Program Files\7-Zip\7z.exe'}else{(Get-Command 7z.exe).Source}; if(Test-Path "$root/dist/ClipForge-Windows-x64.zip"){Remove-Item "$root/dist/ClipForge-Windows-x64.zip" -Force};& $zipTool a -tzip -mm=Deflate '-mx=9' '-mmt=2' '-xr!core_tests.exe' '-xr!media_tests.exe' '-xr!archive_tests.exe' '-xr!kill_tests.exe' '-xr!share_tests.exe' '-xr!export_tests.exe' '-xr!speech_tests.exe' '-xr!crosshair_tests.exe' '-xr!cfclip.exe' '-xr!ClipForgeFixture.exe' '-xr!ClipForge-Fixed.exe' '-xr!Qt6Test.dll' '-xr!qoffscreen.dll' '-xr!*.pdb' "$root/dist/ClipForge-Windows-x64.zip" "$out/*" | Out-Null;if($LASTEXITCODE){throw 'ZIP failed (a full 7-Zip installation with ZIP support is required).'}}
Write-Host "Portable application: $out/ClipForge.exe"
$compiler='C:\Program Files (x86)\Inno Setup 6\ISCC.exe'
if((Test-Path $compiler) -and !$SkipZip){& $compiler "/DSourceDir=$out" "$root/packaging/ClipForge.iss";if($LASTEXITCODE){throw 'Installer compilation failed.'}}
