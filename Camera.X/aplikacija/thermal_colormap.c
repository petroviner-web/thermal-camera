#include "thermal_colormap.h"
static inline uint16_t rgb565(uint8_t r,uint8_t g,uint8_t b){
    return ((r&0xF8)<<8) | ((g&0xFC)<<3) | (b>>3);
}
static uint16_t color_from_temp(float t){
    const float tmin = 20.0f, tmax = 40.0f;
    if (t < tmin) { t = tmin; }
    else if (t > tmax) { t = tmax; }

    float x = (t - tmin) / (tmax - tmin);
    uint8_t r = (x > 0.5f) ? (uint8_t)(510.0f * (x - 0.5f)) : 0;
    uint8_t g = (x < 0.5f) ? (uint8_t)(510.0f * x) : 255;
    uint8_t b = (x < 0.5f) ? 255 : (uint8_t)(510.0f * (1.0f - x));
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

void thermal_scale32x24_to_320x240(const float *to, uint16_t *fb){
    for(int y=0;y<240;y++){
        int sy=y/10;
        for(int x=0;x<320;x++){
            int sx=x/10;
            fb[y*320+x]=color_from_temp(to[sy*32+sx]);
        }
    }
}