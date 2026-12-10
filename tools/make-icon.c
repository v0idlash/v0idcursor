/*
 * make-icon.c - regenerates assets/icon.ico from the embedded app artwork.
 * Not part of the app build; run manually after editing the icon:
 *
 *   tcc -o make-icon.exe tools\make-icon.c
 *   make-icon.exe
 *
 * Writes 16/24/32/48/64/128/256 px entries so Explorer, Alt+Tab and the
 * tray always pick a sharp size. Pure Win32 C, no external tools needed.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* TCC math.h workaround (same as src/main.c) */
double sqrt(double); double fabs(double); double sin(double); double cos(double);
double acos(double); double tan(double); double atan2(double,double); double fmod(double,double);
double floor(double); double ceil(double); double pow(double,double);
#define sqrtf(x) ((float)sqrt((double)(x)))
#define fabsf(x) ((float)fabs((double)(x)))
#define sinf(x) ((float)sin((double)(x)))
#define cosf(x) ((float)cos((double)(x)))
#define acosf(x) ((float)acos((double)(x)))
#define tanf(x) ((float)tan((double)(x)))
#define atan2f(a,b) ((float)atan2((double)(a),(double)(b)))
#define fmodf(a,b) ((float)fmod((double)(a),(double)(b)))
#define floorf(x) ((float)floor((double)(x)))
#define ceilf(x) ((float)ceil((double)(x)))
#define powf(a,b) ((float)pow((double)(a),(double)(b)))
#define roundf(x) ((float)floor((double)(x)+0.5))
static int _mk_isnan(double x){ return x!=x; }
#ifdef isnan
#undef isnan
#endif
#define isnan(x) _mk_isnan((double)(x))
#ifndef strtoll
#define strtoll _strtoi64
#endif

#define NANOSVG_SKIP_MATH_H
#define NANOSVG_IMPLEMENTATION
#include "../third_party/nanosvg.h"
#define NANOSVGRAST_IMPLEMENTATION
#include "../third_party/nanosvgrast.h"

/* Source artwork for the app icon (keep in sync with assets/icon.svg). */
static const char *APP_SVG =
    "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 192 192' fill='none'>"
    "<defs>"
    "<linearGradient id='g' gradientUnits='userSpaceOnUse' x1='8' y1='8' x2='184' y2='184'>"
    "<stop offset='0' stop-color='#6cb6ff'/><stop offset='0.55' stop-color='#a78bfa'/><stop offset='1' stop-color='#56d4dd'/>"
    "</linearGradient>"
    "<linearGradient id='a' gradientUnits='userSpaceOnUse' x1='60' y1='36' x2='128' y2='146'>"
    "<stop offset='0' stop-color='#eaf6ff'/><stop offset='0.5' stop-color='#9cc8ff'/><stop offset='1' stop-color='#b7a6ff'/>"
    "</linearGradient>"
    "</defs>"
    "<rect width='192' height='192' rx='42' fill='#07080d'/>"
    "<rect x='10' y='10' width='172' height='172' rx='34' stroke='url(#g)' stroke-width='4'/>"
    "<ellipse cx='96' cy='98' rx='74' ry='30' transform='rotate(-28 96 98)' stroke='url(#g)' stroke-width='2.5' opacity='0.55'/>"
    "<ellipse cx='96' cy='98' rx='52' ry='20' transform='rotate(-28 96 98)' stroke='url(#g)' stroke-width='1.5' opacity='0.3'/>"
    "<circle cx='40' cy='52' r='3.2' fill='#cfe6ff'/>"
    "<circle cx='154' cy='140' r='2.4' fill='#a9d4ff'/>"
    "<circle cx='148' cy='50' r='1.8' fill='#d8c8ff'/>"
    "<circle cx='96' cy='96' r='58' fill='#0b1020' opacity='0.92'/>"
    "<circle cx='96' cy='96' r='58' stroke='url(#g)' stroke-width='2' opacity='0.5'/>"
    "<path d='M60 36 L60 137 L82 114 L99 142 L110 137 L94 109 L122 109 Z' fill='url(#a)' stroke='#eaf4ff' stroke-width='3.5' stroke-linejoin='round'/>"
    "</svg>";

static const int SIZES[] = { 16, 24, 32, 48, 64, 128, 256 };
#define N_SIZES ((int)(sizeof(SIZES)/sizeof(SIZES[0])))

static void put16(unsigned char *p, unsigned v) { p[0]=(unsigned char)v; p[1]=(unsigned char)(v>>8); }
static void put32(unsigned char *p, unsigned long v) { p[0]=(unsigned char)v; p[1]=(unsigned char)(v>>8); p[2]=(unsigned char)(v>>16); p[3]=(unsigned char)(v>>24); }

typedef struct { int w, h; unsigned char *bgra; unsigned long len; } Entry;

