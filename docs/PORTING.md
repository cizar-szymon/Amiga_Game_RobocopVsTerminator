# RoboCop vs Terminator – port na Amigę 68060 (sposób C)

Dziennik portu: stan, decyzje, ustalenia z ROM-u, pomiary. Ogólny plan: `AmigaGAMES\PORTING_PLAN.md`,
wiedza o Mega Drive: `AmigaGAMES\MegaDrive_PORTING.md`, zasady projektu: `CLAUDE.md`.
Kod skopiowany z Urban Strike (`md/`, `port/pc/`, `port/amiga/native/`, `launcher/`) i dopasowany.

## Stan prac

| Krok | Stan |
|---|---|
| 0.1 ROM w `private/rom/robocop.md`, sumy, nagłówek | ✅ 1.12.2026 |
| 0.2 Mapa kodu: Ghidra headless zawiesiła się (23 s CPU w 40 min) – zamiast niej **pokrycie kodu z wersji PC** (`US_PCCOV`) + skan capstone (`tools/analysis/scan_cov.py`) | ✅ |
| 0.3 Wektory, start, VBlank, czekanie na klatkę | ✅ |
| 0.4 Skan: zapisy A7, uprzywilejowane, `MOVEP`/`TAS`, licznik HV | ✅ (niżej) |
| 0.5 Tryby VDP w grze | ✅ H40, V28, przewijanie całością, bez cienia, **okno (plan W) – dopisane do renderera** |
| 0.6 Dźwięk: **GEMS** (bufor komend w RAM-ie Z80) | ✅ protokół rozpoznany, nagrania z wersji PC |
| 0.7 Pady, przyciski | ✅ A = zmiana broni, B = strzał, C = skok (sprawdzone na PC) |
| 0.8 Decyzje użytkownika | ⏳ lista niżej („Do decyzji”) |
| 2 PC (Musashi + SDL2): gra od logo do poziomu 2, renderer 0 różnic, dźwięk (Z80 + Nuked-OPN2 + PSG) | ✅ |
| 3 Amiga natywnie: **WinUAE ✅, Amiga 1 ✅** (A1200 + Warp 1260 Extreme, 68060 100 MHz) | ✅ obraz (clutshot = render PC), klawiatura z okna startowego, pełne tempo, dźwięk Paula (485 komend GEMS, 0 nieznanych, 0 przerw) – **odsłuch użytkownika ⏳**, joystick ⏳ (brak przy Amidze) |
| 4 Optymalizacja | ✅ pełne tempo, render + wysłanie 12,7 → 9,9 ms na klatkę, wolne CPU w grze 13–22 → 31–39 % (z dźwiękiem 28–36 %) |
| 5 Wydanie 0.01 (lokalnie) | ✅ `releases/amiga/RoboCopVsTerminator-0.01.zip` (132 KB, bez ROM-u i nagrań, 0 bajtów ROM-u), `private/RoboCopVsTerminator-0.01-full.zip` (30 MB: + ROM + 71 nagrań); test: UnZip na Amidze 1, `Version` 0.01 obu programów, okno startowe, gra z poleceniem okna. **Bez wysyłki** (GitHub, WARP HUB, RP4 – po decyzjach) |
| 5 Wydanie 0.02 | ✅ poprawki `md/` z Contry (maska pióra 64, wypełnianie VRAM przez DMA), historia wydań PL/EN/DE; `releases/amiga/RoboCopVsTerminator-0.02.zip` (135 KB, 0 bajtów ROM-u), `private/RoboCopVsTerminator-0.02-full.zip` (30 MB); `check_release.py`: all the same in git; test: publiczny ZIP rozpakowany w `RAM:` Amigi 1, `Version` 0.02 obu programów, gra z AUTOSTART do poziomu 1 (4530 klatek, 0 fallbacków bus error), zamknięcie Ctrl-C. GitHub `main` (push na prośbę użytkownika przez koordynatora); RP4 robi koordynator |
| 5 Wydanie 0.03 | ✅ F10 przez wspólny WarpReport (w szufladzie gry, bit E), opisy F10 PL/EN i README, historia wydań PL/EN/DE; `releases/amiga/RoboCopVsTerminator-0.03.zip` (150 KB, 0 bajtów ROM-u), `private/RoboCopVsTerminator-0.03-full.zip` (30 MB); `check_release.py`: all the same in git; test Amiga 1: publiczny ZIP w `RAM:`, `Version` 0.03 obu programów, AUTOSTART do poziomu 1, F10 → okno WarpReport na Workbenchu → Ctrl-C (rc 5) → gra dalej, 0 fallbacków (0.03 nie trafiło na GitHub – od razu 0.04) |
| 5 Wydanie 0.04 | ✅ muzyka (indeks nagrań: pętle efektów w zestawie 2), powrót ekranu po WarpReport, Play zamyka program startowy, joystick 2-przyciskowy (2 układy, Spacja), `rc_in_game` na wszystkich poziomach; `RoboCopVsTerminator-0.04.zip` (152 KB, 0 bajtów ROM-u, 25 wpisów), pełny `private/RoboCopVsTerminator-0.04-full.zip` (30 MB, nowy `sounds/index.txt`); `check_release.py`: all the same in git; test WinUAE: UnZip w `RAM:`, `Version` 0.04 obu programów, okno startowe → Play → gra (intro), 0 fallbacków; GitHub `main` `064f29d` (258 plików, 0 bajtów ROM-u) |
| 5 Wydanie 0.05 | ✅ okno startowe: nazwy działań gry i klawisz / przycisk według trybu (test WinUAE, oglądane na Amidze 2 w `RoboCop-test`); `RoboCopVsTerminator-0.05.zip` (152 432 B, 0 bajtów ROM-u w 22 plikach), pełny `private/RoboCopVsTerminator-0.05-full.zip` (30 MB); `check_release.py`: 21 plików, all the same in git; GitHub `main` `183de66` (271 plików, 0 bajtów ROM-u; ZIP na raw.githubusercontent.com 200, md5 zgodne); RP4 ⏳ |
| 5 Wydanie 0.06 | ✅ lista sterowania okna startowego bez pustego wiersza (okno niższe), bez napisu broni Urban Strike (okno i gra); `RoboCopVsTerminator-0.06.zip` (151 494 B, 0 bajtów ROM-u w 22 plikach), pełny `private/RoboCopVsTerminator-0.06-full.zip` (30 241 953 B); `check_release.py`: 21 plików, all the same in git; GitHub `main` `c61dc92` (271 plików, 0 bajtów ROM-u; ZIP na raw.githubusercontent.com 200, md5 zgodne); RP4 ⏳ (koordynator) |
| 5 Wydanie 0.07 | ✅ wspólne poprawki portów MD (`is_md_io`, ekran o wysokości trybu RTG z czarnymi pasami, rejestry sterujące portów); `RoboCopVsTerminator-0.07.zip` (152 263 B, 0 bajtów ROM-u w 22 plikach), pełny `private/RoboCopVsTerminator-0.07-full.zip` (30 242 722 B); `check_release.py`: 21 plików, all the same in git; test paczki na Amidze pominięty (decyzja użytkownika 3.12.2026: „nie rób już testów, tylko wydanie”; ten sam kod testowany na Amidze 1 przed wydaniem); GitHub ⏳; RP4 ⏳ (koordynator) |

