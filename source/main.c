#include <malloc.h>
#include <math.h>
#include <unistd.h>
#include <ppu-types.h>
#include <sysutil/video.h>
#include <rsx/rsx.h>
#include <io/pad.h>

#define HOST_SIZE (32*1024*1024)
#define CB_SIZE   0x100000

/* 1 = parede, 0 = chao livre */
static const char *mapa[12] = {
    "111111111111",
    "100000100001",
    "101110101101",
    "101000000101",
    "101011110101",
    "100010000001",
    "111010111101",
    "100000100001",
    "101110101011",
    "101000001001",
    "100011100001",
    "111111111111"
};

static int parede(float x, float y) { return mapa[(int)y][(int)x] == '1'; }

static u32 cor(float luz, int noturna) {
    int v = (int)(255 * luz);
    if (noturna) return ((v / 5) << 16) | (v << 8) | (v / 5);
    v /= 3; /* sem a camera fica bem escuro */
    return (v << 16) | (v << 8) | v;
}

int main(void) {
    gcmContextData *ctx;
    videoState estado;
    videoResolution res;
    videoConfiguration cfg = {0};
    u32 *tela[2], offset;
    int i, x, y;

    void *host = memalign(1024*1024, HOST_SIZE);
        ctx = rsxInit(CB_SIZE, HOST_SIZE, host);

    videoGetState(0, 0, &estado);
    videoGetResolution(estado.displayMode.resolution, &res);
    int W = res.width, H = res.height;

    cfg.resolution = estado.displayMode.resolution;
    cfg.format = VIDEO_BUFFER_FORMAT_XRGB;
    cfg.aspect = estado.displayMode.aspect;
    cfg.pitch = W * 4;
    videoConfigure(0, &cfg, NULL, 0);
    gcmSetFlipMode(GCM_FLIP_VSYNC);

    for (i = 0; i < 2; i++) {
        tela[i] = (u32*)rsxMemalign(64, W * H * 4);
        rsxAddressToOffset(tela[i], &offset);
        gcmSetDisplayBuffer(i, offset, W * 4, W, H);
    }

    padInfo info;
    padData dados;
    ioPadInit(7);

    float px = 1.5f, py = 1.5f, ang = 0.0f;
    int cima = 0, baixo = 0, esq = 0, dir = 0, correr = 0;
    int noturna = 0, triAntes = 0, atual = 0;
    static int topo[1920];
    static u32 tom[1920];

    gcmResetFlipStatus();

    while (1) {
        ioPadGetInfo(&info);
        if (info.status[0]) {
            ioPadGetData(0, &dados);
            if (dados.len > 0) {
                if (dados.BTN_START) break;
                cima = dados.BTN_UP;    baixo = dados.BTN_DOWN;
                esq = dados.BTN_LEFT;   dir = dados.BTN_RIGHT;
                correr = dados.BTN_R1;
                if (dados.BTN_TRIANGLE && !triAntes) noturna = !noturna;
                triAntes = dados.BTN_TRIANGLE;
            }
        }

        if (esq) ang -= 0.04f;
        if (dir) ang += 0.04f;

        float passo = (cima - baixo) * (correr ? 0.08f : 0.04f);
        float nx = px + cosf(ang) * passo;
        float ny = py + sinf(ang) * passo;
        if (!parede(nx, py)) px = nx;
        if (!parede(px, ny)) py = ny;

        /* um raio por coluna */
        for (x = 0; x < W; x++) {
            float a = ang + ((float)x / W - 0.5f) * 1.05f;
            float cx = cosf(a), cy = sinf(a), d = 0.02f;
            while (d < 16.0f && !parede(px + cx * d, py + cy * d)) d += 0.02f;
            d *= cosf(a - ang);
            int alt = (int)(H / (d + 0.01f));
            if (alt > H) alt = H;
            topo[x] = (H - alt) / 2;
            float luz = 1.0f - d / (noturna ? 14.0f : 7.0f);
            tom[x] = cor(luz > 0 ? luz : 0, noturna);
        }

        u32 teto = cor(0.05f, noturna), chao = cor(0.15f, noturna);
        u32 *p = tela[atual];
        for (y = 0; y < H; y++)
            for (x = 0; x < W; x++)
                *p++ = y < topo[x] ? teto : (y < H - topo[x] ? tom[x] : chao);

        gcmSetFlip(ctx, atual);
        rsxFlushBuffer(ctx);
        gcmSetWaitFlip(ctx);
        while (gcmGetFlipStatus() != 0) usleep(200);
        gcmResetFlipStatus();
        atual = !atual;
    }

    ioPadEnd();
    return 0;
}
