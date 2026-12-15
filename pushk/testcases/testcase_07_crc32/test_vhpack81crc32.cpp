#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
#include "vhpack81crc32.hpp"

static void safeassert(const std::string &msg, bool expr)
{
    if (!expr)
    {
        std::cout << "safeassert() FAILED on " << msg << std::endl;
        exit(1);
    }
}

static uint32_t crcOf(const std::string &data)
{
    const uint8_t *ptr = reinterpret_cast<const uint8_t *>(data.data());
    return VHPack81CRC32::CalcBlockCRC32(ptr, data.size());
}

static void testKnownVectors()
{
    std::cout << "\n[Test 1] Known CRC32 vectors (zlib.crc32)" << std::endl;

    // Empty input: nullptr with len == 0 must not be dereferenced
    safeassert("empty (nullptr, 0)", VHPack81CRC32::CalcBlockCRC32(nullptr, 0) == 0x00000000u);
    safeassert("empty string", crcOf("") == 0x00000000u);
    safeassert("\"123456789\"", crcOf("123456789") == 0xCBF43926u);
    safeassert("\"a\"", crcOf("a") == 0xE8B7BE43u);
    safeassert("quick brown fox",
               crcOf("The quick brown fox jumps over the lazy dog") == 0x414FA339u);

    const std::vector<uint8_t> zeroByte = {0x00};
    safeassert("single 0x00", VHPack81CRC32::CalcBlockCRC32(zeroByte.data(), zeroByte.size()) == 0xD202EF8Du);

    const std::vector<uint8_t> ffByte = {0xFF};
    safeassert("single 0xFF", VHPack81CRC32::CalcBlockCRC32(ffByte.data(), ffByte.size()) == 0xFF000000u);

    std::cout << "  PASS" << std::endl;
}

static void testStreamingEquivalence()
{
    std::cout << "\n[Test 2] CalcStep fold == CalcBlockCRC32" << std::endl;

    const std::string data = "Pack81 CRC32 streaming check 1234567890";
    const uint8_t *ptr = reinterpret_cast<const uint8_t *>(data.data());

    uint32_t raw = VHPack81CRC32::DEF_INIT_VAL;
    for (size_t i = 0; i < data.size(); i++)
        raw = VHPack81CRC32::CalcStep(raw, ptr[i]);

    safeassert("fold + ~ == block", ~raw == VHPack81CRC32::CalcBlockCRC32(ptr, data.size()));

    std::cout << "  PASS" << std::endl;
}

static void testSplitRawContinuation()
{
    std::cout << "\n[Test 3] Split continuation via raw state" << std::endl;

    const std::string data = "123456789";
    const uint8_t *ptr = reinterpret_cast<const uint8_t *>(data.data());
    const size_t split = 4;

    // Raw state after the first part (no finalisation) continues correctly
    uint32_t raw = VHPack81CRC32::DEF_INIT_VAL;
    for (size_t i = 0; i < split; i++)
        raw = VHPack81CRC32::CalcStep(raw, ptr[i]);
    uint32_t joined = VHPack81CRC32::CalcBlockCRC32(ptr + split, data.size() - split, raw);
    safeassert("raw split == one-shot 0xCBF43926", joined == 0xCBF43926u);

    // Passing a finalised CRC as the initial state is NOT a continuation
    uint32_t firstFinal = VHPack81CRC32::CalcBlockCRC32(ptr, split);
    uint32_t wrong = VHPack81CRC32::CalcBlockCRC32(ptr + split, data.size() - split, firstFinal);
    safeassert("final-as-initial != one-shot (documented trap)", wrong != 0xCBF43926u);

    std::cout << "  PASS" << std::endl;
}

static void testInitStateExact()
{
    std::cout << "\n[Test 4] Constants" << std::endl;

    safeassert("DEF_INIT_VAL", VHPack81CRC32::DEF_INIT_VAL == 0xFFFFFFFFu);
    safeassert("POLYNOMIAL", VHPack81CRC32::POLYNOMIAL == 0xEDB88320u);
    safeassert("empty block from DEF_INIT_VAL",
               VHPack81CRC32::CalcBlockCRC32(nullptr, 0, VHPack81CRC32::DEF_INIT_VAL) == 0x00000000u);

    std::cout << "  PASS" << std::endl;
}

int main()
{
    std::cout << "=== VHPack81CRC32 Test Suite ===" << std::endl;

    testKnownVectors();
    testStreamingEquivalence();
    testSplitRawContinuation();
    testInitStateExact();

    std::cout << "\n=== ALL TESTS PASSED ===" << std::endl;
    return 0;
}