## ROM

| Pole | Wartość |
|---|---|
| Plik | `private/rom/robocop.md` (BIN, 2 097 152 B), nigdy w gicie |
| Nagłówek | `SEGA MEGA DRIVE`, `(C)T-70 1993.AUG`, `GM T-70216-50`, region `E`, I/O `J`, bez SRAM |
| Suma w nagłówku | `$0AD5` = obliczona; **gra jej nie sprawdza** (brak odwołań do `$18E`) – łatki w kopii ROM-u bez łatki sumy |
| CRC32 / SHA-1 | `85A93F8D` / `21348f50ccb0031108ce3fb999026688e9bef4ed` |
| No-Intro | do porównania (DAT od użytkownika) |

## Ustalenia z ROM-u

### Wektory i start
- SSP `$FFF080`, PC `$21E` (Urban Strike: `$200`). VBlank (poziom 6) `$18A3C4`, HBlank (poziom 4)
  `$18A3E0` = `RTE`, pozostałe autowektory `$18A442` = `RTE`, TRAP-y `$18A444` → `jmp $190C2E`.
- `$21E`: standardowy kod startowy Segi: `move a6,usp` (`$252`), rejestry VDP, Z80, `move #$2700,sr`,
  `jmp $17B4E0`. `$17B4E0`: **`lea $FFF080,a7`** (jedyny zapis stałej do A7 – łatka na stos w Fast RAM),
  `move #$2000,sr`, rejestry VDP: H40, V28, plan A `$C000`, okno `$D000`, plan B `$E000`, sprite'y `$FC00`.

### VBlank i czekanie na klatkę
- VBlank `$18A3C4` (26 B): `st.b $FF0072` (flaga klatki) i test pada przy `$FF0089`; **cała praca z VDP
  jest w pętli głównej**, nie w VBlanku.
- **Czekanie na klatkę: jedna procedura `$18A3E2`** (woła ją ok. 65 miejsc): `clr.b $FF0072`; przy
  `$FF008B ≠ 0` pętla pauzy na padzie; `$18A438: tst.b $FF0072 / beq` i `rts`. Łatka HAL: 8 B pętli →
  `jsr us_hal_waitflag_asm ; nop` (jedno miejsce, w Urban Strike 14). Migawka obrazu przy wejściu do
  czekania (klatka kompletna).

### Skan wykonanego kodu (pokrycie z 3 × 60 000 klatek na PC, 6046 instrukcji)
- Zapis stałej do A7: tylko `$17B4E0`. Pozostałe dotknięcia A7 to `addq/adda` (zdejmowanie argumentów).
- Uprzywilejowane: `move #$2000,sr` (start), `rte` (VBlank), `move sr,-(a7)` / `ori #$700,sr` /
  `move (a7)+,sr` w bibliotece dźwięku `$1CA8xx–$1CA9xx` (ok. 1 na klatkę, pułapka kilka µs).
- `MOVEP`, `TAS`, licznik HV `$C00008`, `STOP`, `TRAP`: brak.

### Tryby VDP (`US_VDPSTATS=1`, 30 000 klatek)
- R1 `$64`/`$74` (V28), R11 `$00` (przewijanie całą warstwą), R12 `$81` (H40, bez cienia), R16 `$01`
  (64×32), R17 `$00`, **R18 `$03` w grze (okno = linie 0–23, pasek LIFE), `$9C` w menu**.
- Okno dopisane do `md/vdp_render.c` (wzorcowy per piksel, szybki: linie okna komórkami, kolumny →
  droga wzorcowa). `US_CHECK_RENDER=1`: **0 różnic / 2,15 mld pikseli w 30 000 klatek**.

### Dźwięk: GEMS
- `$1CA90C` kopiuje sterownik Z80 `$1912F6–$192B7C` (6278 B) do `$A00000`, `$1CA952` reset Z80.
- Komendy 68k → Z80: **bufor kołowy 64 B pod Z80 `$1B40`, wskaźnik zapisu Z80 `$0036`**, każda komenda
  `FF <kod> <argumenty>`; 68k nie czyta wskaźnika odczytu Z80. Log: `US_SNDLOG=2` (PC), `tools/gems_parse.py`.
- Kody (6000 klatek): `0B` + 12 B = banki (instrumenty `$192B7C`, obwiednie `$193B27`, sekwencje
  `$193C17`, próbki `$1994E2`), `10 nn` start, `12 nn` stop, `16` stop wszystkiego, `0C`/`0D` pauza /
  wznowienie. Bank sekwencji ma **85 pozycji `$00–$54`**.
- Wariant tani (jak Urban Strike): nagrania każdej sekwencji na PC (`US_GEMSREC=katalog`: po 120 klatkach
  68k stoi, do bufora Z80 wpisywane `FF 16`, `FF 10 nn`, WAV do ciszy albo 240 s), konwersja
  `tools/snd_convert_rc.py` (muzyka stereo z pętlą z korelacji, efekty mono, 22 030 Hz). Na Amidze tykacz
  czyta bufor komend w RAM-ie Z80 (`snd_gems_poll`) i steruje mikserem Pauli – **bez łatania kodu gry**.

