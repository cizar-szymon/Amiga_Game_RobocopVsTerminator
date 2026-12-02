# Przejście do poziomu 2 na PC (tools/autopad/walk_l2.txt, 24500 klatek); "audio" = z dźwiękiem.
# Uruchamiać z katalogu port/pc:  powershell -File ..\..\tools\pc\l2.ps1 audio
param($a)
$env:Path="C:\msys64\ucrt64\bin;"+$env:Path
$env:US_SCRIPT_FILE='..\..\tools\autopad\walk_l2.txt'
if ($a -eq 'audio') { $env:US_AUDIO='1' }
.\build\robocop_pc.exe ..\..\private\rom\robocop.md 24500 > "build\l2_$a.log" 2>&1
