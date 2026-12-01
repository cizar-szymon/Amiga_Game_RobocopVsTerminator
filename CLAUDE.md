# RoboCop versus The Terminator na Amigę 68060 (kod 68000 z Mega Drive, sposób C)

@C:/Workprojects/AmigaGAMES/PORTING_PLAN.md
@C:/Workprojects/AmigaGAMES/AmiAgent/AMIAGENT.md

**Przed pierwszym krokiem przeczytaj w całości `C:\Workprojects\AmigaGAMES\MegaDrive_PORTING.md`**
(sprzęt Mega Drive, sposób C pod mmu.library, renderer VDP, dźwięk, sterowanie, F10, wydanie,
rozdział 0 „Szybki start”). To jest wiedza z pierwszego portu (Urban Strike), który działa i jest
wydany. Ten port **nie zaczyna od zera**: kopiuje działający kod Urban Strike i zmienia tylko to,
co zależy od gry.

Ogólne zasady, sprzęt, maszyny testowe, procedury i wydanie są w `PORTING_PLAN.md`. Ten plik opisuje
to, co dotyczy RoboCop vs Terminator. Gdy coś tutaj różni się od planu, obowiązuje ten plik, a różnicę
trzeba zapisać w `docs/PORTING.md` (sekcja „Decyzje”).

Nazwa wydania (do potwierdzenia przez użytkownika w fazie 0): **RoboCop vs Terminator**, szuflada
i ZIP `RoboCopVsTerminator` (WARP HUB: w nazwie ZIP-a i szuflady tylko litery, cyfry, `_`), klucz
WARP HUB `robocopvsterminator`, repo GitHub według wzoru `cizar-szymon/Amiga_Game_<Nazwa>`.

---

## Cel

- **RoboCop versus The Terminator (Virgin Games, 1993)** z Mega Drive na Amigę z kartą Warp:
  **68060**, RTG Warpa, kod gry 68000 wykonywany **natywnie** (sposób C, jak Urban Strike).
- Wersja ROM-u **europejska (PAL)**: gra jest napisana pod 50 Hz. Port udaje konsolę europejską
  PAL; na ekranie 60 Hz (HDMI Warpa) trzeba zdecydować z użytkownikiem: tempo PAL z powtarzaniem
  klatek albo 60 Hz (gra szybsza o 20 %, jeśli nie ma własnego przeliczania). W Urban Strike
  (USA/Europe) użytkownik wybrał AUTO: 50 Hz ekran → PAL, 60 Hz → NTSC – tu gra jest tylko PAL,
  więc **zapytać**.
- Cel wydajności: pełne tempo, każda klatka (Urban Strike: 60 kl./s na Warpie, 10–60 % wolnego CPU).

---

## ROM (odczytany 30.11.2026)

| Pole | Wartość |
|---|---|
| Plik | `RoboCop versus The Terminator (Europe).md` (zwykły BIN), w katalogu projektu – **przenieść do `private/rom/`** |
| Rozmiar | 2 097 152 B (2 MB), ROM `$000000–$1FFFFF`, RAM `$FF0000–$FFFFFF`, bez SRAM |
| Nagłówek | `SEGA MEGA DRIVE`, `(C)T-70 1993.AUG`, „ROBOCOP VERSUS THE TERMINATOR”, `GM T-70216-50` |
| Region | `E` (Europa), I/O `J` (pad 3-przyciskowy) |
| Suma w nagłówku | `0AD5`, zgodna z obliczoną |
| CRC32 | `85A93F8D` |
| MD5 | `9d54461f3b0ad92c24dabae0c877cfce` |
| SHA-1 | `21348f50ccb0031108ce3fb999026688e9bef4ed` |

Do zrobienia: porównać z DAT-em No-Intro, zapisać w `docs/PORTING.md`.
**ROM jest prywatny:** `private/rom/` (w `.gitignore`), nigdy w gicie, w `releases/` ani na publicznym
GitHubie. Pełna paczka z ROM-em tylko na prywatnym serwerze RP4 (WARP HUB z kłódką).

