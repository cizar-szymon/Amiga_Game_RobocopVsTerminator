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

- 85 sekwencji nagranych na PC (`port/pc/build/rec.ps1`, kilka procesów równolegle, ok. 0,7× czasu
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
