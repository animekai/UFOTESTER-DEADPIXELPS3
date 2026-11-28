#include "render.h"
#include "log.h"

#include <io/pad.h>
#include <lv2/systime.h>
#include <malloc.h>
#include <rsx/gcm_sys.h>
#include <rsx/rsx.h>
#include <stdio.h>
#include <string.h>
#include <sysutil/sysutil.h>
#include <sysutil/video.h>
#include <unistd.h>

#ifndef PKG_FILE_NAME
#define PKG_FILE_NAME "Test-Fixers_PS3_dev.pkg"
#endif
#ifndef PKG_BUILD_STAMP
#define PKG_BUILD_STAMP "dev"
#endif
#ifndef PKG_TITLE
#define PKG_TITLE "UFO TESTER & DEAD PIXEL PS3"
#endif

namespace {

struct Page {
    const char *label;
};

const Page kPages[] = {
    {"UFO TEST"},
    {"FIX DEAD PIXELS"}
};
const int kPageCount = (int)(sizeof(kPages) / sizeof(kPages[0]));

const int kFpsList[] = {1, 5, 15, 30, 60, 120, 144};
const int kFpsCount = (int)(sizeof(kFpsList) / sizeof(kFpsList[0]));
const int kBoxSize = 128;
const int kBoxCenterX = (tf::FB_W - kBoxSize) / 2; // 576
const int kBoxCenterY = (tf::FB_H - kBoxSize) / 2; // 296
const float kBoxSpeed = 600.0f;                    // px/s con el stick al máximo

struct PadState {
    bool valid;
    bool l1, r1, up, down, select, start;
    int lh, lv, rh, rv;
    int len;
};

int64_t nowNs()
{
    return (int64_t)sysGetSystemTime() * 1000LL; // microsegundos LV2 -> nanosegundos
}

// Offset de un stick respecto a su neutro calibrado, con zona muerta.
// Los neutros se calibran con el primer dato válido (128 o 0, según el mando).
void stickOffset(int h, int v, int nh, int nv, int &dx, int &dy)
{
    const int dead = 8;
    dx = h - nh;
    dy = v - nv;
    if (dx >= -dead && dx <= dead) dx = 0;
    if (dy >= -dead && dy <= dead) dy = 0;
}

// Movimiento acumulativo: al soltar el stick la caja se queda donde estaba.
void moveBox(float &x, float &y, int dx, int dy, int64_t dt)
{
    x += (float)dx * kBoxSpeed * (float)dt / (128.0f * 1000000000.0f);
    y += (float)dy * kBoxSpeed * (float)dt / (128.0f * 1000000000.0f);
    if (x < 0) x = 0;
    if (x > tf::FB_W - kBoxSize) x = tf::FB_W - kBoxSize;
    if (y < 0) y = 0;
    if (y > tf::FB_H - kBoxSize) y = tf::FB_H - kBoxSize;
}

PadState readPad()
{
    PadState p;
    memset(&p, 0, sizeof(p));
    padInfo info;
    ioPadGetInfo(&info);
    padData d;
    memset(&d, 0, sizeof(d));
    d.len = (s32)sizeof(padData); // PSL1GHT necesita len para rellenar analógicos
    if (info.status[0] && ioPadGetData(0, &d) == 0) {
        // ioPadGetData devuelve 0 y rellena el struct de ceros cuando no hay
        // cambios desde la ultima lectura: len==0 significa "sin dato nuevo".
        p.len = d.len;
        p.valid = (d.len != 0); // len>0 = hay dato nuevo (no comparar con sizeof)
        p.l1 = d.BTN_L1 != 0;
        p.r1 = d.BTN_R1 != 0;
        p.up = d.BTN_UP != 0;
        p.down = d.BTN_DOWN != 0;
        p.select = d.BTN_SELECT != 0;
        p.start = d.BTN_START != 0;
        p.lh = d.ANA_L_H;
        p.lv = d.ANA_L_V;
        p.rh = d.ANA_R_H;
        p.rv = d.ANA_R_V;
    }
    return p;
}

} // namespace

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    tf::logInit(PKG_FILE_NAME, PKG_TITLE);
    tf::logLine("PKG=%s BUILD=%s RSX/GCM 1280x720 XRGB doble buffer",
                PKG_FILE_NAME, PKG_BUILD_STAMP);

    void *hostAddr = memalign(1024 * 1024, 1024 * 1024);
    gcmContextData *ctx = NULL;
    if (hostAddr) rsxInit(&ctx, 0x10000, 1024 * 1024, hostAddr);
    if (!ctx) {
        tf::logLine("ERROR FATAL: rsxInit fallo, sin contexto GCM");
        return 1;
    }

    videoState vstate;
    videoGetState(0, 0, &vstate);
    videoConfiguration vcfg;
    memset(&vcfg, 0, sizeof(vcfg));
    vcfg.resolution = VIDEO_RESOLUTION_720;
    vcfg.format = VIDEO_BUFFER_FORMAT_XRGB;
    vcfg.pitch = 1280 * 4;
    videoConfigure(0, &vcfg, NULL, 0);
    videoGetState(0, 0, &vstate);
    gcmSetFlipMode(GCM_FLIP_VSYNC);

    uint32_t *buf[2];
    uint32_t off[2];
    for (int i = 0; i < 2; i++) {
        buf[i] = (uint32_t *)rsxMemalign(64, 1280 * 720 * 4);
        rsxAddressToOffset(buf[i], &off[i]);
        gcmSetDisplayBuffer(i, off[i], 1280 * 4, 1280, 720);
    }
    ioPadInit(7);
    tf::logLine("PAD sizeof(padData)=%d; ioPadGetData rellena len=8 solo con dato nuevo",
                (int)sizeof(padData));
    tf::logLine("VIDEO configurado y ioPadInit(7) OK. Pagina inicial: %s a %d FPS",
                kPages[0].label, kFpsList[4]);

    int curBuf = 0;
    int page = 0;       // UFO TEST
    int fpsIndex = 4;   // 60 FPS al arrancar
    bool prevL1 = false, prevR1 = false;
    bool prevUp = false, prevDown = false;
    bool run = true;
    PadState pad;
    memset(&pad, 0, sizeof(pad));

    uint32_t letters[tf::MAX_LETTERS];
    tf::refreshLetterColors(letters, tf::MAX_LETTERS);

    const int64_t inputPeriod = 5000000LL;      // 5 ms
    const int64_t colorPeriod = 100000000LL;    // 100 ms (RGB aleatorio por letra)
    const int64_t beatPeriod = 500000000LL;     // 500 ms heartbeat
    const int64_t measurePeriod = 1000000000LL; // 1 s FPS real

    int64_t start = nowNs();
    int64_t lastInput = start, lastColor = start, lastBeat = start;
    int64_t nextFrame = start, winStart = start;
    int flips = 0, winFlips = 0, realFps = 0;
    // Empiezan centradas verticalmente y separadas para que se vean las dos.
    float boxLX = (float)(kBoxCenterX - 160), boxLY = (float)kBoxCenterY;
    float boxRX = (float)(kBoxCenterX + 160), boxRY = (float)kBoxCenterY;
    int64_t lastMove = start;
    int nlx = 128, nly = 128, nrx = 128, nry = 128;
    bool stickCalibrated = false;

    gcmResetFlipStatus();
    while (run) {
        int64_t now = nowNs();
        int targetFps = (page == 0) ? kFpsList[fpsIndex] : 60;

        if (now - lastInput >= inputPeriod) {
            lastInput = now;
            PadState p = readPad();
            if (p.valid && !stickCalibrated) {
                nlx = p.lh; nly = p.lv;
                nrx = p.rh; nry = p.rv;
                stickCalibrated = true;
                tf::logLine("FIX CALIBRACION neutros L=(%d,%d) R=(%d,%d)",
                            nlx, nly, nrx, nry);
            }
            // Solo se acepta un dato nuevo; si no lo hay se conserva el
            // ultimo estado valido (incluidos botones y analógicos).
            if (p.valid) pad = p;
            if (pad.l1 && !prevL1) {
                page = (page - 1 + kPageCount) % kPageCount;
                nextFrame = nowNs();
                tf::logLine("PAGINA <- %s", kPages[page].label);
            }
            if (pad.r1 && !prevR1) {
                page = (page + 1) % kPageCount;
                nextFrame = nowNs();
                tf::logLine("PAGINA -> %s", kPages[page].label);
            }
            if (page == 0) {
                if (pad.up && !prevUp) {
                    fpsIndex = (fpsIndex + 1) % kFpsCount;
                    nextFrame = nowNs();
                    tf::logLine("FRECUENCIA -> %d FPS", kFpsList[fpsIndex]);
                }
                if (pad.down && !prevDown) {
                    fpsIndex = (fpsIndex - 1 + kFpsCount) % kFpsCount;
                    nextFrame = nowNs();
                    tf::logLine("FRECUENCIA <- %d FPS", kFpsList[fpsIndex]);
                }
            }
            prevUp = pad.up;
            prevDown = pad.down;
            prevL1 = pad.l1;
            prevR1 = pad.r1;
            if (pad.select && pad.start) run = false;
        }

        if (now - lastColor >= colorPeriod) {
            lastColor = now;
            tf::refreshLetterColors(letters, tf::MAX_LETTERS);
        }

        if (now >= nextFrame) {
            uint32_t *fb = buf[curBuf];
            int64_t dt = now - lastMove;
            if (dt < 0) dt = 0;
            if (dt > 100000000LL) dt = 100000000LL; // evita saltos tras pausa
            lastMove = now;

            if (page == 1) {
                int ldx, ldy, rdx, rdy;
                stickOffset(pad.lh, pad.lv, nlx, nly, ldx, ldy);
                stickOffset(pad.rh, pad.rv, nrx, nry, rdx, rdy);
                moveBox(boxLX, boxLY, ldx, ldy, dt); // izquierdo -> caja izquierda
                moveBox(boxRX, boxRY, rdx, rdy, dt); // derecho   -> caja derecha
                tf::drawFixPage(fb, (int)boxLX, (int)boxLY,
                                (int)boxRX, (int)boxRY, page, kPageCount, letters);
            } else {
                tf::drawUfoPage(fb, targetFps, page, kPageCount, letters, now);
            }

            gcmSetFlip(ctx, curBuf);
            rsxFlushBuffer(ctx);
            while (gcmGetFlipStatus() != 0) usleep(100);
            gcmResetFlipStatus();
            curBuf ^= 1;
            flips++;
            winFlips++;

            int64_t interval = 1000000000LL / targetFps;
            if (targetFps > 60) {
                nextFrame = nowNs(); // VSYNC decide (~60 Hz reales)
            } else {
                nextFrame += interval;
                if (nextFrame < now) nextFrame = now + interval;
            }
        } else {
            usleep(100);
        }

        int64_t check = nowNs();
        if (check - winStart >= measurePeriod) {
            realFps = winFlips;
            tf::logLine("FPS reales=%d objetivo=%d pagina=%s",
                        realFps, targetFps, kPages[page].label);
            winFlips = 0;
            winStart = check;
        }
        if (check - lastBeat >= beatPeriod) {
            lastBeat = check;
            tf::logHeartbeat("loop_principal", page, targetFps, realFps, flips);
            if (page == 1) {
                tf::logLine("FIX raw L=(%d,%d) R=(%d,%d) cajaL=(%d,%d) cajaR=(%d,%d) valid=%d len=%d",
                            pad.lh, pad.lv, pad.rh, pad.rv,
                            (int)boxLX, (int)boxLY, (int)boxRX, (int)boxRY,
                            pad.valid ? 1 : 0, pad.len);
            }
        }
    }

    ioPadEnd();
    tf::logLine("SALIDA LIMPIA: Select+Start. Total flips=%d PKG=%s",
                flips, PKG_FILE_NAME);
    return 0;
}
