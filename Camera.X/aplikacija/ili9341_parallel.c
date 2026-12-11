/*#include "tft_pins.h"
#include "FreeRTOS.h"
#include "task.h"
#include <xc.h>
#define BL_ACTIVE_LOW   1   // stavi 1 ako se upali na RD2=LOW, ina?e 0
#define BL_OPEN_DRAIN   1   // stavi 1 ako taj pin o?ekuje open-drain (?esto za ?LED? K?)

// --- BACKLIGHT PWM: OC3 -> RD2 ----------------------------------------------
static void Backlight_PWM_Init_OC3(uint32_t freq_hz, uint8_t duty_percent)
{
    if (duty_percent > 100) duty_percent = 100;

    // PPS: mapiraj OC3 na RD2
    SYSKEY = 0x00000000;
    SYSKEY = 0xAA996655; SYSKEY = 0x556699AA;
    CFGCONbits.IOLOCK = 0;

    RPD2R = 0b1011;              // OC3 funkcija (na MZ-EF je 0b1011)

    CFGCONbits.IOLOCK = 1;
    SYSKEY = 0x00000000;

    TRISDbits.TRISD2 = 0;        // RD2 kao izlaz (PWM)

    // Timer2 za PWM nosiocu
    T2CON = 0; TMR2 = 0;
    uint32_t pbclk = 100000000u; // prilagodi ako ti PBCLK nije 100 MHz
    PR2 = (pbclk / freq_hz) - 1; // npr. za 20 kHz

    // OC3 edge-aligned PWM, izvor Timer2
    OC3CON = 0;
    uint32_t dc = ((PR2 + 1) * duty_percent) / 100;
    OC3R  = dc;
    OC3RS = dc;
    OC3CONbits.OCTSEL = 0;       // Timer2
    OC3CONbits.OCM = 0b110;      // PWM mode
    OC3CONbits.ON = 1;

    T2CONbits.ON = 1;
}

static inline void Backlight_Set(uint8_t duty_percent)
{
    if (duty_percent > 100) duty_percent = 100;
    OC3RS = ((PR2 + 1) * duty_percent) / 100;
}
// ---------------------------------------------------------------------------

static void set_addr(uint16_t x0,uint16_t y0,uint16_t x1,uint16_t y1){
    tft_cmd(0x2A); tft_data16(x0); tft_data16(x1);
    tft_cmd(0x2B); tft_data16(y0); tft_data16(y1);
    tft_cmd(0x2C);
}

void ILI9341_Init(void){
    TFT_DATA_TRIS &= ~0xFF;       // RE0..RE7 out
    TFT_WR_LAT=1; TFT_RD_LAT=1; TFT_CS_LAT=1; TFT_DC_LAT=1;

    TFT_RST_LAT=0; vTaskDelay(pdMS_TO_TICKS(10)); TFT_RST_LAT=1;
    vTaskDelay(pdMS_TO_TICKS(120));

    tft_cmd(0x01); vTaskDelay(pdMS_TO_TICKS(5));
    tft_cmd(0x28);
    tft_cmd(0xCF); tft_data8(0x00); tft_data8(0xC1); tft_data8(0x30);
    tft_cmd(0xED); tft_data8(0x64); tft_data8(0x03); tft_data8(0x12); tft_data8(0x81);
    tft_cmd(0xE8); tft_data8(0x85); tft_data8(0x10); tft_data8(0x7A);
    tft_cmd(0xC0); tft_data8(0x26);
    tft_cmd(0xC1); tft_data8(0x11);
    tft_cmd(0x36); tft_data8(0x28);     // MX + BGR (landscape)
    tft_cmd(0x3A); tft_data8(0x55);     // RGB565
    tft_cmd(0xB1); tft_data8(0x00); tft_data8(0x1B);
    tft_cmd(0xF2); tft_data8(0x00);
    tft_cmd(0x26); tft_data8(0x01);
    tft_cmd(0x11); vTaskDelay(pdMS_TO_TICKS(120));
    tft_cmd(0x29);

    // >>> upali pozadinsko osvetljenje preko OC3 na RD2
    Backlight_PWM_Init_OC3(20000, 100);   // 20 kHz, 100% svetlo
    // kasnije mo?e? smanjiti: Backlight_Set(50);
}

void ILI9341_PushFrameRGB565(const uint16_t *fb){ // 320x240
    set_addr(0,0,319,239);
    TFT_CS_LAT=0; TFT_DC_LAT=1;
    for (uint32_t i=0;i<320UL*240UL;i++){ uint16_t p=fb[i]; tft_bus_write(p>>8); tft_bus_write(p); }
    TFT_CS_LAT=1;
}

void ILI9341_TestBars(void){
    static uint16_t c[6]={0xF800,0x07E0,0x001F,0xFFE0,0xF81F,0x07FF};
    uint16_t fb[320*240];
    for(int y=0;y<240;y++){
        uint16_t col=c[(y/40)%6];
        for(int x=0;x<320;x++) fb[y*320+x]=col;
    }
    ILI9341_PushFrameRGB565(fb);
}
*/
// ili9341_parallel.c
/*#include "tft_pins.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdint.h>
#include <xc.h>

/
 * ostavi 1. Ako se pali na logi?ku VISOKU, stavi 0. */