### Przyciski (PC, zrzuty po naciśnięciach)
- **A = zmiana broni** (ikony w prawym górnym rogu), **B = strzał**, **C = skok**, Start = start / pauza.

## Różnice względem Urban Strike (poprawki we wspólnym kodzie)

- **Rejestr wersji `$A10001`**: Urban Strike zwracał `$A0` jako „Europa/PAL”, ale `$A0` ma zgaszony bit
  6 (PAL) – to konsola zagraniczna NTSC. Urban Strike (USA, Europe) działał, RoboCop (tylko PAL) pokazywał
  ekran blokady regionu („THIS CARTRIDGE MAY ONLY BE USED…”, `bra *` w `$189E0A`). Teraz PAL = `$E0`,
  NTSC = `$A0`; status VDP ma bit 0 (PAL). **Do przeniesienia do Urban Strike / MegaDrive_PORTING.md.**
- Cykle na klatkę PAL na PC: 152 010 (było 153 409 = wartość NTSC z błędnym komentarzem).
- `main_native.c` Urban Strike zerował co tyknięcie `$FF10B4` (OPTIONS JOYSTICK) – w RoboCopie to inna
  zmienna, gra stała na logo Virgin. Usunięte; usunięte też zapisy kampanii/pilota `$FF10C0/$FF10A4`.
- Rozgrywka rozpoznawana po oknie VDP (R18 = `$03`), nie po pętli lotu.
- `SYSTEM=AUTO` = zawsze PAL (NTSC = blokada regionu); `SYSTEM=PAL60` = konsola PAL, VBlank 60 Hz z ekranu.
- **Poprawki `md/` z portu Contry (1.12.2026, koordynator WARP HUB, Contra `45d453c`, `abc7dd5`)**, przeniesione:
  - maska przezroczystości w `cell_row_msk()` i `ac_merge8()` z `v >> 6` (pióra 64–66 dla kolorów 17–19 na
    Amidze). Stara maska gubiła tylko pióro 64 (kolor 17), które było nakładane OR-em. PC z `US_LUT1719=1`
    (LUT jak na Amidze) i `US_CHECK_RENDER=1`, 9000 klatek `long.txt` (menu, odprawa, poziom 1): **0 różnic
    przed i po poprawce**, więc w tych scenach błąd nie był widoczny. Poprawka zostaje, bo jest zgodna ze wzorcem.
    Test powtórzony po poprawce porównania (wzorcowy oddaje sprite'y już na piórach 64–66, LUT tylko dla
    wartości < 64, jak w Urban Strike): nadal 0 różnic. Test nie był ślepy, bo we wzorcowym jest wtedy
    pióro 64 ok. 40,2 mln, 65 ok. 15,4 mln, 66 ok. 4,5 mln pikseli. Kolor 17 z planu A ani ze sprite'a
    nie leży w tych scenach na niezerowym pikselu.
  - wypełnianie VRAM przez DMA (R23 tryb 2) zostało dopisane (wcześniej się nie wykonywało). Licznik
    `md_dma_fills` na PC (wypisywany na końcu): **RoboCop nie używa tego wypełniania (0 w 12 000 klatkach)**.
    Zrzuty co 250 klatek z `US_NOFILL=1` i bez niego: 0 różnych z 48.

## Pomiary (Amiga 1: A1200 + Warp 1260 Extreme, 68060 100 MHz, AmigaOS 3.2.2.1)

Scena: `AUTOSTART AUTOPAD=perf.txt AUTOQUIT=4500` (Start poza grą, w grze marsz, strzały, skoki), 90 s,
ekran HDMI 59,9 Hz, gra PAL z taktu timer.device (bez vsync).

| Wersja | VBlanki gry | Klatek | Render | Blit | Wolne CPU w grze |
|---|---:|---:|---:|---:|---:|
| pierwsza (Urban Strike + okno) | 4444/4500 | 4306 | 10,4 ms (B 3,3, A 4,8, high 1,3, S 1,0) | 2,3 ms | 13–22 % |
| plan A: pełne komórki kopiowane bez maski (89 % komórek pełnych) | 4442/4500 | 4328 | 8,8 ms (A 3,5) | 2,3 ms | 24–30 % |
| + plan B nie kopiowany pod pełnymi komórkami A (odcinki raz na wiersz A) | 4443/4500 | 4329 | **8,5 ms** | 2,3 ms | **27–34 %** |
| to samo `NOBCOVER` (porównanie w tej samej kompilacji) | 4443/4500 | 4327 | 8,7 ms | 2,3 ms | 25–31 % |
| (nieudane) odcinki planu B liczone w każdej linii | | | 9,9 ms | | 20–27 % |
| + kopia klatki MOVE16 także bez vsync (okno = ekran w (0,0)) | 4442/4500 | 4330 | 8,5 ms | **1,4 ms** | **31–39 %** |
| `SYSTEM=PAL60` (vsync 60 Hz, MOVE16) – wersja pierwsza | 4431/4500 | **4500** | 10,2 ms | 1,4 ms | 2–10 % |

**Pomijanie klatek obrazu (`FRAMESKIP=AUTO`, domyślnie).** Render robi zadanie gry przy wejściu do czekania
na klatkę, więc na wolniejszym CPU spóźniałby samą grę (gra zeruje flagę `$FF0072` przed pętlą – VBlank
w trakcie pracy przepada). Gdy od wyjścia z poprzedniego czekania był już VBlank: bez renderu i bez czekania
(najwyżej 3 pod rząd). Pomiar Amiga 1, 3000 tyknięć, klatki logiki gry (`waitflag`):

| Wariant | Klatki logiki | Tempo gry |
|---|---:|---:|
| normalnie (frameskip pominął 12 klatek) | 2917 | 100 % |
| `BURN=12000` (symulacja wolniejszego CPU: +12 ms na klatkę), `FRAMESKIP=0` | 2636 | 90,4 % |
| `BURN=12000`, frameskip (193 pominięte) | 2822 | 96,7 % |

- Próbkowanie PC w grze: kod gry ok. 1,3 % próbek, obsługa bus error (ok. 150 dostępów VDP/pad na klatkę)
  ok. 12 %, reszta renderer i nasz kod. Bus error: 673 696 obsłużonych, 0 przez wolną drogę.