### Pierwsze obserwacje (przegląd bajtów 30.11.2026 – potwierdzić w Ghidrze)

- Wektory: SSP `$00FFF080` (nie 0 jak w Urban Strike), PC `$0000021E`.
- **VBlank (poziom 6) `$18A3C4`**: krótki – ustawia flagę w RAM (prawdopodobnie `$FF0072`), sprawdza
  bajt `$FF0089`, woła procedurę i wraca. **HBlank (poziom 4) `$18A3E0` = samo `RTE`** – przerwania
  w trakcie klatki nieużywane (jak w Urban Strike). Wektory 2–11 → `$190C2E…` (obsługa błędów),
  pozostałe → `$18A442/$18A444` (`RTE` / skok do obsługi błędów).
- Start `$21E`: standardowy kod startowy Segi (`tst.l $A10008`, `tst.w $A1000C`), **bez TMSS**.
- Odwołania abs.l: VDP dane 254, VDP sterowanie 178, **licznik HV `$C00008` – 1** (sprawdzić, czy to
  kod), PSG 1, **RAM Z80 329, żądanie magistrali Z80 `$A11100` 133**, reset Z80 5, YM `$A04000` 0,
  **pady `$A10003` 86** (gra czyta pad w wielu miejscach – może nie przez jedną procedurę),
  rejestr wersji `$A10001` 0 bezpośrednich (szukać przez rejestry adresowe).
- **Dźwięk: inny niż w grach EA.** W ROM-ie napisy „TALLARICO” i „VIRGIN” – muzyka Tommy'ego
  Tallarico, sterownik Virgin na Z80 (nieznany). Nie zakładać protokołu EA (`$1135A`, `fn 10`).

---

## Jak pracować – w skrócie

1. **Faza 0** (rozpoznanie) według `MegaDrive_PORTING.md` rozdział 7 i niżej. Narzędzia analizy ROM-u
   (`rom_header.py`, `rom_scan.py`, `scan_full.py`, `scan_absw.py`, skrypty Ghidry, `find_callers.py`)
   **skopiować z `UrbanStrike/tools/`** (są tylko w lokalnym repo Urban Strike, nie na publicznym
   GitHubie). Ghidra + `ghidra_sega_ldr` jak w `UrbanStrike/docs/ghidra-setup.md`.
2. **Faza 2 (PC)**: skopiować `UrbanStrike/md/` i `UrbanStrike/port/pc/` (Musashi + SDL2). ROM w Musashi
   pod oryginalnymi adresami, porównanie RAM i obrazu z MAME (`tools/mame_lua/`, `compare_ram.py`).
   Wzorzec do porównań i do nagrań dźwięku.
3. **Faza 3 (Amiga)**: skopiować `UrbanStrike/port/amiga/native/` (+ `launcher/`, `version.h`) i
   dopasować **tylko** rzeczy zależne od gry (lista w `MegaDrive_PORTING.md`, rozdział 0). Nie
   przepisywać mapowania MMU, obsługi bus error, rendererów, RTG/vsync, sterowania, F10 – działają.
4. **Faza 4–5**: optymalizacja według pomiarów, wydanie jak Urban Strike (`tools/make_release.sh`,
   `push_public.sh`, `public_exclude.txt`, WARP HUB, RP4).

Każdy krok kończyć sprawdzeniem i wpisem w `docs/PORTING.md`. Na Amigach: blokady (`lock.py`),
krótkie testy, przed startem `titles`/`Status` (nie zatrzymywać programu użytkownika).

---

## Faza 0 – rzeczy do ustalenia w tej grze

1. ROM do `private/rom/robocop.md` (`.gitignore`), SHA-1 jak wyżej.
2. Ghidra: wektory, start `$21E`, VBlank `$18A3C4`. Spisać: co robi VBlank (flaga `$FF0072`?),
   **pętle czekania na klatkę** (wzorzec `btst/tst` na fladze + `beq` – w Urban Strike `$FF0420`
   i `$FF12FA`; tu prawdopodobnie `$FF0072`), zapisy do A7, instrukcje uprzywilejowane, `MOVEP`,
   `TAS`, kod w RAM, pętle opóźniające.
