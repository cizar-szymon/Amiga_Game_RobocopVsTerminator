# Nagrania sekwencji GEMS na PC (US_GEMSREC) do private/sounds/raw, potem tools/snd_convert_rc.py.
# Zakres id szesnastkowo, np. 00-1B; kilka procesów równolegle. Uruchamiać z katalogu port/pc:
#   powershell -File ..\..\tools\pc\rec.ps1 00-1B
param($ids)
$env:Path="C:\msys64\ucrt64\bin;"+$env:Path
$env:US_AUDIO='1'; $env:US_GEMSREC='..\..\private\sounds\raw'; $env:US_GEMSREC_IDS=$ids; $env:US_GEMSREC_MAX='240'
.\build\robocop_pc.exe ..\..\private\rom\robocop.md 200 > "build\rec_$ids.log" 2>&1