- Każda zmiana renderera sprawdzona na PC `US_CHECK_RENDER=1`: 0 różnic w 12 000 klatkach (dwa skrypty).
- WinUAE: tylko funkcjonalnie (render 3,6–8 ms nie jest miarodajny).

Dalsze możliwości (faza 4): plan B w VRAM karty
przewijany blitterem, sprite'y niskie (0,7 ms) i plany wysokie (1,1 ms).

## Dźwięk – nagrania (1.12.2026)

- 85 sekwencji nagranych na PC (`tools/pc/rec.ps1`, kilka procesów równolegle, ok. 0,7× czasu
  rzeczywistego), 71 niecichych → `private/sounds/amiga` (41 MB). Cisza: `$2C–$2E`, `$43–$45`, `$48–$4A`,
  `$4C–$4E`, `$50`, `$51` (sekwencje bez dźwięku w tym ustawieniu).
- Muzyka (zestaw 1): `$00–$09`; zapętlone też `$25`, `$26`, `$2F`, `$30`, `$41`. Muzyka jest mono (L−R ≈ 0)
  – zapis mono, połowa pamięci.
- Pętle: Nuked-OPN2, szum PSG i DAC nie powtarzają się co do próbki (korelacja 0,6–0,85), więc okres
  z głosowania kilku okien. Znalezione: `$00` 178 s, `$01` 62 s, `$05` 97 s, `$06` 64 s, `$07` 64 s,
  `$08` 142 s, `$2F` 200 s (4 × 50 s), efekty `$25/26/30/41` dokładnie (0,99). **Bez pętli (240 s
  w kółko): `$02`, `$09`.** Do odsłuchu: miejsca zawinięcia, głośność (szczyt miksu 8192 = obcinanie
  przy muzyce + efektach).
- Amiga 1: mikser 0,31 ms na tyknięcie, wolne CPU w grze 28–36 % (bez dźwięku 31–39 %).
- **Błąd w 0.03: szum zamiast muzyki, po śmierci brak muzyki** (zgłoszenie użytkownika 1.12.2026, Amiga 2,
  poziom 1; efekty dobre). Przyczyna: `snd_convert_rc.py` dawał zestaw 1 (muzyka) każdemu nagraniu dłuższemu
  niż 10 s albo zapętlonemu, więc zapętlone **efekty** `25` (głośne brzęczenie, RMS 106), `26`, `2F` (dźwięk
  awarii `$181EE8`), `30`, `41` (głośny szum, RMS ok. 98, płaskie widmo) były „muzyką”: ich start wyłączał
  utwór poziomu, a stop (`12 41`, `12 25` – gra wysyła `12 25` po każdej śmierci) zostawiał ciszę. W grze
  `25` i `2F` uruchamia kod tylko przy włączonych efektach (`$FFF1BF`), muzykę przy `$FFF1BE`; utwory
  poziomów są w tablicy ROM `$2892` (wpisy po `$38`, słowo `+$1A`, numer podpoziomu `$FF008C`): `$00`, `$01`,
  `$02`, `$05`–`$09` (+ `$2B`, `$4B`). Na PC (3 przejścia poziomu 1 i przebieg ze śmiercią do game over)
  muzyka `$00` startuje raz w menu i gra przez cały poziom i śmierci.
  Poprawka: zestaw 1 tylko dla `$00`–`$09` (`--music-ids`), pętle efektów zostają (zestaw 2 z pętlą);
  `private/sounds/amiga/index.txt` zmieniony w 5 wierszach (stary: `private/sounds/index-0.03.txt`),
  nagrania bez zmian. Test na Amidze 2 z opcją `SNDTEST=tyknięcie:kod:id,...` (komenda GEMS wstrzyknięta jak
  z gry; w logu utwór przed komendą i „bloków miksera / z muzyką / utwór na końcu”), `10 41` w 1500, `12 41`
  w 2000: **indeks 0.03** – w 2000 „utworem” jest `$41`, na końcu brak muzyki (bloki z muzyką 795 z 2638);
  **nowy** – `$00` gra cały czas, także przy `10 25` / `12 25`, na końcu `$00` (1402 z 2635), 0 fallbacków.
  Pełna paczka (RP4) musi dostać nowy `sounds/index.txt` (wydanie 0.04).
- **Muzyka na wszystkich poziomach (Amiga 1, 1.12.2026, po poprawce):** poziomy 0–16 po kolei (`AUTOPOKE`
  `$FF008C=n` w czasie odprawy, `AUTOSTART`, `AUTOPAD` – marsz, strzały, skoki, śmierci, `AUTOQUIT=6400`,
  opcja `SNDLOG`: co 25 tyknięć rozgrywki próbka „czy gra utwór”, starty GEMS). Wynik: poziomy 0–14 –
  utwór w 203–206 próbkach na ok. 205 (1 próbka na samym starcie poziomu), utwory zgodne z tablicą ROM i PC
  (0/1/5 `$00`, 2/3 `$01`, 4/6 `$02`, 7/11/13/14 `$09`, 8 `$07`, 9 `$06`, 10 `$08`, 12 `$05`); w OCP (6) szum
  `30` 4× i 6 śmierci bez utraty muzyki; 0 fallbacków. Poziomy 15 i 16 (sekretne) – tylko dżingiel
  `2B` / `4B` na starcie, potem cisza: **tak samo w oryginale** (PC z nagraniem WAV: po dżinglu poziom ciszy).
- **`rc_in_game()` rozpoznawało rozgrywkę tylko na poziomach 0, 1 i 13** (`$FFF0CC = 1`); na pozostałych
  port nie widział gry: zamiana A/C broni w misji nie działała, Esc jak poza grą, F10 „in game: no”,
  `AUTOSTART` pauzował grę Startem. Zrzuty RAM z PC (rozgrywka wszystkich poziomów, logo, tytuł, odprawa,
  STAGE CLEAR, game over): `$FFF0E0 ≠ 0` w rozgrywce każdego poziomu, 0 poza nią → `rc_in_game` = `$FFF0E0 ≠ 0`.

## Sterowanie joystickiem: bez 1 przycisku, trzecia akcja na Spacji (decyzja użytkownika 1.12.2026)

