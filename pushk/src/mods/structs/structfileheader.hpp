#pragma once

#include <cstdint>

/**
 * @brief PUSHK file header structure (16 bytes, packed) — revision 0.1.0
 *
 * This structure represents the on-disk header format for PUSHK compressed files
 * (format revision R010: mver == 0, sver == 1).
 * All fields are stored in little-endian byte order.
 */
struct PushkFileHeaderR010 {
    uint8_t hdr[4];      ///< Magic signature: 'P', 'S', 'H', 'K'
    uint8_t mver;        ///< Major format version
    uint8_t sver;        ///< Minor format version
    uint8_t opt1;        ///< Reserved option byte 1
    uint8_t opt2;        ///< Option byte 2: encodes source data type
    uint32_t fsize;      ///< Original uncompressed file size (bytes)
    uint32_t crc;        ///< CRC32 of the compressed content payload
} __attribute__((packed));
