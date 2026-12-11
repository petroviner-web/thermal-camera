#pragma once
#include <xc.h>
#include <stdint.h>
#define TFT_BL_TRIS   TRISGbits.TRISG9
#define TFT_BL_LAT    LATGbits.LATG9
#define TFT_WR_LAT   LATDbits.LATD4
#define TFT_RD_LAT   LATDbits.LATD5
#define TFT_DC_LAT   LATDbits.LATD9
#define TFT_CS_LAT   LATDbits.LATD10
#define TFT_RST_LAT  LATDbits.LATD7

#define TFT_DATA_LAT LATE
#define TFT_DATA_TRIS TRISE

static inline void tft_bus_write(uint8_t v){
    uint32_t t = TFT_DATA_LAT;
    t = (t & ~0xFFu) | v;
    TFT_DATA_LAT = t;
    TFT_WR_LAT = 0; __asm__ volatile("nop; nop; nop;"); TFT_WR_LAT = 1;
}
static inline void tft_cmd(uint8_t c){ TFT_DC_LAT=0; TFT_CS_LAT=0; tft_bus_write(c); TFT_CS_LAT=1; TFT_DC_LAT=1; }
static inline void tft_data8(uint8_t d){ TFT_CS_LAT=0; tft_bus_write(d); TFT_CS_LAT=1; }
static inline void tft_data16(uint16_t d){ TFT_CS_LAT=0; TFT_DC_LAT=1; tft_bus_write(d>>8); tft_bus_write(d); TFT_CS_LAT=1; }
