#include "vhpack81crc32.hpp"

/** */
uint32_t VHPack81CRC32::CalcStep(uint32_t crc, uint8_t bval)
{
    crc ^= bval;
    for (int i = 0; i < 8; i++)
        crc = (crc >> 1) ^ (POLYNOMIAL & -(crc & 1));
    return crc;
}

/** */
uint32_t VHPack81CRC32::CalcBlockCRC32(const uint8_t *data, size_t len, uint32_t crc)
{
    for (size_t i = 0; i < len; i++)
    {
        crc = CalcStep(crc, data[i]);
    }
    return ~crc;
}
