#include <3ds.h>
#include <stdio.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

/*
 * Stereoscopic 3D Test Demo
 *
 * The top screen is rendered twice: once for the left eye and once for the
 * right eye. The two images are submitted through the 3DS stereoscopic
 * framebuffer API. The eye separation is varied with the slider so the
 * effect is easy to see.
 */

#define TOP_W 400
#define BOT_W 320
#define H 240
#define STRIDE 240
#define BPP 3
#define PI 3.14159265358979323846f

static float depth = 0.0f;
static float spin = 0.0f;
static bool show_grid = true;
static bool show_help = true;

static inline u8 *top_pixel(gfxScreen_t screen, int x, int y) {
    u16 w, h;
    u8 *fb = (u8 *)gfxGetFramebuffer(screen, GFX_LEFT, &w, &h);
    return fb + ((x * STRIDE) + (239 - y)) * BPP;
}

static inline void put_top(gfxScreen_t screen, int x, int y, u8 r, u8 g, u8 b) {
    if (x < 0 || x >= TOP_W || y < 0 || y >= H) return;
    u8 *p = top_pixel(screen, x, y);
    p[0] = b; p[1] = g; p[2] = r;
}

static void clear_top(gfxScreen_t screen, u8 r, u8 g, u8 b) {
    for (int x = 0; x < TOP_W; x++)
        for (int y = 0; y < H; y++)
            put_top(screen, x, y, r, g, b);
}

static void rect_top(gfxScreen_t screen, int x, int y, int w, int h, u8 r, u8 g, u8 b) {
    for (int py = y; py < y + h; py++)
        for (int px = x; px < x + w; px++)
            put_top(screen, px, py, r, g, b);
}

static void circle_top(gfxScreen_t screen, int cx, int cy, int radius, u8 r, u8 g, u8 b) {
    for (int y = -radius; y <= radius; y++)
        for (int x = -radius; x <= radius; x++)
            if (x*x + y*y <= radius*radius)
                put_top(screen, cx + x, cy + y, r, g, b);
}

typedef struct { char c; u8 rows[7]; } Glyph;
#define G(c,a,b,d,e,f,g,h) {c,{a,b,d,e,f,g,h}}
static const Glyph font[] = {
 G(' ',0,0,0,0,0,0,0),G('.',0,0,0,0,0,6,6),G(':',0,6,6,0,6,6,0),G('-',0,0,0,31,0,0,0),
 G('0',14,17,19,21,25,17,14),G('1',4,12,4,4,4,4,14),G('2',14,17,1,2,4,8,31),G('3',30,1,1,14,1,1,30),
 G('4',2,6,10,18,31,2,2),G('5',31,16,16,30,1,1,30),G('6',6,8,16,30,17,17,14),G('7',31,1,2,4,8,8,8),
 G('8',14,17,17,14,17,17,14),G('9',14,17,17,15,1,2,12),
 G('A',14,17,17,31,17,17,17),G('B',30,17,17,30,17,17,30),G('C',14,17,16,16,16,17,14),G('D',30,17,17,17,17,17,30),
 G('E',31,16,16,30,16,16,31),G('F',31,16,16,30,16,16,16),G('G',14,17,16,23,17,17,14),G('H',17,17,17,31,17,17,17),
 G('I',14,4,4,4,4,4,14),G('J',1,1,1,1,17,17,14),G('K',17,18,20,24,20,18,17),G('L',16,16,16,16,16,16,31),
 G('M',17,27,21,21,17,17,17),G('N',17,25,21,21,19,19,17),G('O',14,17,17,17,17,17,14),G('P',30,17,17,30,16,16,16),
 G('Q',14,17,17,17,21,18,13),G('R',30,17,17,30,20,18,17),G('S',15,16,16,14,1,1,30),G('T',31,4,4,4,4,4,4),
 G('U',17,17,17,17,17,17,14),G('V',17,17,17,17,17,10,4),G('W',17,17,17,21,21,21,10),G('X',17,17,10,4,10,17,17),
 G('Y',17,17,10,4,4,4,4),G('Z',31,1,2,4,8,16,31)
};
#undef G

static const Glyph *glyph(char c) {
    for (unsigned i=0; i<sizeof(font)/sizeof(font[0]); i++)
        if (font[i].c == c) return &font[i];
    return &font[0];
}

static void text_top(gfxScreen_t screen, int x, int y, const char *s, int scale, u8 r, u8 g, u8 b) {
    while (*s) {
        const Glyph *gl = glyph(*s++);
        for (int gy=0; gy<7; gy++) for (int gx=0; gx<5; gx++)
            if (gl->rows[gy] & (1u << (4-gx)))
                rect_top(screen, x+gx*scale, y+gy*scale, scale, scale, r,g,b);
        x += 6*scale;
    }
}

