#ifndef ILI9341_PARALLEL_H
#define ILI9341_PARALLEL_H

void ILI9341_Init(void);
void ILI9341_TestBars(void);
void ILI9341_PushFrameRGB565(const uint16_t *fb);

#endif