- Gra potrzebuje trzech akcji (strzał, skok, zmiana broni), więc joystick 1-przyciskowy usunięty z programu
  startowego. Lista: Klawiatura; „Joystick: 1 strzał, 2 broń, Spacja skok” (`JOY2A`); „Joystick: 1 strzał,
  2 skok, Spacja broń” (`JOY2B`); Pad CD32. Zapisane `CONTROL=JOY1` program startowy zamienia na `JOY2B`
  (gra nadal przyjmuje `JOY1` z Shella: Spacja = zmiana broni).
- Gra: w `JOY2A`/`JOY2B` Spacja w rozgrywce = C (skok) / A (zmiana broni), poza rozgrywką = Start; klawisze
  z listy (Z, X, A, Return, P) działają dalej.
- Test WinUAE: stare ustawienia `JOY1` → okno pokazuje „1 Fire, 2 Jump, Space Weapon”, po Play
  `CONTROL=JOY2B`; w grze Spacja przełącza broń (znacznik ikon); `CONTROL=JOY2A`: Spacja = skok.

## Trafienia przeciwników – porównanie z MAME (1.12.2026, zgłoszenie gracza „przeciwnicy nie zawsze reagują”)

- Punkty gry: ASCII, 7 cyfr pod `$FF008F` (log Amigi `[gra] punkty`).
- 8 losowych skryptów walki w poziomie 1 (marsz, strzały w rytmie 8–20 klatek, skoki, zawracanie), punkty
  w klatkach 2000 / 3000 / 4000 / 5400: MAME 0.289 (`play_script.lua`, zrzuty RAM), PC (`US_SCRIPT_FILE`),
  Amiga w WinUAE (`APVBL` – nowa opcja testowa: `AUTOPAD` liczony w VBlankach dostarczonych grze, czyli
  w klatkach gry jak na PC; log punktów w tych klatkach).

| Przebieg | MAME | PC | Amiga (WinUAE) |
|---|---|---|---|
| 0 | 750/750/850/1780 | 750/750/850/1780 | 750/750/850/1770 |
| 1 | 600/600/750/750 | to samo | to samo |
| 2 | 600/600/600/600 | to samo | to samo |
| 3 | 850/850/1050/1400 | 750/750/950/1300 | 850/850/1050/1400 |
| 4 | 850/850/850/1150 | to samo | to samo |
| 5 | 750/1050/1050/1150 | to samo | to samo |
| 6 | 850/970/1150/1150 | to samo | 850/960/1150/1150 |
| 7 | 750/850/950/950 | to samo | to samo |
| suma | 8930 | 8830 | 8920 |

  Trafienia działają jak w oryginale (różnice pojedynczych obiektów – rozjazd czasu, nie reguła).
  Statycznie: gra nie używa bitów kolizji / przepełnienia sprite'ów VDP (status czyta tylko w czekaniu na DMA,
  `$184F76`, bit 1); odwołania do licznika HV (`$12F1D4`, `$154BD5`) to dane, nie kod.
- Różnica znaleziona przy okazji: odczyt pada (`$A10003`) ma w porcie bit 7 = 1, MAME 0 (`$FFF1E4/5`:
  PC `B3/FF`, MAME `33/7F`). Gra testuje tylko bity 0–5 – bez wpływu (PC z `US_PADBIT7=0`: te same różnice).
  Zostawione jak jest.
- Możliwa przyczyna wrażenia gracza (niesprawdzona): klawisz / przycisk wciśnięty i puszczony w ciągu jednego
  tyknięcia (< 20 ms) nie dociera do gry (stan pada liczony raz na tyknięcie).

## Testy wyjścia i pamięci (Amiga 1, 1.12.2026)

- `Avail FLUSH` przed / po: wyjście normalne (`AUTOQUIT`) **0 B** różnicy Chip i Fast; zamknięcie Ctrl-C
  (AmiAgent `stop`) 4,2 KB mniej Fast RAM – to plik logu w RAM-dysku (`RAM:robocop_native.log`, domyślny
  log gry zostaje po wyjściu; ten przebieg był dłuższy, log większy), nie wyciek. `Status` po wyjściu:
  bez procesów gry.

## Klawisze w pauzie, Esc, F10 (Amiga 1, 1.12.2026)

- **Błąd z Urban Strike, widoczny dopiero tu:** bez vsync (gra PAL na ekranie 60 Hz) tykacz wołał
  `tick_frame` (odczyt IDCMP, nakładki) tylko po nowym VBlanku gry. W pauzie (P), przy pytaniu po Esc
  i w okienku F10 VBlanków nie ma → klawisze nieczytane, **z pauzy nie dało się wyjść**. Urban Strike
  na ekranie 60 Hz zawsze miał vsync (NTSC). Poprawka: w tych stanach `tick_frame` co tyknięcie.
  Do przeniesienia do Urban Strike (tryb `SYSTEM=PAL` bez vsync).
- Sprawdzone (`clutshot`): P – pauza i wznowienie, Esc w grze – okienko „QUIT THIS GAME? / ESC: YES, BACK
  TO THE START”, drugie Esc – RESET gry do logo, F10 – okienko zgłoszenia, Esc – zapis `user/bugNNN/`
  (txt, bmp, bin) bez wysyłania. Wysyłka na serwer gier nie testowana (przedrostek `RoboCop-0.01` –
  serwer musi znać grę, repo `Amiga_GameSerwer`, do decyzji).

## Zgłoszenia przez WarpReport (1.12.2026, MegaDrive_REPORT.md)

Decyzja użytkownika: porty z Mega Drive zgłaszają błędy wspólnym programem `WarpReport` w szufladzie gry.
Strona gry gotowa (`main_native.c`: `bug_ext_path`, `bug_external`, stan `BUG_EXT`):
- F10 robi pauzę (VBlanki gry stoją, `snd_paused` daje ciszę) i zapisuje `user/bugNNN/` (txt, bmp, bin).
- Jeśli jest `<katalog gry>WarpReport`, tykacz (osobny proces, domyślny kontekst MMU) wywołuje `WBenchToFront()`
  i `SystemTags` z czekaniem: `WarpReport GAME="RoboCop vs Terminator" VERSION=RoboCop-<v> FILE "<txt>" "<bmp>" "<bin>"`.
  Potem `ScreenToFront` ekranu gry (albo `WindowToFront`), `ActivateWindow`, wyrzucenie klawiszy z czasu
  zgłoszenia i koniec pauzy. Czas gry liczy się w tyknięciach, więc po powrocie nie ma skoku.
