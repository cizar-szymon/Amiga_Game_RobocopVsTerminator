# Pokrycie kodu gry na PC: przejście tools/autopad/walk<s>.txt, 60000 klatek, lista wykonanych
# adresów (US_PCCOV) i zrzut co 1000 klatek. Uruchamiać z katalogu port/pc:
#   powershell -File ..\..\tools\pc\cov.ps1 1
param($s)
$env:Path="C:\msys64\ucrt64\bin;"+$env:Path
$env:US_SCRIPT_FILE="..\..\tools\autopad\walk$s.txt"; $env:US_PCCOV="build\pccov$s.txt"; $env:US_SHOT_EVERY='1000'
.\build\robocop_pc.exe ..\..\private\rom\robocop.md 60000 > "build\cov$s.log" 2>&1
