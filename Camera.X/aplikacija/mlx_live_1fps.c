#include <stdint.h>
#include <math.h>
#include "FreeRTOS.h"
#include "task.h"
#include "MLX90640_API.h"

// ako ve? ima? svoj header za ILI9341, uklju?i njega.
// U suprotnom, samo ostavi ove prototipe:
void ILI9341_Init(void);
void ILI9341_PushFrameRGB565(const uint16_t *fb);

// --- konfiguracija ---
#define MLX_ADDR        0x33
#define LCD_W           320
#define LCD_H           240
#define SRC_W           32
#define SRC_H           24
#define SCALE           10      // 32*10=320, 24*10=240

// framebuffer 320x240 (RGB565)
static uint16_t fb[LCD_W*LCD_H];
// temperature buffer 32x24
static float To[SRC_W*SRC_H];

// mala paleta sa linearnom interpolacijom u RGB565
static inline uint16_t lerp565(uint16_t c0, uint16_t c1, float t)
{
    int r0=(c0>>11)&0x1F, g0=(c0>>5)&0x3F, b0=c0&0x1F;
    int r1=(c1>>11)&0x1F, g1=(c1>>5)&0x3F, b1=c1&0x1F;
    int r=r0 + (int)((r1-r0)*t + 0.5f);
    int g=g0 + (int)((g1-g0)*t + 0.5f);
    int b=b0 + (int)((b1-b0)*t + 0.5f);
    return (uint16_t)((r<<11) | (g<<5) | b);
}

static uint16_t temp_to_color(float t, float tmin, float tmax)
{
    if (t < tmin) t = tmin;
    if (t > tmax) t = tmax;
    float x = (t - tmin) / (tmax - tmin + 1e-6f);

    // 7 boja ? 6 segmenata (blue ? cyan ? green ? yellow ? red ? white)
    static const uint16_t pal[] = {
        0x0010, // very dark blue
        0x001F, // blue
        0x07FF, // cyan
        0x07E0, // green
        0xFFE0, // yellow
        0xF800, // red
        0xFFFF  // white
    };
    const int segs = (int)(sizeof(pal)/sizeof(pal[0])) - 1; // 6
    float s = x * segs;
    int   i = (int)s; if (i < 0) i = 0; if (i > segs-1) i = segs-1;
    float f = s - i;
    return lerp565(pal[i], pal[i+1], f);
}

// popuni blok 10x10 jednom bojom
static inline void put_block10x10(int cx, int cy, uint16_t c)
{
    int x0 = cx * SCALE;
    int y0 = cy * SCALE;
    for (int y = y0; y < y0 + SCALE; y++) {
        uint16_t *row = &fb[y * LCD_W + x0];
        for (int x = 0; x < SCALE; x++) row[x] = c;
    }
}
static void mlx_task_1fps(void *arg)
{
    paramsMLX90640 params;
    uint16_t ee[832], frame[834];
    
    ILI9341_Init();

    MLX90640_DumpEE(MLX_ADDR, ee);
    MLX90640_ExtractParameters(ee, &params);
    MLX90640_SetChessMode(MLX_ADDR);
    MLX90640_SetRefreshRate(MLX_ADDR, 0x01); // 1 Hz

    for (;;)
    {
        MLX90640_GetFrameData(MLX_ADDR, frame);
        float Ta = MLX90640_GetTa(frame, &params);
        MLX90640_CalculateTo(frame, &params, 0.95f, Ta, To);

        float tmin=1e9f, tmax=-1e9f;
        for (int i=0;i<SRC_W*SRC_H;i++){ float t=To[i]; if(t<tmin)tmin=t; if(t>tmax)tmax=t; }
        if (tmax - tmin < 5.0f) tmax = tmin + 5.0f;

        for (int y=0;y<SRC_H;y++)
            for (int x=0;x<SRC_W;x++)
                put_block10x10(x,y,temp_to_color(To[y*SRC_W+x], tmin, tmax));

        ILI9341_PushFrameRGB565(fb);

        vTaskDelay(pdMS_TO_TICKS(1000)); // 1 fps
    }
}
void MLX_Start_1fpsTask(void)
{
    xTaskCreate(mlx_task_1fps, "mlx1fps", 4096, NULL, 2, NULL);
}
// Jednostavan, blokiraju?i 1 fps loop (pozvati iz main-a ili iz RTOS task-a)
void MLX_Show_1fps_Loop(void)
{
    paramsMLX90640 params;
    uint16_t ee[832];
    uint16_t frame[834];

    // LCD init (pretpostavka: backlight ve? upaljen)
    ILI9341_Init();

    // MLX init
    MLX90640_DumpEE(MLX_ADDR, ee);
    MLX90640_ExtractParameters(ee, &params);
    MLX90640_SetChessMode(MLX_ADDR);
    MLX90640_SetRefreshRate(MLX_ADDR, 0x01); // 1 Hz

    for (;;)
    {
        // 1) Uzmi frame i konvertuj u temperature
        MLX90640_GetFrameData(MLX_ADDR, frame);
        float Ta = MLX90640_GetTa(frame, &params);
        MLX90640_CalculateTo(frame, &params, 0.95f, Ta, To);

        // 2) Na?i min/max da rastegnemo paletu (uz minimalni raspon 5°C)
        float tmin =  1e9f, tmax = -1e9f;
        for (int i = 0; i < SRC_W*SRC_H; i++) {
            float t = To[i];
            if (t < tmin) tmin = t;
            if (t > tmax) tmax = t;
        }
        if (tmax - tmin < 5.0f) tmax = tmin + 5.0f;

        // 3) Upscale 32x24 ? 320x240 u fb
        for (int y = 0; y < SRC_H; y++) {
            for (int x = 0; x < SRC_W; x++) {
                uint16_t col = temp_to_color(To[y*SRC_W + x], tmin, tmax);
                put_block10x10(x, y, col);
            }
        }

        // 4) Po?alji na ekran
        ILI9341_PushFrameRGB565(fb);

        // 5) Pauza ~1s za 1 fps (bez RTOS-a)
        // Ako koristi? FreeRTOS, zameni sa vTaskDelay(pdMS_TO_TICKS(1000));
        for (volatile uint32_t d=0; d< (100000000u/20u); d++) __asm__ volatile("nop");
    }
}