/*
#define BL_ACTIVE_LOW  1

// -----------------------------------------------------------------------------
// Mali pomo?ni delay (koristi FreeRTOS)
static inline void lcd_delay_ms(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }

// Brzi upis 16-bit pixela na 8-bit paralelnu magistralu
static inline void tft_write16(uint16_t c)
{
    tft_bus_write((uint8_t)(c >> 8));
    tft_bus_write((uint8_t)(c & 0xFF));
}

// Postavi prozor za pisanje
static void set_addr(uint16_t x0,uint16_t y0,uint16_t x1,uint16_t y1)
{
    tft_cmd(0x2A); tft_data16(x0); tft_data16(x1); // Column address set
    tft_cmd(0x2B); tft_data16(y0); tft_data16(y1); // Row address set
    tft_cmd(0x2C);                                 // Memory write
}

// -----------------------------------------------------------------------------
// BACKLIGHT ? jednostavno "force ON" na RD2 (bez PWM-a, ?isto da sija)
void Backlight_ForceOn(void)
{
    // Osiguraj da je pin digitalni izlaz
#ifdef ANSELDbits
    ANSELDbits.ANSD2 = 0;
#endif
    TRISDbits.TRISD2 = 0;

#if BL_ACTIVE_LOW
    LATDbits.LATD2 = 0;   // aktivno nisko ? upali
#else
    LATDbits.LATD2 = 1;   // aktivno visoko ? upali
#endif
}

// -----------------------------------------------------------------------------
// Minimalni ILI9341 init (paralelni 8-bit, RGB565, landscape 320x240)
void ILI9341_Init(void)
{
    // RE0..RE7 = data bus kao izlaz
    TFT_DATA_TRIS &= (uint32_t)~0xFFu;

    // Digne kontrolne signale u IDLE
    TFT_WR_LAT = 1;  // WR idle high
    TFT_RD_LAT = 1;  // RD idle high
    TFT_CS_LAT = 1;  // CS de-assert
    TFT_DC_LAT = 1;  // D/C default data

    // Hard reset
    TFT_RST_LAT = 0; lcd_delay_ms(10);
    TFT_RST_LAT = 1; lcd_delay_ms(120);

    // Soft reset
    tft_cmd(0x01); lcd_delay_ms(5);

    // Display OFF tokom pode?avanja
    tft_cmd(0x28);

    // (Ovo su tipi?na pode?avanja ? dovoljno za sliku)
    tft_cmd(0xCF); tft_data8(0x00); tft_data8(0xC1); tft_data8(0x30);
    tft_cmd(0xED); tft_data8(0x64); tft_data8(0x03); tft_data8(0x12); tft_data8(0x81);
    tft_cmd(0xE8); tft_data8(0x85); tft_data8(0x10); tft_data8(0x7A);

    tft_cmd(0xC0); tft_data8(0x26);     // Power Control 1
    tft_cmd(0xC1); tft_data8(0x11);     // Power Control 2

    tft_cmd(0x36); tft_data8(0x28);     // MADCTL: MX + BGR (landscape)
    tft_cmd(0x3A); tft_data8(0x55);     // Pixel format = 16-bit (RGB565)

    tft_cmd(0xB1); tft_data8(0x00); tft_data8(0x1B); // Frame rate
    tft_cmd(0xF2); tft_data8(0x00);                  // 3Gamma off
    tft_cmd(0x26); tft_data8(0x01);                  // Gamma set

    tft_cmd(0x11); lcd_delay_ms(120);  // Sleep out
    tft_cmd(0x29);                     // Display ON
    lcd_delay_ms(10);
}
/
// Popuni ceo ekran jednom bojom ? bez ikakvog velikog buffera
void ILI9341_FillColor(uint16_t color)
{
    set_addr(0,0,319,239);
    TFT_CS_LAT = 0; TFT_DC_LAT = 1;
    for (uint32_t i = 0; i < (320UL*240UL); i++) tft_write16(color);
    TFT_CS_LAT = 1;
}

// Kratak RGB test: crvena ? zelena ? plava
void ILI9341_TestRGB(void)
{
    ILI9341_FillColor(0xF800); lcd_delay_ms(400); // red
    ILI9341_FillColor(0x07E0); lcd_delay_ms(400); // green
    ILI9341_FillColor(0x001F); lcd_delay_ms(400); // blue
}

// Vertikalne trake (6 boja), bez frame buffera
void ILI9341_TestBars(void)
{
    static const uint16_t col[6] = {0xF800,0x07E0,0x001F,0xFFE0,0xF81F,0x07FF};
    int bar_w = 320/6;

    for (int i = 0; i < 6; i++) {
        int x0 = i * bar_w;
        int x1 = (i == 5) ? 319 : (x0 + bar_w - 1);
        uint32_t pixels = (uint32_t)(x1 - x0 + 1) * 240;

        set_addr((uint16_t)x0, 0, (uint16_t)x1, 239);
        TFT_CS_LAT = 0; TFT_DC_LAT = 1;
        for (uint32_t p = 0; p < pixels; p++) tft_write16(col[i]);
        TFT_CS_LAT = 1;
    }
}

// (opciono) Slanje celog frejma ako ga nekad bude? imao
void ILI9341_PushFrameRGB565(const uint16_t *fb) // 320x240
{
    set_addr(0,0,319,239);
    TFT_CS_LAT = 0; TFT_DC_LAT = 1;
    for (uint32_t i = 0; i < (320UL*240UL); i++) tft_write16(fb[i]);
    TFT_CS_LAT = 1;
}
*/
/*
#include "tft_pins.h"
#include <xc.h>
#include <stdint.h>

// --- grubi delay bez RTOS-a (CoreTimer ~100MHz / 2) ---
static void delay_ms(uint32_t ms) {
    uint32_t ticks = (100000000u/2u)/1000u * ms; // prilagodi ako PBCLK nije 100MHz
    _CP0_SET_COUNT(0);
    while ((_CP0_GET_COUNT()) < (int)ticks) {;}
}

// Forsiraj backlight: RD2 kao izlaz i nivo
static void bl_force_on(void) {
    ANSELD &= ~(1u<<2);          // digitalno
    TRISDbits.TRISD2 = 0;        // izlaz
    LATDbits.LATD2  = 0;         // << LED- na 0 = sija (ako ne sija, probaj 1)
}

// Minimalni ILI9341 init
static void ili9341_min_init(void) {
    TFT_DATA_TRIS &= ~0xFF;      // RE0..RE7 out
    TFT_WR_LAT=1; TFT_RD_LAT=1; TFT_CS_LAT=1; TFT_DC_LAT=1;

    TFT_RST_LAT=0; delay_ms(10); TFT_RST_LAT=1; delay_ms(120);

    tft_cmd(0x01); delay_ms(5);      // SW reset
    tft_cmd(0x11); delay_ms(120);    // Sleep out
    tft_cmd(0x3A); tft_data8(0x55);  // 16bpp
    tft_cmd(0x36); tft_data8(0x28);  // MX + BGR (landscape)
    tft_cmd(0x29); delay_ms(10);     // Display ON
}

// Puni ceo ekran jednom bojom (RGB565)
static void ili9341_fill(uint16_t color) {
    // adresni opseg 240x320 (portret) ? na? landscape i dalje radi
    tft_cmd(0x2A); tft_data16(0); tft_data16(239);
    tft_cmd(0x2B); tft_data16(0); tft_data16(319);
    tft_cmd(0x2C);                // Memory Write

    TFT_CS_LAT = 0; TFT_DC_LAT = 1;
    for (uint32_t i=0; i<240UL*320UL; i++) {
        tft_bus_write(color >> 8);
        tft_bus_write(color & 0xFF);
    }
    TFT_CS_LAT = 1;
}

// Javni ?smoke test? koji zove? iz main-a
void ILI9341_SmokeTest(void) {
    bl_force_on();               // upali pozadinsko
    ili9341_min_init();          // najkra?i init

    // treptaj par boja da NE mo?e da se ne primeti :)
    for (int k=0; k<3; k++) {
        ili9341_fill(0xF800);    // crvena
        delay_ms(500);
        ili9341_fill(0x07E0);    // zelena
        delay_ms(500);
        ili9341_fill(0x001F);    // plava
        delay_ms(500);
    }
    // ostavi ekran u belom
    ili9341_fill(0xFFFF);
}
*/
#include "tft_pins.h"
#include <xc.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"

 

