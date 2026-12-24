// kernel.c -- the start of the program: sets up the machine, loads the modules for the other processor, and runs the opening and
// the game by turns
//
// They are two programs in one: each says with SetExecModule which one follows, and common is the memory that both use to hand
// things over. The rest of the file is older. Nobody calls InitKanjiFont, KanjiSize, KanjiLocale, KanjiFlush, PadRead or
// init_config_system in this release.

#include "common.h"

enum { SCE_GP_PATH1, SCE_GP_PATH2, SCE_GP_PATH3 };

// a timer register and the constants for the screen, with the names of Sony's manuals and headers
#define T1_MODE  ((volatile u_int *) 0x10000810)

#define SCE_GS_INTERLACE      1
#define SCE_GS_PAL            3
#define SCE_GS_FRAME          1
#define SCE_GS_PSMCT32        0
#define SCE_GS_PSMZ24         49
#define SCE_GS_DEPTH_GREATER  3
#define SCE_GS_CLEAR          1
#define SCE_GS_SET_RGBAQ(r, g, b, a, q) \
    ((u_long) (r) | (u_long) (g) << 8 | (u_long) (b) << 16 | (u_long) (a) << 24 | (u_long) (q) << 32)
#define scePadStateFindCTP1   2
#define scePadStateStable     6

static int ProgramID = 1;
int disp_frame = 0;
unsigned char scepad[8][32];
long kernel_alignment_padding[8];
u_long128 pad_dma_buf[2][16];
static sceGsDBuff db;
int common[16384];

/*
================
InitCommonData

Clears the memory that the programs share
================
*/
void InitCommonData(void)
{
    unsigned int i;
    unsigned char *cleanp;
    unsigned int cleanSize;

    cleanp = (unsigned char *) common;

    cleanSize = sizeof(common);
    for (i = 0; i < cleanSize; i++) {
        cleanp[i] = 0;
    }
}

/*
================
MAGSYS_GetCommonBuf
================
*/
int *MAGSYS_GetCommonBuf(void)
{
    return common;
}

/*
================
init_config_system

Resets the vector units, the path to the screen and the DMA
================
*/
void init_config_system(void)
{
    sceDevVif0Reset();
    sceDevVu0Reset();
    sceGsResetPath();

    sceDmaReset(1);
}

/*
================
SetExecModule

Says which program main runs next: 1 is the opening, 2 the game
================
*/
void SetExecModule(int ProgID)
{
    ProgramID = ProgID;
}

/*
================
PadRead

Reads both pads and returns their buttons, pressed ones as 1. Those of the second pad are in both halves
================
*/
unsigned int PadRead(void)
{
    static char str[128];
    unsigned int button;
    unsigned int tmp;
    int i;
    int state;

    for (i = 0; i < 2; i++) {
        scePadRead(i, 0, scepad[i]);
    }
    button = 0;
    state = scePadGetState(0, 0);

    scePadStateIntToStr(state, str);

    if (state == scePadStateFindCTP1 || (state == scePadStateStable && scepad[0][0] == 0)) {
        tmp = scepad[0][3] | (scepad[0][2] << 8);
        tmp ^= 0xFFFF;
        button |= tmp;
    }
    state = scePadGetState(1, 0);
    if (state == scePadStateFindCTP1 || (state == scePadStateStable && scepad[1][0] == 0)) {
        tmp = scepad[1][3] | (scepad[1][2] << 8);
        tmp ^= 0xFFFF;
        button |= tmp << 16;    // NOTE: and once more below, where the first pad's buttons are
        button |= tmp;
    }

    return button;
}

/*
================
main

Never returns. A module that is missing ends the program
================
*/
int main(void)
{
    void *p;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    void *p2;    // unused as well
    char tmp[128];    // unused as well
    int club;    // unused as well
    int attr;    // unused as well
    int prevDist_rest;    // unused as well
    int i;
    int j;
    int res;    // unused as well
    float pre_dist;    // unused as well
    float ball;    // unused as well

    MEM_Init();

    sceSifInitRpc(0);

    // starts the other processor again, with the modules on the disc
    sceCdInit(0);
    sceCdMmode(1);

    while (!sceSifRebootIop("cdrom0:\\IOP\\IOPRP243.IMG;1")) {
    }
    while (!sceSifSyncIop()) {
    }
    sceSifInitRpc(0);

    sceCdInit(0);
    sceCdMmode(1);
    sceFsReset();

    sceCdDiskReady(0);

    if (MAGSYS_LoadIrx("sio2man.irx") < 0) {
        printf("Can't load module sio2man\n");
        exit(0);
    }
    if (MAGSYS_LoadIrx("padman.irx") < 0) {
        printf("Can't load module padman\n");
        exit(0);
    }
    if (MAGSYS_LoadIrx("mcman.irx") < 0) {
        printf("Can't load module padman\n");    // BUG: the wrong name, here and for mcserv
        exit(0);
    }
    if (MAGSYS_LoadIrx("mcserv.irx") < 0) {
        printf("Can't load module padman\n");
        exit(0);
    }

    InitCommonData();

    *T1_MODE = 0x83;    // counts the lines of the picture

    sceDmaReset(1);
    sceGsResetPath();
    sceGsResetGraph(0, SCE_GS_INTERLACE, SCE_GS_PAL, SCE_GS_FRAME);
    sceGsSetDefDBuff(&db, SCE_GS_PSMCT32, 640, 256, SCE_GS_DEPTH_GREATER, SCE_GS_PSMZ24, SCE_GS_CLEAR);

    // both buffers are cleared to black. 0x3F800000 is 1.0f
    *(u_long *) &db.clear0.rgbaq = SCE_GS_SET_RGBAQ(0, 0, 0, 0x80, 0x3F800000);

    *(u_long *) &db.clear1.rgbaq = SCE_GS_SET_RGBAQ(0, 0, 0, 0x80, 0x3F800000);

    FlushCache(0);
    for (i = 0; i < 15; i++) {
        sceGsSyncV(0);
    }
    sceGsSwapDBuff(&db, 0);
    sceGsSyncPath(0, 0);

    sceGsSwapDBuff(&db, 1);
    sceGsSyncPath(0, 0);
    sceGsSyncV(0);

    MAGSYS_InitFileSystem();
    sceSifInitRpc(0);
    sceSifInitIopHeap();

    Sound_LoadModule();
    Sound_Init();

    while (scePadInit(0) != 1) {
    }

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 10; j++) {
            if (scePadPortOpen(i, 0, pad_dma_buf[i]) == 1) {
                break;
            }
        }
        if (j == 10) {
            printf("pad init failed(%d)\n", i);
        } else {
            printf("pad init succeed(%d)\n", i);
        }
    }

    while (1) {
        switch (ProgramID) {
        case 0:    // the Japanese release calls bootprog here, and resultmain for 3
            break;
        case 1:
            openingmain();
            break;
        case 2:
            playmain();
            break;
        case 3:
            break;
        }
    }
}

/*
================
InitKanjiFont

This and the next four do nothing. It has no return statement either; plyr.c still calls KanjiFntPrint
================
*/
short InitKanjiFont(short dbp)
{
}

/*
================
KanjiFntPrint
================
*/
void KanjiFntPrint(char *format, ...)
{
}

/*
================
KanjiSize
================
*/
void KanjiSize(int width, int height, int array)
{
}

/*
================
KanjiLocale
================
*/
void KanjiLocale(int x, int y)
{
}

/*
================
KanjiFlush
================
*/
void KanjiFlush(void)
{
}
