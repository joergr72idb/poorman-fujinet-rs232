/* FNLINE: what really arrives from a serial FujiNet? For DOS, without FUJINET.SYS (boot menu 3).
 *
 *   FNLINE [COM port 1-4] [baud]        default 1 19200
 *
 * Listens on the quiet line first, then asks the same questions again and again, with and without a pause
 * before each, and compares every raw answer with a good one: junk in front of it, or damage inside?
 * The disk blocks need a disk image in the FujiNet's first slot. Screen and FNLINE.TXT get the result.
 * The UART's own error bits: o overrun, p parity, f framing, b break.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <conio.h>
#include <dos.h>

#define MAXR 700
static unsigned base = 0x3F8;
static unsigned char buf[MAXR], err[MAXR], ref[MAXR];
static int reflen;
static FILE *out;

static unsigned ticks(void) { return *(volatile unsigned far *) MK_FP(0x40, 0x6C); }

static void say(const char *f, ...)
{
    va_list a;
    va_start(a, f); vprintf(f, a); va_end(a);
    if (out) { va_start(a, f); vfprintf(out, f, a); va_end(a); }
}

static void line_open(long baud)
{
    unsigned d = (unsigned) (115200L / baud);
    outp(base + 3, 0x80); outp(base, d & 255); outp(base + 1, d >> 8);
    outp(base + 3, 3);          /* 8N1 */
    outp(base + 1, 0);          /* no interrupts */
    outp(base + 2, 7);          /* FIFO on and empty */
    outp(base + 4, 0x0B);       /* DTR RTS OUT2 */
    (void) inp(base + 5); (void) inp(base);
}

/* everything that comes until the line has been quiet for `gap` ticks; the first byte may take `first` */
static int collect(unsigned first, unsigned gap)
{
    int n = 0;
    unsigned t = ticks(), lim = first;
    unsigned char s;
    while (ticks() - t < lim) {
        s = inp(base + 5);
        if (s & 1) {
            if (n < MAXR) { buf[n] = inp(base); err[n] = s & 0x1E; n++; } else (void) inp(base);
            t = ticks(); lim = gap;
        }
    }
    return n;
}

static void put(unsigned char c) { while (!(inp(base + 5) & 0x20)) ; outp(base, c); }

/* fields: 0 none, 1 one byte, 7 a 32-bit number (a disk block) */
static void ask(unsigned char dev, unsigned char cmd, unsigned char fields, unsigned aux)
{
    unsigned char p[10];
    unsigned c = 0;
    int i, n = 6 + (fields == 7 ? 4 : fields);
    p[0] = dev; p[1] = cmd; p[2] = n; p[3] = 0; p[4] = 0; p[5] = fields;
    p[6] = aux; p[7] = aux >> 8; p[8] = p[9] = 0;
    for (i = 0; i < n; i++) { c += p[i]; c = (c >> 8) + (c & 255); }
    p[4] = c;
    put(0xC0);
    for (i = 0; i < n; i++) put(p[i]);      /* none of these bytes is C0 or DB */
    put(0xC0);
}

/* a whole answer: C0 at both ends, its length and checksum right */
static int good(int n)
{
    static unsigned char d[MAXR];
    unsigned c = 0, k;
    int i, m = 0;
    if (n < 8 || buf[0] != 0xC0 || buf[n - 1] != 0xC0) return 0;
    for (i = 1; i < n - 1; i++) {
        if (buf[i] == 0xDB) { i++; d[m++] = buf[i] == 0xDC ? 0xC0 : 0xDB; } else d[m++] = buf[i];
    }
    if (d[2] + 256 * d[3] != m) return 0;
    k = d[4]; d[4] = 0;
    for (i = 0; i < m; i++) { c += d[i]; c = (c >> 8) + (c & 255); }
    return c == k;
}