// --- lokalni delay bez RTOS-a (CoreTimer) ---
static void lcd_delay_ms(uint32_t ms)
{
    // SYSCLK/2 je ulaz za CP0 broja?; prilagodi ako ti je druga?iji clock
    uint32_t ticks = (100000000u/2u)/1000u * ms;  // za SYSCLK=200 MHz ? CP0=100 MHz
    _CP0_SET_COUNT(0);
    while ((uint32_t)_CP0_GET_COUNT() < ticks) {;}
}

// --- opcija: forsiraj pozadinsko svetlo na RD2 (aktivno-nisko) ---
static void bl_force_on(void)
{
    ANSELD &= ~(1u<<2);          // RD2 digitalno
    TRISDbits.TRISD2 = 0;        // izlaz
    LATDbits.LATD2  = 0;         // LED- = 0 ? sija (ako je obrnuto, stavi 1)
}

// Minimalna, stabilna ILI9341 inicijalizacija za 8-bit paralelu, RGB565, landscape+BGR
void ILI9341_Init(void)
{
    // 8-bit data bus (RE0..RE7) kao izlaz + podigni kontrolne linije
    TFT_DATA_TRIS &= ~0xFF;      // data bus out
    TFT_WR_LAT = 1;
    TFT_RD_LAT = 1;
    TFT_CS_LAT = 1;
    TFT_DC_LAT = 1;

    // upali pozadinu (ili zameni sa svojim PWM-om ako koristi? OC3)
    bl_force_on();
    // Backlight_PWM_Init_OC3(20000, 80);  // ako koristi? PWM, odkomentari?i i ukloni bl_force_on()

    // hard reset
    TFT_RST_LAT = 0; lcd_delay_ms(10);
    TFT_RST_LAT = 1; lcd_delay_ms(120);

    // sekvenca (provereno radi sa ILI9341)
    tft_cmd(0x01);                      // SW reset
    lcd_delay_ms(5);
    tft_cmd(0x28);                      // Display OFF

    tft_cmd(0xCF); tft_data8(0x00); tft_data8(0xC1); tft_data8(0x30);
    tft_cmd(0xED); tft_data8(0x64); tft_data8(0x03); tft_data8(0x12); tft_data8(0x81);
    tft_cmd(0xE8); tft_data8(0x85); tft_data8(0x10); tft_data8(0x7A);
    tft_cmd(0xC0); tft_data8(0x26);     // Power control
    tft_cmd(0xC1); tft_data8(0x11);     // Power control
    tft_cmd(0x36); tft_data8(0x28);     // MADCTL: MX + BGR (landscape)
    tft_cmd(0x3A); tft_data8(0x55);     // 16-bit/pixel (RGB565)
    tft_cmd(0xB1); tft_data8(0x00); tft_data8(0x1B);   // Frame rate
    tft_cmd(0xF2); tft_data8(0x00);     // 3Gamma disable
    tft_cmd(0x26); tft_data8(0x01);     // Gamma curve
    tft_cmd(0x11);                      // Sleep OUT
    lcd_delay_ms(120);
    tft_cmd(0x29);                      // Display ON
    lcd_delay_ms(10);
}
static inline void set_addr(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    // Column address set
    tft_cmd(0x2A);
    tft_data16(x0);
    tft_data16(x1);

    // Page address set
    tft_cmd(0x2B);
    tft_data16(y0);
    tft_data16(y1);

    // Memory write
    tft_cmd(0x2C);
}

void ILI9341_PushFrameRGB565(const uint16_t *fb){ // 320x240
    set_addr(0,0,319,239);
    TFT_CS_LAT=0; TFT_DC_LAT=1;
    for (uint32_t i=0;i<320UL*240UL;i++){ uint16_t p=fb[i]; tft_bus_write(p>>8); tft_bus_write(p); }
    TFT_CS_LAT=1;
}

 