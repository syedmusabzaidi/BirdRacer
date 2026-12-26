@echo off
setlocal
pushd "%~dp0" || exit /b 1

where cmake >nul 2>&1
if errorlevel 1 (
    echo CMake 3.24 or newer is required. Install it and add it to PATH.
    goto failed
)

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF
if errorlevel 1 goto failed

cmake --build build --config Release --target BirdRacerV2 --parallel
if errorlevel 1 goto failed

cmake --install build --config Release --prefix "%CD%\dist" --component BirdRacerV2Runtime
if errorlevel 1 goto failed
if not exist "dist\BirdRacerV2.exe" goto failed

echo Built "%CD%\dist\BirdRacerV2.exe"
popd
exit /b 0

:failed
echo Build failed. Check the first error above.
popd
exit /b 1