static int render(int size, Entry *e) {
    size_t slen = strlen(APP_SVG);
    char *copy = (char*)malloc(slen + 1);
    if (!copy) return 0;
    memcpy(copy, APP_SVG, slen + 1);
    NSVGimage *img = nsvgParse(copy, "px", 96.0f);
    free(copy);
    if (!img) return 0;

    float baseW = img->width > 0 ? img->width : (float)size;
    float baseH = img->height > 0 ? img->height : (float)size;
    float maxDim = baseW > baseH ? baseW : baseH;
    if (maxDim <= 0.0f) maxDim = (float)size;
    float scale = (float)size / maxDim;
    if (scale <= 0) scale = 1.0f;
    int w = (int)(baseW * scale + 0.5f); if (w < 1) w = size;
    int h = (int)(baseH * scale + 0.5f); if (h < 1) h = size;

    NSVGrasterizer *rast = nsvgCreateRasterizer();
    if (!rast) { nsvgDelete(img); return 0; }
    unsigned char *rgba = (unsigned char*)malloc((size_t)w * h * 4);
    if (!rgba) { nsvgDeleteRasterizer(rast); nsvgDelete(img); return 0; }
    memset(rgba, 0, (size_t)w * h * 4);
    nsvgRasterize(rast, img, 0, 0, scale, rgba, w, h, w * 4);
    nsvgDeleteRasterizer(rast);
    nsvgDelete(img);

    int maskStride = ((w + 31) / 32) * 4;
    unsigned long maskBytes = (unsigned long)maskStride * h;
    unsigned long xorBytes = (unsigned long)w * h * 4;
    unsigned long len = 40 + xorBytes + maskBytes;

    unsigned char *out = (unsigned char*)calloc(1, len);
    if (!out) { free(rgba); return 0; }

    /* BITMAPINFOHEADER; height is doubled because the ICO stores XOR + AND */
    put32(out + 0, 40);
    put32(out + 4, (unsigned long)w);
    put32(out + 8, (unsigned long)h * 2);
    put16(out + 12, 1);
    put16(out + 14, 32);
    put32(out + 16, 0);
    put32(out + 20, xorBytes);
    /* rest already zero */

    /* XOR: bottom-up BGRA, straight alpha */
    unsigned char *xorData = out + 40;
    for (int y = 0; y < h; y++) {
        int srcY = h - 1 - y;
        unsigned char *dst = xorData + (size_t)y * w * 4;
        unsigned char *src = rgba + (size_t)srcY * w * 4;
        for (int x = 0; x < w; x++) {
            dst[x*4+0] = src[x*4+2];
            dst[x*4+1] = src[x*4+1];
            dst[x*4+2] = src[x*4+0];
            dst[x*4+3] = src[x*4+3];
        }
    }
    /* AND mask: all zero, alpha channel does the work */
    free(rgba);

    e->w = w; e->h = h; e->bgra = out; e->len = len;
    return 1;
}

int main(int argc, char **argv) {
    const char *outPath = argc > 1 ? argv[1] : "assets/icon.ico";
    Entry entries[N_SIZES];
    memset(entries, 0, sizeof(entries));

    for (int i = 0; i < N_SIZES; i++) {
        if (!render(SIZES[i], &entries[i])) {
            fprintf(stderr, "failed to render %dpx\n", SIZES[i]);
            for (int k = 0; k < i; k++) free(entries[k].bgra);
            return 1;
        }
    }

    unsigned long offset = 6 + 16 * N_SIZES;
    unsigned char dir[6];
    put16(dir, 0); put16(dir + 2, 1); put16(dir + 4, N_SIZES);

    FILE *f = fopen(outPath, "wb");
    if (!f) { perror(outPath); return 1; }
    fwrite(dir, 1, 6, f);
    for (int i = 0; i < N_SIZES; i++) {
        unsigned char ent[16];
        memset(ent, 0, sizeof(ent));
        ent[0] = (entries[i].w >= 256) ? 0 : (unsigned char)entries[i].w;
        ent[1] = (entries[i].h >= 256) ? 0 : (unsigned char)entries[i].h;
        ent[2] = 0; /* colors */
        ent[3] = 0;
        put16(ent + 4, 1);      /* planes */
        put16(ent + 6, 32);     /* bit count */
        put32(ent + 8, entries[i].len);
        put32(ent + 12, offset);
        fwrite(ent, 1, 16, f);
        offset += entries[i].len;
    }
    for (int i = 0; i < N_SIZES; i++) fwrite(entries[i].bgra, 1, entries[i].len, f);
    fclose(f);
    for (int i = 0; i < N_SIZES; i++) free(entries[i].bgra);
    printf("wrote %s (%d sizes)\n", outPath, N_SIZES);
    return 0;
}
