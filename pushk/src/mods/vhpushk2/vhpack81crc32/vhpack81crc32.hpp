#pragma once

#include <cstddef>
#include <cstdint>

/**
 * @brief Stateless CRC32 (IEEE 802.3) calculator for PUSHK data blocks.
 *
 * Bitwise implementation ported from VHRLE7bCRC32 (vhlibrle7b library).
 * The class is non-instantiable: all computation is done by static
 * methods over a raw (unfinalised) CRC state.
 */
class VHPack81CRC32
{
  public:
    /** @brief Initial raw CRC state and final xor value. */
    static constexpr uint32_t DEF_INIT_VAL = 0xFFFFFFFFu;

    /** @brief Reflected CRC32 polynomial (IEEE 802.3). */
    static constexpr uint32_t POLYNOMIAL = 0xEDB88320u;

    // Non-instantiable: static methods only
    VHPack81CRC32() = delete;
    VHPack81CRC32(const VHPack81CRC32 &) = delete;
    VHPack81CRC32 &operator=(const VHPack81CRC32 &) = delete;
    VHPack81CRC32(VHPack81CRC32 &&) = delete;
    VHPack81CRC32 &operator=(VHPack81CRC32 &&) = delete;

    /**
     * @brief Advances the raw CRC state by one byte.
     * @param crc Raw (unfinalised) CRC state: DEF_INIT_VAL before the
     *            first byte, result of the previous CalcStep afterwards.
     *            Not a finalised CRC value.
     * @param bval Next data byte.
     * @return Next raw CRC state. Finalise with ~crc once all bytes
     *         are consumed.
     */
    static uint32_t CalcStep(uint32_t crc, uint8_t bval);

    /**
     * @brief Calculates CRC32 for a block of data.
     * @param data Pointer to the data buffer. Must not be nullptr
     *             when len > 0; not dereferenced when len == 0.
     * @param len Size of the data buffer in bytes.
     * @param crc Initial raw CRC state (default: DEF_INIT_VAL).
     *            Pass a raw CalcStep state to continue a computation;
     *            do not pass a previous CalcBlockCRC32 result here.
     * @return Finalised CRC32 value (~crc after the last byte).
     */
    static uint32_t CalcBlockCRC32(const uint8_t *data, size_t len,
                                   uint32_t crc = DEF_INIT_VAL);
};
