/**
 * @file test_vhexttool2spc.cpp
 * @brief Тест класса VHExtTool2Spc на реальной утилите pushk2pre2spc 0.2.0.
 *
 * Проверяет: спектр и карту присутствия на синтетических данных, смещение и
 * длину блока, вызов файловой перегрузки, совпадение результатов с массивом,
 * а также негативные случаи (нет утилиты, пустой источник, offset > 65535,
 * выход за границы, пустая рабочая папка, отсутствующий файл).
 */

#include <array>
#include <cstdlib>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "vhfsys.hpp"
#include "tools/exttoolspath/exttoolspath.hpp"
#include "tools/vhexttool2spc/vhexttool2spc.hpp"

/**
 * @brief Проверяет условие и завершает тест с кодом 1 при провале.
 * @param msg Описание проверки.
 * @param expr Проверяемое условие.
 */
static void safeassert(const std::string & msg, bool expr) {

    if (!expr) {
        std::cout << "safeassert() FAILED on " << msg << std::endl;
        exit(1);
    }
}

/**
 * @brief Возвращает рабочую папку теста (создаётся внутри build).
 * @return Путь к рабочей папке теста.
 */
static std::string workFolder() {
    return std::string(SPC_TEST_ROOT) + "/tmp_spc_test";
}

/**
 * @brief Проверяет негативные случаи, не требующие доступной утилиты.
 * @param wd Рабочая папка теста.
 */
static void checkBadParams(const std::string & wd) {

    VHExtTool2Spc spc;
    const std::vector<uint8_t> src = {0x00, 0x01, 0x01, 0x02};

    safeassert("empty source",
               spc.CallSpcTool(std::vector<uint8_t>{}, 0, 0, wd) == VHExtTool2Spc::errorSpcBadParams);

    safeassert("offset above 65535",
               spc.CallSpcTool(src, 70000, 0, wd) == VHExtTool2Spc::errorSpcBadParams);

    safeassert("block out of bounds",
               spc.CallSpcTool(src, 2, 8, wd) == VHExtTool2Spc::errorSpcBadParams);

    safeassert("empty working folder",
               spc.CallSpcTool(src, 0, 0, "") == VHExtTool2Spc::errorSpcBadParams);

    safeassert("missing source file",
               spc.CallSpcToolFile(wd + "/absent.bin", 0, 0, wd) == VHExtTool2Spc::errorSpcBadParams);
}

/**
 * @brief Проверяет спектр на синтетическом массиве.
 * @param wd Рабочая папка теста.
 */
static void checkSynthetic(const std::string & wd) {

    VHExtTool2Spc spc;
    const std::vector<uint8_t> src = {0x00, 0x01, 0x01, 0xFF};

    safeassert("synthetic call", spc.CallSpcTool(src, 0, 0, wd) == vok);

    const VHExtTool2Spc::SpectrumResult & res = spc.result();

    safeassert("spectrum[0x00]", res.spectrum[0x00] == 1);
    safeassert("spectrum[0x01]", res.spectrum[0x01] == 2);
    safeassert("spectrum[0xFF]", res.spectrum[0xFF] == 1);
    safeassert("spectrum[0x02] absent", res.spectrum[0x02] == 0);

    safeassert("presence[0x01]", res.presence[0x01] == 1);
    safeassert("presence[0x02]", res.presence[0x02] == 0);
    safeassert("distinct", res.distinct == 3);

    uint64_t total = 0;
    for (const uint32_t cnt : res.spectrum)
        total += cnt;

    safeassert("spectrum sum", total == src.size());
    safeassert("stat file created", VHFSYS::FileExist(wd + "/spc/spc_stat.bin"));
}

/**
 * @brief Проверяет смещение и длину блока.
 * @param wd Рабочая папка теста.
 */
static void checkOffsetLength(const std::string & wd) {

    VHExtTool2Spc spc;
    const std::vector<uint8_t> src(8, 0xAA);

    safeassert("offset/length call", spc.CallSpcTool(src, 2, 3, wd) == vok);
    safeassert("offset spectrum", spc.result().spectrum[0xAA] == 3);
    safeassert("offset distinct", spc.result().distinct == 1);
}

/**
 * @brief Проверяет файловую перегрузку на реальном файле из data/.
 * @param wd Рабочая папка теста.
 */
static void checkFileCall(const std::string & wd) {

    const std::vector<uint8_t> filedata = VHFSYS::ReadVectorFromFile(SPC_DATA_FILE);
    safeassert("data file readable", !filedata.empty());

    VHExtTool2Spc spcFile;
    safeassert("file call", spcFile.CallSpcToolFile(SPC_DATA_FILE, 0, 0, wd) == vok);

    const std::array<uint32_t, 256> fileSpectrum = spcFile.result().spectrum;

    VHExtTool2Spc spcArr;
    safeassert("array call for file", spcArr.CallSpcTool(filedata, 0, 0, wd) == vok);

    safeassert("spectra equal", fileSpectrum == spcArr.result().spectrum);
    safeassert("distinct equal", spcFile.result().distinct == spcArr.result().distinct);

    uint64_t total = 0;
    for (const uint32_t cnt : fileSpectrum)
        total += cnt;

    safeassert("file spectrum sum", total == filedata.size());
}

int main() {

    const std::string wd = workFolder();

    if (VHFSYS::DirExist(wd))
        VHFSYS::RemoveNestedDir(wd);

    safeassert("work folder created", VHFSYS::CreateNestedDir(wd) == VHFSYS::vok);

    // 1. Нет папки с утилитами -> errToolNotFound
    VHExternalToolsPath::SetToolsPath(wd + "/notools");
    {
        VHExtTool2Spc spc;
        const std::vector<uint8_t> src = {0x00, 0x01};
        safeassert("missing tool -> errToolNotFound",
                   spc.CallSpcTool(src, 0, 0, wd) == VHExternalTools::errToolNotFound);
    }

    // 2. Реальная утилита
    VHExternalToolsPath::SetToolsPath(SPC_TOOLS_DIR);

    if (VHExternalTools::CheckToolSpc() != vok) {
        std::cout << "pushk2pre2spc not available in " << SPC_TOOLS_DIR << ": skipped" << std::endl;
        return 0;
    }

    checkBadParams(wd);
    checkSynthetic(wd);
    checkOffsetLength(wd);
    checkFileCall(wd);

    std::cout << "TestVHExtTool2Spc: all checks passed" << std::endl;
    return 0;
}
