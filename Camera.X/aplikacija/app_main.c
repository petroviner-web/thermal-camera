/*#include "definitions.h"
#include "FreeRTOS.h"
#include "task.h"
#include "MLX90640_API.h"
#include <stdint.h>

#define MLX_ADDR 0x33

// double-buffer
static uint16_t fb0[320*240];
static uint16_t fb1[320*240];
static uint16_t *front = fb0;     // trenutno prikazano
static uint16_t *back  = fb1;     // u ovo pi?e kamera
static TaskHandle_t lcdTaskH = NULL;

// prototipi
void Backlight_ForceOn(void);
void ILI9341_TestRGB(void);

void ILI9341_Init(void);
void ILI9341_TestBars(void);
void ILI9341_PushFrameRGB565(const uint16_t *fb);
void thermal_scale32x24_to_320x240(const float *to, uint16_t *fb);
void I2C2_BUS_Handler(void)   { }
void I2C2_MASTER_Handler(void){ }

static void camTask(void *p){
    float To[32*24], Ta;
    uint16_t ee[832], frame[834];
    paramsMLX90640 params;

    MLX90640_DumpEE(MLX_ADDR, ee);
    MLX90640_ExtractParameters(ee, &params);
    MLX90640_SetChessMode(MLX_ADDR);
    MLX90640_SetRefreshRate(MLX_ADDR, 0x04); // ~8 Hz

    for(;;){
        MLX90640_GetFrameData(MLX_ADDR, frame);
        Ta = MLX90640_GetTa(frame, &params);
        MLX90640_CalculateTo(frame, &params, 0.95f, Ta, To);

        thermal_scale32x24_to_320x240(To, back);
        xTaskNotify(lcdTaskH, (uint32_t)(uintptr_t)back, eSetValueWithOverwrite);

        uint16_t *tmp = back; back = front; front = tmp; // swap
    }
}

static void lcdTask(void *p){
    ANSELE = 0; ANSELD &= ~(1<<2);
    ILI9341_Init();
  
    ILI9341_TestBars();
    vTaskDelay(pdMS_TO_TICKS(200));
    for(;;){
        uint32_t ptr = 0;
        xTaskNotifyWait(0, 0, &ptr, portMAX_DELAY);
        ILI9341_PushFrameRGB565((const uint16_t*)(uintptr_t)ptr);
    }
}

int main(void){
    SYS_Initialize(NULL);

    LATDSET = (1<<4)|(1<<5)|(1<<7)|(1<<9)|(1<<10);
    LATECLR = 0xFF;
 Backlight_ForceOn();
    ILI9341_Init();
    ILI9341_TestRGB();
    ILI9341_TestBars();

    xTaskCreate(camTask, "cam", 4096, NULL, 3, NULL);
    xTaskCreate(lcdTask, "lcd", 2048, NULL, 2, &lcdTaskH);
    vTaskStartScheduler();
    while(1){}
}
*/
#include "FreeRTOS.h"
#include "task.h"
#include "definitions.h"

// prototip iz ili9341_parallel.c
//void ILI9341_SmokeTest(void);
void MLX_Start_1fpsTask(void);
 
int main(void)
{
    SYS_Initialize(NULL);
     __builtin_disable_interrupts();
   MLX_Start_1fpsTask(); 
   vTaskStartScheduler();
       // da ni?ta ne smeta testu
    //ILI9341_SmokeTest();              // >>> ovo treba da oboji ekran
    while (1) { }                     // ostani ovde
}
