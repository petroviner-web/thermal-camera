#include "definitions.h"
#include "MLX90640_I2C_Driver.h"
#include <stdint.h>
#include <stddef.h>

// slaveAddr o?ekuje 7-bitnu adresu (0x33 za MLX90640)
// Harmony PLIB I2C koristi Write/Read + IsBusy + ErrorGet.

int MLX90640_I2CRead(uint8_t slaveAddr, uint16_t startAddress,
                     uint16_t nWordsRead, uint16_t *data)
{
    uint8_t cmd[2];
    uint8_t buf[64]; // ?itamo u segmentima (max 32 re?i = 64B po iteraciji)
    size_t totalBytes = (size_t)nWordsRead * 2;
    size_t done = 0;
    uint16_t addr = startAddress;
    uint16_t *dst = data;

    while (done < totalBytes) {
        size_t chunk = totalBytes - done;
        if (chunk > sizeof(buf)) chunk = sizeof(buf);

        cmd[0] = (uint8_t)(addr >> 8);
        cmd[1] = (uint8_t)(addr & 0xFF);

        if (!I2C1_WriteRead(slaveAddr, cmd, 2, buf, chunk))
            return -1;
        while (I2C1_IsBusy());
        if (I2C1_ErrorGet() != I2C_ERROR_NONE)
            return -1;

        for (size_t i = 0; i < chunk/2; i++) {
            dst[i] = ((uint16_t)buf[2*i] << 8) | buf[2*i + 1];
        }
        dst  += (chunk/2);
        addr += (uint16_t)(chunk/2);
        done += chunk;
    }
    return 0;
}

// *** Ovo je potpis koji tra?i MLX90640_I2C_Driver.h ***
int MLX90640_I2CWrite(uint8_t slaveAddr, uint16_t writeAddress, uint16_t data)
{
    uint8_t w[4];
    w[0] = (uint8_t)(writeAddress >> 8);
    w[1] = (uint8_t)(writeAddress & 0xFF);
    w[2] = (uint8_t)(data >> 8);
    w[3] = (uint8_t)(data & 0xFF);

    if (!I2C1_Write(slaveAddr, w, 4))
        return -1;
    while (I2C1_IsBusy());
    return (I2C1_ErrorGet() == I2C_ERROR_NONE) ? 0 : -1;
}
