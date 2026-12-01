/* clickgad – narzędzie testowe: klika lewym przyciskiem myszy środek gadżetu
 * o podanym GadgetID w oknie, którego tytuł zaczyna się od podanego tekstu.
 * Zdarzenia idą przez input.device (jak prawdziwa mysz), więc działa z GadTools.
 *   clickgad "<początek tytułu okna>" <GadgetID>
 * rc 0 = kliknięte, 5 = brak okna / gadżetu, 10 = błąd. Tylko do testów (AmiAgent). */
#include <exec/types.h>
#include <exec/io.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct IntuitionBase *IntuitionBase;

static void send_ev(struct IOStdReq *io, struct InputEvent *ie)
{
    io->io_Command = IND_WRITEEVENT;
    io->io_Data = ie;
    io->io_Length = sizeof *ie;
    DoIO((struct IORequest *)io);
}

int main(int argc, char **argv)
{
    if (argc < 3) { printf("clickgad \"title\" gadgetid\n"); return 10; }
    const char *title = argv[1];
    int id = atoi(argv[2]);
    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 39);
    if (!IntuitionBase) return 10;
    int x = -1, y = -1;
    struct Screen *scr = NULL;
    ULONG lock = LockIBase(0);
    for (struct Screen *s = IntuitionBase->FirstScreen; s && x < 0; s = s->NextScreen)
        for (struct Window *w = s->FirstWindow; w && x < 0; w = w->NextWindow) {
            if (!w->Title || strncmp((char *)w->Title, title, strlen(title))) continue;
            for (struct Gadget *g = w->FirstGadget; g; g = g->NextGadget)
                if (g->GadgetID == id && g->Width > 0 && g->Height > 0) {
                    x = w->LeftEdge + g->LeftEdge + g->Width / 2;   /* względem ekranu okna */
                    y = w->TopEdge + g->TopEdge + g->Height / 2;
                    scr = s;
                    break;
                }
        }
    UnlockIBase(lock);
    if (x < 0) { printf("not found\n"); CloseLibrary((struct Library *)IntuitionBase); return 5; }
    struct MsgPort *mp = CreateMsgPort();
    struct IOStdReq *io = mp ? (struct IOStdReq *)CreateIORequest(mp, sizeof *io) : NULL;
    int rc = 10;
    if (io && OpenDevice((STRPTR)"input.device", 0, (struct IORequest *)io, 0) == 0) {
        struct InputEvent ie;
        struct IEPointerPixel pp;
        memset(&ie, 0, sizeof ie);
        memset(&pp, 0, sizeof pp);
        pp.iepp_Screen = scr;
        pp.iepp_Position.X = x;
        pp.iepp_Position.Y = y;
        ie.ie_Class = IECLASS_NEWPOINTERPOS;
        ie.ie_SubClass = IESUBCLASS_PIXEL;
        ie.ie_EventAddress = &pp;
        send_ev(io, &ie);
        Delay(5);
        memset(&ie, 0, sizeof ie);
        ie.ie_Class = IECLASS_RAWMOUSE;
        ie.ie_Code = IECODE_LBUTTON;
        ie.ie_Qualifier = IEQUALIFIER_RELATIVEMOUSE;
        send_ev(io, &ie);
        Delay(5);
        ie.ie_Code = IECODE_LBUTTON | IECODE_UP_PREFIX;
        send_ev(io, &ie);
        CloseDevice((struct IORequest *)io);
        printf("clicked %d,%d\n", x, y);
        rc = 0;
    }
    if (io) DeleteIORequest((struct IORequest *)io);
    if (mp) DeleteMsgPort(mp);
    CloseLibrary((struct Library *)IntuitionBase);
    return rc;
}
