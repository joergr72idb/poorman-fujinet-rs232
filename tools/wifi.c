/* WIFI: choose the FujiNet's Wi-Fi network from DOS. Needs FUJINET.SYS.
 *
 *   WIFI          lists the networks, asks for number and password, tells whether the FujiNet got in
 *   WIFI /S       only lists them
 *
 * Does the job of SETSSID from fujinet-rs232 (by Thomas Cherryhomes), written anew: that one sends the size of a
 * pointer instead of the size of the data and leaves out the number of parameters, so the firmware refuses it.
 * The FujiNet keeps name and password. GPL-3.0.
 * Build with Open Watcom: wcl -bt=dos -ms -ox -s wifi.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <dos.h>
#include <i86.h>

#define NONE  0x00
#define READ  0x40
#define WRITE 0x80

typedef struct { char ssid[33]; unsigned char rssi; } Net;
typedef struct { char ssid[33]; char password[64]; } Config;
typedef struct {
    char ssid[33], hostname[64];
    unsigned char ip[4], gateway[4], netmask[4], dns[4], mac[6], bssid[6];
    char version[15];
} Adapter;

static Net net;
static Config cfg;
static Adapter ad;

/* One command to the FujiNet (device 70h): fields = how many of its parameters are used (0 or 1) */
static int fuji(unsigned char cmd, unsigned char dir, unsigned char fields, unsigned char aux, void *buf, unsigned len)
{
    union REGS r;
    struct SREGS s;
    void far *p = buf;

    segread(&s);
    r.h.dl = dir;
    r.h.dh = fields;
    r.h.al = 0x70;
    r.h.ah = cmd;
    r.x.cx = aux;
    r.x.si = 0;
    s.es = FP_SEG(p);
    r.x.bx = FP_OFF(p);
    r.x.di = len;
    int86x(0xF5, &r, &r, &s);
    return r.h.al == 'C';
}

/* A line from the keyboard; hidden = stars. Returns 0 after Esc. */
static int ask(char *to, int max, int hidden)
{
    int n = 0, c;

    for (;;) {
        c = getch();
        if (c == 0) { getch(); continue; }              /* cursor and function keys */
        if (c == 27) { printf("\n"); return 0; }
        if (c == 13) { to[n] = 0; printf("\n"); return 1; }
        if (c == 8) {
            if (n) { --n; printf("\b \b"); fflush(stdout); }
        } else if (c >= 32 && n < max) {
            to[n++] = (char) c;
            putchar(hidden ? '*' : c);
            fflush(stdout);
        }
    }
}

int main(int argc, char **argv)
{
    unsigned char count = 0, state = 0;
    int i, c, only;
    char num[8];
    void (interrupt far *vec)() = _dos_getvect(0xF5);

    only = argc > 1 && (!stricmp(argv[1], "/S") || !stricmp(argv[1], "-S"));
    if (argc > 1 && !only) {
        printf("WIFI      choose the FujiNet's Wi-Fi network\nWIFI /S   only list the networks\n");
        return 1;
    }
    /* FUJINET.SYS there? Its handler starts neither at 0:0 nor with an IRET. */
    if (!vec || *(unsigned char far *) vec == 0xCF || !fuji(0xE8, READ, 0, 0, &ad, sizeof(ad))) {
        printf("The FujiNet does not answer. Is FUJINET.SYS loaded, and the FujiNet connected?\n");
        return 1;
    }
    printf("Network now: %.32s\nLooking for networks (2.4 GHz) ...\n\n", ad.ssid[0] ? ad.ssid : "none");
    if (!fuji(0xFD, READ, 0, 0, &count, 1)) {
        printf("The scan failed.\n");
        return 1;
    }
    for (i = 0; i < count; ++i) {
        memset(&net, 0, sizeof(net));
        if (!fuji(0xFC, READ, 1, (unsigned char) i, &net, sizeof(net))) break;
        printf("%3d  %-32.32s  %s\n", i + 1, net.ssid,
               (signed char) net.rssi > -50 ? "***" : (signed char) net.rssi > -70 ? "**" : "*");
        if (i % 18 == 17 && i + 1 < count) { printf("-- a key for more --\r"); getch(); }
    }
    if (!count) printf("No network found.\n");
    if (only) return 0;

    printf("\nNumber, or 0 to type a name (Esc = end): ");
    fflush(stdout);
    if (!ask(num, 3, 0) || !num[0]) return 0;
    i = atoi(num);
    if (i < 0 || i > count) { printf("There is no number %d.\n", i); return 1; }
    if (i) {
        memset(&net, 0, sizeof(net));
        if (!fuji(0xFC, READ, 1, (unsigned char) (i - 1), &net, sizeof(net))) { printf("The FujiNet did not answer.\n"); return 1; }
        memcpy(cfg.ssid, net.ssid, 32);
    } else {
        printf("Name: ");
        fflush(stdout);
        if (!ask(cfg.ssid, 32, 0) || !cfg.ssid[0]) return 0;
    }
    printf("\nWithout a keyboard driver DOS has the US layout: Y and Z and most signs may\n"
           "be on other keys. Show the password while you type it (Y/N)? ");
    fflush(stdout);
    c = getch();
    if (c == 27) { printf("\n"); return 0; }
    c = c == 'y' || c == 'Y';
    printf("%s\nPassword for %.32s: ", c ? "yes" : "no", cfg.ssid);
    fflush(stdout);
    if (!ask(cfg.password, 63, !c)) return 0;

    printf("Connecting ...\n");
    i = fuji(0xFB, WRITE, 1, 1, &cfg, sizeof(cfg));
    memset(cfg.password, 0, sizeof(cfg.password));
    if (!i) {
        printf("The FujiNet did not take it.\n");
        return 1;
    }
    for (i = 0; i < 20; ++i) {                          /* 3 = connected, else it is still trying */
        if (fuji(0xFA, READ, 0, 0, &state, 1) && state == 3) break;
        delay(1000);
    }
    if (state != 3 || !fuji(0xE8, READ, 0, 0, &ad, sizeof(ad))) {
        printf("Not connected. Check the password and run WIFI again.\n");
        return 1;
    }
    printf("Connected to %.32s.\nThe FujiNet's web page: http://%u.%u.%u.%u\n",
           ad.ssid, ad.ip[0], ad.ip[1], ad.ip[2], ad.ip[3]);
    return 0;
}