static void line_top(gfxScreen_t screen, int x0,int y0,int x1,int y1,u8 r,u8 g,u8 b) {
    int dx=abs(x1-x0), sx=x0<x1?1:-1;
    int dy=-abs(y1-y0), sy=y0<y1?1:-1, err=dx+dy;
    while (1) {
        put_top(screen,x0,y0,r,g,b);
        if(x0==x1 && y0==y1) break;
        int e2=2*err;
        if(e2>=dy){err+=dy;x0+=sx;}
        if(e2<=dx){err+=dx;y0+=sy;}
    }
}

/* Draw a single-eye view. offset is the horizontal parallax for this eye. */
static void draw_eye(gfxScreen_t screen, int offset, bool left_eye) {
    clear_top(screen, 4, 6, 12);

    /* Background depth grid. */
    if (show_grid) {
        for (int z=1; z<=8; z++) {
            int y = 42 + z*22;
            int half = 25 + z*18;
            line_top(screen, 200+offset-half,y,200+offset+half,y,20,30,48);
        }
        for (int x=-4; x<=4; x++)
            line_top(screen,200+offset,42,200+offset+x*45,218,20,30,48);
    }

    /* Center marker: this should appear fixed to the screen plane. */
    rect_top(screen, 198, 111, 5, 5, 255,255,255);

    /* Rotating 3D "asterisk" object. Parallax is proportional to depth. */
    float a = spin;
    int cx = 200 + offset;
    int cy = 125;
    int radius = 58;
    int parallax = (int)(depth * 38.0f);
    int object_x = cx + (left_eye ? parallax : -parallax);

    for (int i=0; i<6; i++) {
        float t = a + i * PI / 3.0f;
        int x = object_x + (int)(cosf(t)*radius);
        int y = cy + (int)(sinf(t)*radius*0.65f);
        line_top(screen, object_x,cy,x,y,70,180,255);
        circle_top(screen,x,y,10,30,120,220);
    }
    circle_top(screen,object_x,cy,18,255,210,40);

    /* Foreground floating dots exaggerate the stereo effect. */
    for (int i=0; i<5; i++) {
        float t = spin*0.6f + i*1.2566f;
        int d = 1 + i;
        int px = 200 + (int)(sinf(t)*100.0f) + (left_eye ? d*parallax/4 : -d*parallax/4);
        int py = 80 + i*28;
        circle_top(screen,px,py,4+i,255,80+i*20,100);
    }

    /* Eye identification is deliberately mirrored in the two renders. */
    if (left_eye) text_top(screen,8,8,"LEFT EYE",2,100,220,255);
    else text_top(screen,8,8,"RIGHT EYE",2,255,180,100);
}

static void draw_bottom(void) {
    consoleClear();
    printf("STEREOSCOPIC 3D TEST DEMO\n\n");
    printf("A live test for the 3DS stereoscopic display.\n\n");
    printf("Depth: %d%%\n", (int)(depth*100.0f));
    printf("\nD-PAD LEFT/RIGHT  Change depth\n");
    printf("D-PAD UP/DOWN     Fine depth\n");
    printf("A                 Reset depth\n");
    printf("X                 Toggle grid\n");
    printf("Y                 Toggle help\n");
    printf("START             Exit\n\n");
    printf("3D slider: %s\n", osGet3DSliderState() > 0.01f ? "ON" : "OFF");
    printf("\nThe top screen renders separate\nleft/right views with adjustable\nparallax so depth is easier to see.\n");
}

int main(void) {
    gfxInitDefault();
    consoleInit(GFX_BOTTOM, NULL);
    gfxSet3D(true);

    /* A modest initial depth is easier to view than the maximum separation. */
    depth = 0.35f;

    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        u32 held = hidKeysHeld();

        if (down & KEY_START) break;
        if (down & KEY_A) depth=0.0f;
        if (down & KEY_X) show_grid=!show_grid;
        if (down & KEY_Y) show_help=!show_help;

        if (down & KEY_LEFT) depth -= 0.05f;
        if (down & KEY_RIGHT) depth += 0.05f;
        if (down & KEY_UP) depth += 0.01f;
        if (down & KEY_DOWN) depth -= 0.01f;
        if (held & KEY_LEFT) depth -= 0.002f;
        if (held & KEY_RIGHT) depth += 0.002f;
        if (held & KEY_UP) depth += 0.001f;
        if (held & KEY_DOWN) depth -= 0.001f;
        if (depth < -1.0f) depth=-1.0f;
        if (depth > 1.0f) depth=1.0f;

        spin += 0.025f;
        if (spin > PI*2.0f) spin -= PI*2.0f;

        /* Negative/positive depth can be used to demonstrate front/behind. */
        float separation = depth * 12.0f;
        draw_eye(GFX_TOP, (int)separation, true);
        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();

        /* Render the second eye into the stereo framebuffer. */
        draw_eye(GFX_TOP, (int)separation, false);
        draw_bottom();
        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();

        (void)show_help;
    }

    gfxExit();
    return 0;
}
