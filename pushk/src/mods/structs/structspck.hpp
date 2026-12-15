#pragma once

#include <cstdint>

/**
 * @brief Runtime pack block descriptor.
 *
 * @details Holds pointers and sizes of the source block being packed
 *          and of the resulting output buffer. Filled by the operator
 *          (`VHPack81Operator::EnterPackProc`) and consumed by
 *          `VHPCK81Mgr` / `Pack81Huff`.
 */
struct sPck
{

    uint8_t *orig_src;       // Входные данные
    uint32_t orig_size;      // Размер входных данных
    uint16_t orig_skphdr;    //

    uint16_t rnt_part;    // MasterPart number

    uint32_t rnt_offs;    // Runtime offset
    uint8_t *rnt_src;     //
    uint16_t rnt_size;    //

    uint8_t *dst;       // Резльтат
    uint32_t dstsz;     // Размер результата в байтах
    uint32_t dstlim;    // Ограничение выходного размера
    uint32_t rbits;     // Размер результата в битах
};