static void hex(int from, int n, int to)
{
    int i;
    for (i = from; i < to && i < n; i++) {
        say(" %02X", buf[i]);
        if (err[i] & 2) say("o");
        if (err[i] & 4) say("p");
        if (err[i] & 8) say("f");
        if (err[i] & 16) say("b");
    }
}

static void test(const char *name, unsigned char dev, unsigned char cmd, unsigned char f, unsigned aux, int count, unsigned pause)
{
    int i, j, n, d, junk = 0, inside = 0, none = 0, shown = 0, lost = 0, extra = 0, e, errs[5];
    unsigned t;
    memset(errs, 0, sizeof errs);
    reflen = 0;
    for (i = 0; i < 25 && !reflen; i++) {
        ask(dev, cmd, f, aux); n = collect(90, 3);
        for (j = 0; j < 20 && j + 8 <= n; j++)          /* behind junk, too */
            if (buf[j] == 0xC0 && buf[j + 1] == dev) {
                memmove(buf, buf + j, n - j);
                if (good(n - j)) { reflen = n - j; memcpy(ref, buf, reflen); }
                break;
            }
    }
    if (!reflen) { say("%s: no good answer in 25 tries\n", name); return; }
    for (i = 0; i < count && !kbhit(); i++) {
        for (t = ticks(); ticks() - t < pause; ) ;
        ask(dev, cmd, f, aux);
        n = collect(90, 3);
        if (!n) { none++; continue; }
        for (j = 0; j < 20 && j + 4 < n && memcmp(buf + j, ref, 4); j++) ;
        if (j == 20 || j + 4 >= n) j = 0;
        if (j) junk++;
        if (n - j == reflen && !memcmp(buf + j, ref, reflen)) continue;
        inside++;
        if (n - j < reflen) lost++;
        if (n - j > reflen) extra++;
        for (e = j; e < n; e++) for (d = 0; d < 4; d++) if (err[e] & (2 << d)) errs[d]++;
        for (d = 0; d < reflen && j + d < n && buf[j + d] == ref[d]; d++) ;
        if (shown++ < 3) {
            say("  #%d: %d of %d bytes, from %d on:", i, n - j, reflen, d);
            hex(j + d, n, j + d + 6);
            say(" right:"); for (e = d; e < d + 6 && e < reflen; e++) say(" %02X", ref[e]); say("\n");
        }
    }
    say("%s %d bytes, pause %u: %d x junk in front, %d x DAMAGED of %d", name, reflen, pause * 55, junk, inside, i);
    if (inside) say(" (%d short, %d long; o%d p%d f%d b%d)", lost, extra, errs[0], errs[1], errs[2], errs[3]);
    if (none) say(", %d silent", none);
    say("\n");
}

int main(int argc, char **argv)
{
    static const unsigned ports[4] = { 0x3F8, 0x2F8, 0x3E8, 0x2E8 };
    int n = argc > 1 ? atoi(argv[1]) : 1;
    long baud = argc > 2 ? atol(argv[2]) : 19200L;
    if (n < 1 || n > 4 || baud < 50) { printf("FNLINE [COM port 1-4] [baud]\n"); return 1; }
    base = ports[n - 1];
    out = fopen("FNLINE.TXT", "a");
    line_open(baud);
    say("FNLINE COM%d %ld baud, UART status %02X, modem lines %02X\n", n, baud, inp(base + 5), inp(base + 6));
    if (inp(base + 5) == 0xFF) { say("no serial port at %X\n", base); return 1; }
    n = collect(90, 90);
    say("quiet line, 5 s: %d stray bytes", n); hex(0, n, 16); say("\n");
    test("status", 0x70, 0x53, 1, 1, 30, 0);
    test("config", 0x70, 0xE8, 0, 0, 30, 0);
    test("block 5", 0x31, 0x52, 7, 5, 30, 0);
    test("block 1", 0x31, 0x52, 7, 1, 30, 0);
    test("block 5", 0x31, 0x52, 7, 5, 15, 10);
    say("done\n\n");
    if (out) fclose(out);
    return 0;
}
