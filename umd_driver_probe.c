#include <pspkernel.h>
#include <pspctrl.h>
#include <pspiofilemgr.h>
#include <string.h>

PSP_MODULE_INFO("UMD_DRV_PROBE", PSP_MODULE_KERNEL, 1, 0);

#define LOG_PATH "ms0:/seplugins/umd_driver_probe.txt"
#define HOTKEY (PSP_CTRL_SELECT | PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER)

/* Keep the SystemCtrl dependency to just the one function import we need. */
extern PspIoDrv *sctrlHENFindDriver(const char *drvname);

static volatile int g_stop;

static unsigned int cstrlen(const char *s)
{
    unsigned int len = 0;

    while (s[len] != '\0')
        len++;

    return len;
}

static void write_raw(SceUID fd, const char *text)
{
    sceIoWrite(fd, text, cstrlen(text));
}

static void write_hex32(SceUID fd, const char *label, unsigned int value)
{
    static const char hex[] = "0123456789ABCDEF";
    char out[32];
    unsigned int pos = 0;
    int shift;

    while (label[pos] != '\0') {
        out[pos] = label[pos];
        pos++;
    }

    out[pos++] = ' ';

    for (shift = 28; shift >= 0; shift -= 4)
        out[pos++] = hex[(value >> shift) & 0x0F];

    out[pos++] = '\n';
    sceIoWrite(fd, out, pos);
}

static int plausible_kernel_ptr(const void *ptr)
{
    unsigned int p = (unsigned int)ptr;

    if (ptr == NULL)
        return 0;

    /*
     * The IO driver table and its name strings should be in kernel memory.
     * Avoid dereferencing obvious junk if Adrenaline/SystemCtrl returns a
     * different layout than the normal PSP SDK struct.
     */
    return p >= 0x88000000 && p < 0x8C000000;
}

static int plausible_string_ptr(const char *s)
{
    return plausible_kernel_ptr(s);
}

static void write_limited_string(SceUID fd, const char *label, const char *s)
{
    unsigned int len = 0;

    write_raw(fd, label);
    write_raw(fd, " ");

    if (s == NULL) {
        write_raw(fd, "(null)\n");
        return;
    }

    if (!plausible_string_ptr(s)) {
        write_raw(fd, "(skipped: bad pointer)\n");
        return;
    }

    while (len < 80 && s[len] != '\0')
        len++;

    if (len > 0)
        sceIoWrite(fd, s, len);

    if (len == 80)
        write_raw(fd, "...");

    write_raw(fd, "\n");
}

static void write_driver_probe(void)
{
    PspIoDrv *drv;
    SceUID fd = sceIoOpen(LOG_PATH, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);

    if (fd < 0)
        return;

    write_raw(fd, "umd driver probe\n");
    write_raw(fd, "A before sctrlHENFindDriver\n");

    drv = sctrlHENFindDriver("umd");
    write_hex32(fd, "B driver_umd", (unsigned int)drv);

    if (drv == NULL) {
        write_raw(fd, "Z done\n");
        sceIoClose(fd);
        return;
    }

    if (!plausible_kernel_ptr(drv)) {
        write_raw(fd, "C skipped: bad driver pointer\n");
        write_raw(fd, "Z done\n");
        sceIoClose(fd);
        return;
    }

    write_hex32(fd, "C driver_name_ptr", (unsigned int)drv->name);
    write_limited_string(fd, "D driver_name", drv->name);

    write_hex32(fd, "E driver_name2_ptr", (unsigned int)drv->name2);
    write_limited_string(fd, "F driver_name2", drv->name2);

    write_hex32(fd, "G driver_funcs", (unsigned int)drv->funcs);
    write_raw(fd, "Z done\n");

    sceIoClose(fd);
}

static int probe_thread(SceSize args, void *argp)
{
    SceCtrlData pad;
    unsigned int was_down = 0;

    (void)args;
    (void)argp;

    memset(&pad, 0, sizeof(pad));

    while (!g_stop) {
        sceCtrlPeekBufferPositive(&pad, 1);

        if ((pad.Buttons & HOTKEY) == HOTKEY) {
            if (!was_down) {
                write_driver_probe();
                was_down = 1;
            }
        } else {
            was_down = 0;
        }

        sceKernelDelayThread(50000);
    }

    return 0;
}

int module_start(SceSize args, void *argp)
{
    SceUID thid;

    (void)args;
    (void)argp;

    g_stop = 0;
    thid = sceKernelCreateThread("umd_driver_probe", probe_thread, 32, 0x1000, 0, NULL);
    if (thid >= 0)
        sceKernelStartThread(thid, 0, NULL);

    return 0;
}

int module_stop(void)
{
    g_stop = 1;
    return 0;
}