- Bez `WarpReport` zostaje dotychczasowe okienko zgłoszenia w grze.
- Test na Amidze 1 z zaślepką (`C:Wait` jako `WarpReport`, kończy się od razu z rc 20): pliki bug001 zapisane,
  linia polecenia w logu poprawna, gra po powrocie toczy się dalej, 0 fallbacków bus error. Pełny test po
  dostarczeniu WarpReport (argumenty ostateczne od koordynatora).
- Argumenty potwierdzone przez koordynatora (szablon `GAME/A,VERSION/A,KIND/K,FILE/K/M,LANG/K,SERVER/K,PUBSCREEN/K,EMAIL/K,TEXT/K,SEND/S`).
  `make_release.sh` kopiuje `../MegaDrive_common/WarpReport/build/WarpReport` do szuflady (w ZIP-ie z bitem E).
- **Do sprawdzenia:** Amiga 1 zawiesiła się po starcie `RoboCopNative` w `RAM:rctest` z prawdziwym WarpReport w szufladzie
  (1.12.2026 ok. 11:45, F10 jeszcze nienaciśnięte; AmiAgent zerwał połączenie, ping działał). Ta sama komenda bez
  WarpReport 15 min wcześniej działała. Przyczyna nieznana – sprawdzić po resecie Amigi 1. Test WarpReport na WinUAE.
  **Wyjaśnione (12:20):** Amiga 1 nie była zawieszona – ta gra działała dalej 35 min (106 908 tyknięć, 0 fallbacków,
  czyste wyjście Ctrl-C). Nie odpowiadał tylko AmiAgent przez sieć, najpewniej w czasie przełączania PC między sieciami.
- WinUAE (1.12.2026): F10 → pliki `user/bug001` zapisane, WarpReport uruchomiony z gry, **rc 10 bez okna**: WarpReport
  otwiera klasy ReAction w wersji 44, a w WinUAE `string.gadget` ma 41.16 (do poprawy w WarpReport, nie w grze).
  Gra po rc 10 wraca i działa dalej. Wysyłka bez okna (`EMAIL=… TEXT=TEST SEND`) działa: serwer odpowiedział
  `REPORTED 33` (zgłoszenie testowe do usunięcia). Okno z Esc i powrót z własnego ekranu gry – jeszcze do sprawdzenia.
- **Amiga 2 (A4000 + Warp 7060), 1.12.2026, nowy WarpReport (md5 2d48f68d…)**: F10 w rozgrywce → okno
  „RoboCop vs Terminator: report a bug” na Workbenchu (pliki bug001.txt, -screen.bmp, .bin), gra w pauzie; Ctrl-C
  zamyka okno (rc 5), gra wraca, jej okno jest aktywne i gra toczy się dalej; 0 fallbacków bus error. Wysyłka
  `TEXT="TEST RoboCop" SEND` z trzema plikami (bmp + bin = 212 KB): `REPORTED 36` (zgłoszenie testowe). Pamięć
  Fast po teście i usunięciu plików: −112 B względem stanu sprzed testu (Chip bez zmian). Okno gry na Workbenchu;
  powrót z własnego ekranu gry (pełny ekran) jeszcze nie sprawdzony.
- **Błąd w 0.03: po zgłoszeniu z pełnego ekranu gra nie wracała na wierzch** (zgłoszenie użytkownika, Amiga 2,
  1.12.2026; jego log: ekran CLUT, WarpReport rc 0). Zostawał Workbench, okno gry było aktywne, a gra grała dalej.
  Przyczyna: test `Flags & WBENCHSCREEN` w `bug_external`, a `CUSTOMSCREEN` = `0x000F` też ma bit `WBENCHSCREEN`
  (`0x0001`), więc zamiast `ScreenToFront` wykonywało się tylko `WindowToFront`. Poprawka: `(Flags & SCREENTYPE) !=
  WBENCHSCREEN`. Odtworzone w WinUAE z `CLUT` przy rc 5 (ścieżka powrotu nie zależy od rc). Po poprawce WinUAE
  i Amiga 2: F10 → okno na Workbenchu → Ctrl-C rc 5 → ekran gry z przodu i aktywny, 0 fallbacków.

## Program startowy: Play zamyka okno (decyzja użytkownika 1.12.2026, wszystkie porty Mega Drive)

- Play: zapis ustawień, szukanie ROM-u (brak → requester, okno zostaje), gra uruchamiana **asynchronicznie**
  (`SystemTags` z `SYS_Asynch TRUE`, osobne uchwyty `NIL:` na wejście i wyjście, stos 65 536), a program startowy
  zamyka okno i kończy się. Nieudany start (rc −1) → requester, okno zostaje. Odwraca to zachowanie z 30.11.2026
  (okno czekało w czasie gry z zajętym wskaźnikiem i kończyło się razem z grą).
- Do testu bez myszy: `tools/amiga/clickgad.c` (`clickgad "<początek tytułu>" <GadgetID>`, klik przez input.device;
  Play w programie startowym ma ID 42; od 2.12.2026, bez pola napisu broni: Play 41, Zapisz 42, Wyjdź 43, Domyślne 44).
- Test 1.12.2026 (start z Shella – WBRun na WinUAE wymaga parm.library, Amiga 2 go nie ma; start z ikony do sprawdzenia):
  WinUAE i Amiga 2: Play → okno startowe zamknięte, w `Status` tylko `RoboCopNative`, gra działa; po Ctrl-C gry
  0 procesów. `Avail FLUSH` przed/po (drugi przebieg): WinUAE Chip 0, Fast +1040 B; Amiga 2 Chip 0, Fast −1168 B
  (po usunięciu plików zgłoszenia; bufor logu w `RAM:`). Amiga 2 w tym samym przebiegu: F10 → WarpReport → Ctrl-C →
  ekran gry z przodu.

## Program startowy: nazwy działań i klawisze według trybu (decyzja użytkownika 2.12.2026, wszystkie porty Mega Drive)