3. **Licznik HV**: jedno odwołanie – kod czy dane? Jeśli gra czyta pozycję wiązki, renderer
   „cała klatka naraz” może nie wystarczyć.
4. **Tryby VDP w grze** (zrzut rejestrów z MAME / PC): H40/H32, V28/V30 (wersja PAL może mieć
   **V30 = 240 linii** – renderer Urban Strike ma tylko V28!), przewijanie co linię / co kolumnę,
   **okno (plan W)**, cień/podświetlenie, rozmiar planów. Czego brakuje w `md/vdp_render.c`,
   dopisać z kontrolą `US_CHECK_RENDER` (0 różnic z rendererem wzorcowym).
5. **Dźwięk Virgin/Tallarico**: znaleźć ładowanie sterownika Z80 do `$A00000`, sposób wysyłania
   komend z 68k (adres w RAM Z80, numery), czy Z80 czyta próbki z ROM-u przez bank (`$6000`).
   Wariant tani (nagrania + Paula) wymaga przechwycenia komend; wariant wierny (Z80 + YM2612 + PSG,
   jak w wersji PC Urban Strike) – zmierzyć koszt na 060. Decyzja użytkownika.
6. **Pady**: 86 odwołań do `$A10003` – zobaczyć, czy gra ma jedną procedurę odczytu. HAL i tak
   odpowiada na dostępy przez bus error (działa niezależnie od liczby miejsc).
7. Ekrany menu i sterowanie gry: ile przycisków (A/B/C, Start), menu opcji – co z nich zostawić
   (w Urban Strike usunięto ustawienie przycisków, bo ustawia je okno startowe portu).
8. Decyzje użytkownika (zapisać w `docs/PORTING.md`): nazwa wydania, PAL/NTSC na ekranie 60 Hz,
   dźwięk (tani/wierny), klawisze i joystick (wzór okna startowego Urban Strike), licencja (Urban
   Strike: GPL 2), co publiczne (dźwięki gry tylko za zgodą autora – zapytać).

**Wyjście z fazy 0:** decyzje zaakceptowane, lista kroków w `docs/PORTING.md`.

---

## Układ katalogów (jak Urban Strike)

```
RoboCop-VS-Terminator\
  CLAUDE.md, README.md, COPYING, .gitignore (private/, build/, __pycache__/), .gitattributes (releases/** -text)
  docs/PORTING.md, docs/release/amiga/    stan, decyzje, pomiary; teksty dla graczy PL/EN
  md/                                     kopia z Urban Strike (warstwa Mega Drive) + dopisane tryby VDP
  game/                                   wiedza o kodzie gry (bez bajtów ROM): adresy, łatki (rc_patches.h)
  port/pc/, port/amiga/native/, port/amiga/launcher/, port/amiga/version.h
  tools/                                  narzędzia z Urban Strike (make_release, find_rom_bytes, push_public…)
  private/                                rom/, ghidra/, nagrania, pełne ZIP-y – nigdy w gicie
  releases/amiga/                         wydanie (faza 5)
```

---

## Ryzyka (mierzyć, nie zgadywać)

- Nieznany sterownik dźwięku (Virgin) – największa niewiadoma wariantu taniego.
- Tryby VDP spoza Urban Strike (V30, okno, przewijanie co linię) – dopisać do renderera i porównać.
- Pętle czekania mogą być inne niż w EA – bez ich łatania gra zjada 100 % CPU (Urban Strike:
  78 % czasu w pętli czekania przed łatką).
- Prawo: żadnych bajtów ROM-u w repo publicznym ani w wydaniu (`tools/find_rom_bytes.py`,
  `tools/public_exclude.txt` – listingi i bajty kodu gry tylko w lokalnym `master`).
