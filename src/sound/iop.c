// iop.c -- calls the sound drivers on the IOP, and loads modules and data there

#include "common.h"

static int sound_DriverRequest[] = { 0x12346, 0x12345, 0x12347 };    // RPC numbers by device
static int sound_rpc_buff2_idx = 0;
static int sound_rpc_lock[SOUND_DEVICE_NUM];
static sceSifClientData sound_ClientData[SOUND_DEVICE_NUM];
static u_int sound_rpc_buff[64];
static u_int sound_rpc_name[64];
static int sound_rpc_buff2[4][256];    // only a quarter of each is used: it is filled with 256 bytes

/*
================
sound_InitDevice

Connects to a driver, and waits until it is there
================
*/
void sound_InitDevice(int device)
{
    int i;

    sceSifInitRpc(0);

    do {
        if (sceSifBindRpc(&sound_ClientData[device], sound_DriverRequest[device], 0)) {
            printf("sound_iop > !!!  Error  !!! bind -device no-[%d]\n", device);
            exit(-1);
        }
        for (i = 0; i < 10000; i++) {
            continue;    // guess: the line records show a statement here that left no code, but not which one
        }
    } while (!sound_ClientData[device].serve);

    sound_rpc_lock[device] = 0;
}

/*
================
sound_Rpc

Sends a command to a driver: see sound.c. Returns the driver's answer if the command has 0x8000, and -1 if the device is
locked. Four buffers take turns for the data, so the caller may change its own at once
================
*/
int sound_Rpc(int device, int command, int data)
{
    int rsize;
    int mode;
    int res;
    int idx;

    if (sound_rpc_lock[device]) {
        return -1;
    }

    if (command & 0x8000) {
        rsize = 256;
    } else {
        rsize = 0;
    }
    mode = 0;
    if (command & 0x1000) {
        idx = sound_rpc_buff2_idx;
        sound_rpc_buff2_idx = (sound_rpc_buff2_idx + 1) & 3;
        memcpy(sound_rpc_buff2[idx], (void *) data, 256);
        res = sceSifCallRpc(&sound_ClientData[device], command, mode, sound_rpc_buff2[idx], 256,
                            sound_rpc_buff, rsize, NULL, NULL);
    } else {
        sound_rpc_buff[0] = data;
        res = sceSifCallRpc(&sound_ClientData[device], command, mode, sound_rpc_buff, 16,
                            sound_rpc_buff, rsize, NULL, NULL);
    }

    if (res < 0) {
        printf("sceSifCallRpc failed(%d).\n", res);
    }
    return sound_rpc_buff[0];
}

/*
================
sound_LockRpc

With a status other than 0, sound_Rpc does nothing for the device
================
*/
void sound_LockRpc(int device, int status)
{
    sound_rpc_lock[device] = status;
}

/*
================
MAGSYS_LoadIrxHost

Loads a module from the developers' computer, from a folder of another project (tennis). Nobody calls it in this release
================
*/
int MAGSYS_LoadIrxHost(char *fname)
{
    char tmp_fname[128];

    strcpy(tmp_fname, "host0:/home/tennis/cdimage/test/inoue/");
    strcat(tmp_fname, fname);

    return sceSifLoadModule(tmp_fname, 0, NULL);
}

/*
================
Sound_LoadModule

Loads the sound library and the drivers. A module that is missing ends the program
================
*/
void Sound_LoadModule(void)
{
    if (Cdrom_LoadIrx("libsd.irx", 0, NULL) < 0) {
        printf("sound_iop > !!!  ERROR !!! --- Loading libsd.irx failed ---\n");
        exit(0);
    }
    if (Cdrom_LoadIrx("sdrdrv.irx", 0, NULL) < 0) {
        printf("sound_iop > !!!  ERROR !!! --- Loading sdrdrv.irx failed ---\n");
        exit(0);
    }
    if (Cdrom_LoadIrx("modmidi.irx", 0, NULL) < 0) {
        printf("sound_iop > !!!  ERROR !!! --- Loading modmidi.irx failed ---\n");
        exit(0);
    }
    if (Cdrom_LoadIrx("modhsyn.irx", 0, NULL) < 0) {
        printf("sound_iop > !!!  ERROR !!! --- Loading modhsyn.irx failed ---\n");
        exit(0);
    }
    if (Cdrom_LoadIrx("modmsin.irx", 0, NULL) < 0) {
        printf("sound_iop > !!!  ERROR !!! --- Loading modmsin.irx failed ---\n");
        exit(0);
    }

    if (Cdrom_LoadIrx("csl.irx", 0, NULL) < 0) {
        printf("sound_iop > !!!  ERROR !!! --- Loading csl.irx failed ---\n");
        exit(0);
    }
    if (Cdrom_LoadIrx("stream.irx", 0, NULL) < 0) {
        printf("sound_iop > !!!  ERROR !!! --- Loading stream.irx failed ---\n");
        exit(0);
    }
}

/*
================
sound_LoadDataToIop

Loads a file into IOP memory. The caller frees it
================
*/
u_int *sound_LoadDataToIop(char *filename, int size)
{
    u_int *load_addr;
    int res;

    load_addr = sceSifAllocIopHeap(size);

    res = sceSifLoadIopHeap(filename, load_addr);
    printf("sound_iop > '%s'  /  -size-[%d] -load_addr-[%08x] ------ res = %d\n", filename, size, load_addr, res);

    return load_addr;
}