- Lista sterowania pokazuje działania gry zamiast przycisków Segi: „Zmiana broni / Switch weapon” (A),
  „Strzal / Fire” (B), „Skok / Jump” (C), Start, Pauza (przypisanie A/B/C jak `input_joy` w grze). Okno nie ma DE.
- Pole obok działania zmienia się z trybem: Klawiatura – klawisze (domyślnie A, Z, X, Return, P, do zmiany);
  Joystick JOY2A – broń „Przycisk 2”, strzał „Przycisk 1”, skok „Spacja”; JOY2B – broń „Spacja”, strzał
  „Przycisk 1”, skok „Przycisk 2” (te trzy bez „Zmień”, Start i pauza dalej z klawiszy); Pad CD32 – kolory
  przycisków (domyślnie Zielony, Czerwony, Niebieski, Play, Żółty, do zmiany). Lampka Spacji przy joysticku
  świeci w wierszu skoku / broni.
- Kolumna pól przesunięta o 10 px (miejsce na „Switch weapon”), przycisk „Zmień” 84 px; okno nadal 400 px.
- Test WinUAE (A1200 OS 3.2, okno po angielsku): zrzuty czterech trybów – teksty mieszczą się, pola zgodne
  z grą. Wersji polskiej nie oglądano (teksty krótsze od angielskich).

## Program startowy: bez pustego dziesiątego wiersza (decyzja użytkownika 2.12.2026)

- Lista sterowania ma 9 wierszy (`NROWS` w `launcher.c`), kończy się na „Pauza / Pause”. Pusty wiersz zmiany
  broni z Urban Strike usunięty; okno niższe o jeden wiersz (WinUAE, czcionka Workbencha: ok. 397 px zamiast
  ok. 414 px), bez dziury, mieści się na 640×480. `P.keys[9]` / `KEY_NEXTWEAPON` dalej w `RoboCop.prefs`
  i w poleceniu gry (bez zmian w grze). Bez nowego numeru wersji.
- Test WinUAE (A1200 OS 3.2, okno po angielsku): zrzuty czterech trybów (Klawiatura, JOY2A, JOY2B, Pad CD32,
  tryb z `RoboCop.prefs`) – 9 wierszy, pola jak w 0.05, lampki tylko przy 9 wierszach.
- Pole „napis broni” (checkbox bez napisu obok „Domyślne”) zostaje, zawsze wyłączone. Uwaga: „Domyślne”
  ustawia `P.hud = 1` (z Urban Strike), a gra z `WEAPONHUD=1` przy joysticku w rozgrywce rysuje w rogu napisy
  Urban Strike „FIRE1: GUN / HYDRA / HELLFIRE” (`weapon_hud` w `main_native.c`). Do decyzji użytkownika.

## Bez napisu broni Urban Strike (decyzja użytkownika 2.12.2026: „B + C”)

- Okno startowe: pole napisu broni usunięte (gadżet, `P.hud`, `G_HUD`). `WEAPONHUD` nie jest już zapisywane
  w `RoboCop.prefs` ani wysyłane do gry; stare `WEAPONHUD=` w ustawieniach gracza pomijane bez błędu.
  W wierszu pod „Port” zostaje sam przycisk „Domyślne” (po prawej).
- Gra: `weapon_hud`, `hud_text`, czcionka 3×4 i nazwy GUN / HYDRA / HELLFIRE usunięte z `main_native.c`;
  `WEAPONHUD=` w poleceniu przyjmowane i pomijane (także `WEAPONHUD=1` podane ręcznie).
- Test WinUAE (A1200 OS 3.2): okno startowe w 4 trybach z `RoboCop.prefs` zawierającym `WEAPONHUD=1` – bez pola,
  bez dziury, 9 wierszy; Zapisz (`clickgad` 42) zapisuje plik bez `WEAPONHUD`. Gra `CONTROL=JOY2B WEAPONHUD=1
  AUTOSTART`, `clutshot` w rozgrywce poziomu 1: program 0.05 rysuje „FIRE1: GUN” w prawym górnym rogu, nowy
  nic (ten sam kadr bez napisu). Bez nowego numeru wersji.

## Wspólne poprawki portów Mega Drive z BattleTech / SoR2 (3.12.2026, `MegaDrive_PORTING.md` rozdz. 8)

| Punkt | Dotyczy RoboCopa? | Co zrobione |
|---|---|---|
| 1. `is_md_io()` maskował adres do 24 bitów | tak (ten sam `bus_fast.c`) | pierwsza linia: górny bajt tylko `$00` / `$FF` (BattleTech `9a8a0cb`) |
| 2. Ekran RTG niższy niż tryb | tak (ekran 320×224, tryb z `p96BestModeIDTags`) | wysokość ekranu z `DTAG_DIMS` (gdy 225–256 linii), obraz na środku, pasy piórem 255 (czarne) w `blit_move16` i `WriteChunkyPixels`; log `[ekran] … ekran 320xH, obraz od linii y0` (BattleTech `c8d245e`). Ekran gry zawsze 320 szerokości, inne tryby VDP rysuje renderer w tym samym buforze |
| 3. Rejestry sterujące portów `$A10008–$A1000D` | tak (kod startowy Segi `$21E: tst.l $A10008 / tst.w $A1000C`) | `$A10009/B/D` = ostatni zapis (po włączeniu 0), `$A10008/A/C` = 0 (BattleTech `d5c9c5d`, w `md/md.c`, wspólne dla PC i Amigi) |
| 4. `lines_slow` bez `md_render_pk_forget` | nie | RoboCop nie ma `vdp_lines.inc` ani zachowanego tła (renderer `vdp_render.c` z Urban Strike) |
| 5. Częstotliwość w nagłówku WAV | nie | gra tylko PAL (Europe); nagrania z zegarem PAL (Z80 3 546 893 Hz, próbka YM co 67,2 cyklu Z80 = 52 781 Hz) – nagłówek 52 781 Hz jest dobry |

- Punkt 3 – porównanie z MAME 0.289 (`megadriv`, `dump_state.lua`, bez wejść), RAM 68k w klatkach 100 / 300 / 600 /
  1200 / 2400: przed i po poprawce wszystkie różnice z MAME tylko w obszarze stosu `$FFF03D–$FFF077` (adresy powrotu /
  SR zapisane w chwili przerwania, zależne od taktowania) i jeden bajt `$FFF1E4` (ten sam przed i po). Zmienne gry
  (życia, opcje, stan) takie jak w MAME, więc ustawienia domyślne RoboCopa nie zależą od tej ścieżki.
