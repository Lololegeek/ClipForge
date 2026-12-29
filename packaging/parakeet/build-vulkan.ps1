# Builds ggml-vulkan.dll, the graphics card module of the automatic subtitles, into .deps/parakeet.
# whisper.cpp only publishes processor builds for Windows. The module must come from the same tag as the binaries
# of scripts/bootstrap.ps1. Needs the Vulkan SDK (VULKAN_SDK), CMake, Ninja and Visual Studio.
param([int]$Jobs=[Math]::Max(1,[Environment]::ProcessorCount-2))
$ErrorActionPreference='Stop'
Set-Location (Resolve-Path "$PSScriptRoot/../..")
if(Test-Path .deps/parakeet/ggml-vulkan.dll){Write-Host 'ggml-vulkan.dll is ready.';exit 0}
if(!$env:VULKAN_SDK -or !(Test-Path "$env:VULKAN_SDK/Bin/glslc.exe")){throw 'Vulkan SDK not found (VULKAN_SDK).'}
$source='.deps/whisper.cpp-b5907'
if(!(Test-Path "$source/CMakeLists.txt")){
 curl.exe -L --fail --retry 3 https://github.com/ggml-org/whisper.cpp/archive/refs/tags/b5907.tar.gz -o .deps/whisper-source.tar.gz
 if($LASTEXITCODE){throw 'whisper.cpp source download failed.'}
 if((Get-FileHash .deps/whisper-source.tar.gz).Hash.ToLower() -ne '6896da37782405144d9c26160d51bac9eca265dfe6b15c744b25342aa46fd56b'){throw 'whisper.cpp source SHA256 mismatch.'}
 tar.exe -xf .deps/whisper-source.tar.gz -C .deps
 if($LASTEXITCODE){throw 'whisper.cpp source extraction failed.'}
}
$vs=& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -property installationPath
$build="$source/build"
$configure="cmake -S $source -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=ON -DGGML_BACKEND_DL=ON -DGGML_NATIVE=OFF -DGGML_CPU=OFF -DGGML_VULKAN=ON -DWHISPER_BUILD_TESTS=OFF -DWHISPER_BUILD_EXAMPLES=OFF"
cmd /c "call `"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul && $configure && cmake --build $build --target ggml-vulkan --parallel $Jobs"
if($LASTEXITCODE){throw 'ggml-vulkan build failed.'}
New-Item -ItemType Directory -Force .deps/parakeet | Out-Null
Copy-Item (Get-ChildItem $build -Filter ggml-vulkan.dll -Recurse | Select-Object -First 1).FullName .deps/parakeet -Force
Write-Host 'ggml-vulkan.dll built.'
