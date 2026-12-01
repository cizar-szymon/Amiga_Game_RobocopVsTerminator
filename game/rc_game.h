/* game/rc_game.h – adresy i wzorce zależne od RoboCop vs Terminator (Europe, SHA-1 21348f50…).
 *
 * Wiedza o kodzie gry (bez bajtów ROM-u poza krótkimi wzorcami do sprawdzenia przed łatką).
 * Ustalenia: docs/PORTING.md („Ustalenia z ROM-u”). Wspólne dla PC i Amigi.
 */
#ifndef RC_GAME_H
#define RC_GAME_H

/* Czekanie na klatkę: jedna procedura $18A3E2 (woła ją ~65 miejsc):
     clr.b $FF0072 ; [pauza krokowa przy $FF008B] ; $18A438: tst.b $FF0072 ; beq.b $18A438 ; rts
   VBlank ($18A3C4) robi st.b $FF0072. Łatka: 8 B pętli → jsr HAL + nop. */
#define RC_WAIT_SITE   0x18A438UL
#define RC_WAIT_FLAG   0x00FF0072UL
#define RC_WAIT_PAT    { 0x4A, 0x39, 0x00, 0xFF, 0x00, 0x72, 0x67, 0xF8 }

/* Jedyny zapis stałej do A7 po starcie: $17B4E0 lea $FFF080,a7 (4FF9 00FFF080).
   Na Amidze stos gry musi być w Fast RAM (ramki wyjątków Exec w supervisor). */
#define RC_SP_SITE     0x17B4E0UL

/* Wektor resetu (PC z $4) = $21E; Urban Strike miał $200. Przy RESET gry skok tu. */
#define RC_RESET_PC    0x0000021EUL

/* Procedura VBlank (wektor $78) */
#define RC_VBLANK      0x0018A3C4UL

#endif