- PC `US_CHECK_RENDER=1 US_LUT1719=1`: `long.txt` 9000 klatek i `walk_l2.txt` 12 000 klatek – **0 różnic**
  (1,5 mld pikseli). Testu na nieczyszczoną pamięć (`US_PLANE_ZERO`) RoboCop nie ma.
- Punkt 5 – nagrywarka (`US_GEMSREC`, uwaga z SoR2: tam do klatki dochodziły cykle sterownika gry): RoboCop w czasie
  nagrania nie wykonuje kodu 68k (komendy wprost do bufora Z80), klatka = `g_cycles_per_frame`. Wszystkie 85 nagrań
  w `private/sounds/raw`: **1055,62 próbki na klatkę** (PAL 52 781 / 50 = 1055,6), nagłówek 52 781 Hz – bez błędu,
  nagrań nie trzeba przegrywać.
- Amiga 1 (A1200 + Warp 1260, 3.12.2026), program testowy w `RAM:`, ROM i nagrania z `Work:Games/RoboCopVsTerminator`,
  `CLUT AUTOSTART`, klawiatura: tryb RTG „csgfx:320x240 8bit” → log `ekran 320x240, obraz od linii 8`; `clutshot`
  320×240: pasy 8 linii u góry i u dołu czarne (tylko kolor 0,0,0) na logo, w rozgrywce poziomu 1, w okienku Esc
  i po Esc (ekran startowy z prawami); bus error 575 809, fallback 0, zamian buforów 32 / 0 nieudanych; Esc → okienko
  „QUIT THIS GAME?” → Esc → początek gry; koniec Ctrl-C, w `Status` brak procesu. `Avail FLUSH` przed / po (pliki
  testowe usunięte): Chip 0, Fast 0 B różnicy.
- Commit `8559832` (kod, lokalnie, bez wydania).

## Pułapki tego portu

- **`shot` AmiAgenta na ekranie gry (8 bit, 320×224) pokazuje nie tylko złe kolory, ale też inną
  zawartość** (pasek LIFE nad tytułem, logo niżej). Klatka wysłana na ekran (`VDPDUMP` + `g_indexed`)
  i `clutshot` (`Diablo/tools/amiga/bin/clutshot`) są poprawne i równe PC. Oceniać obraz `clutshot`.
- Narzędzia diagnozy obrazu: `VDPDUMP=plik` (Amiga) / `US_VDPDUMP` (PC) – stan VDP przy wyjściu;
  `RoboCopNative <rom> vdptest <stan> <wyjście>` (Amiga) i `US_VDPLOAD=stan` (PC) – ten sam render na
  obu maszynach (0 różnic); dziennik R18 `[r18]` w obu logach.
- **Gra przyjmuje Start tylko bez innych przycisków** (odprawa poziomu 2: Start przy trzymanym kierunku
  albo B nie działa – na PC i na Amidze). Nie błąd portu; `AUTOSTART` puszcza wtedy przyciski skryptu.
- **Rozgrywka rozpoznawana po zmiennych gry `$FFF0CC` = `$FFF0E0` = 1** (oba poziomy, także w pauzie
  gry; 0 na logo, tytule, odprawach, „STAGE CLEAR”). Okno VDP się nie nadaje: na odprawie poziomu 2
  R18 zostaje `$03`, a na poziomie 2 pasek LIFE nie jest w oknie (okno = sam kafelek `$E418`).
  Znalezione porównaniem zrzutów RAM z PC (`US_DUMP_FRAMES`, `tools/analysis/find_state_byte.py`)
  i sprawdzone co 1000 klatek w 30 000. Od tego zależy: joystick poza grą = Start, `AUTOSTART`,
  Esc (w grze RESET, poza grą wyjście).
- Test wytrzymałościowy 15 min (Amiga 1, `AUTOSTART` + skrypt marszu, dźwięk): 44 916 / 45 000 VBlanków,
  6 mln dostępów bus error bez wolnej drogi, 1349 komend GEMS (0 nieznanych), 0 przerw Pauli,
  normalne wyjście. (W tym przebiegu stare rozpoznanie gry po oknie pauzowało grę co 5 s na poziomie 2.)
- Skrypt wejść z sztywnymi czasami nie przenosi się z PC na Amigę (start trwa inaczej): do pomiarów
  `AUTOSTART` (Start tylko poza rozgrywką) + `AUTOPAD` bez Startów.

## Do decyzji użytkownika

1. Nazwa wydania: **RoboCop vs Terminator**, szuflada i ZIP `RoboCopVsTerminator`, program `RoboCop`
   (okno startowe) i `RoboCopNative` (gra), klucz WARP HUB `robocopvsterminator` – do potwierdzenia.
2. Ekran 60 Hz: domyślnie **PAL 50 Hz** (tempo oryginału, co 5. klatka powtórzona) albo `SYSTEM=PAL60`
   (płynnie, gra o 20 % szybsza, na Amidze 1 mało zapasu CPU).
3. Dźwięk: nagrania (wariant tani, jak Urban Strike). **Publicznie bez nagrań** (muzyka Tommy'ego
   Tallarico, Virgin) – tylko w pełnej paczce na RP4, dopóki nie zdecydujesz inaczej.
4. Sterowanie: klawisze według standardu (Z strzał, X skok, A broń, Return Start, P pauza), joystick
   „1 strzał + 2 skok” / „1 strzał + 2 broń” – do sprawdzenia joystickiem.
5. Licencja: GPL 2 jak Urban Strike (plik `COPYING`).

## Decyzje

- D0 (1.12.2026, użytkownik): testy na Amidze **najpierw w WinUAE**, prawdziwe Amigi dopiero potem.
- D1 (1.12.2026, użytkownik): praca nocna do fazy 5. Przyjęte przez Claude: lokalne commity jako punkty
  kontrolne, bez wysyłania na GitHub i RP4 (publikacja tylko na prośbę – PORTING_PLAN).
- Wyniki eksportu z bajtami ROM-u tylko w `private/analysis/`.
