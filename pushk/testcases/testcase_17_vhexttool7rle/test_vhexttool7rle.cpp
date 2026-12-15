/**
 * @file test_vhexttool7rle.cpp
 * @brief Тест класса VHExtTool7RLE на реальной утилите pushk2pre7rle.
 *
 * Проверяет: b-mode и d-mode roundtrip, пользовательские пороги RLE,
 * повторный вызов в той же папке, негативные случаи (пустой вход, битый поток,
 * неверные пороги, пустая папка, отсутствие утилиты).
 */

#include <cstdlib>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "vhfsys.hpp"
#include "tools/exttoolspath/exttoolspath.hpp"
#include "tools/vhexttool7rle/vhexttool7rle.hpp"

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
    return std::string(RLE_TEST_ROOT) + "/tmp_rle_test";
}

/**
 * @brief Проверяет b-mode и d-mode roundtrip.
 * @param src Исходный массив.
 * @param wd Рабочая папка теста.
 * @param name Имя сценария для сообщений.
 */
static void checkRoundtrip(const std::vector<uint8_t> & src,
                           const std::string & wd,
                           const std::string & name) {

    VHExtTool7RLE rle;

    safeassert(name + " pack b",
               rle.CallPackTool(src, wd + "/b_pack") == vok);
    safeassert(name + " packed not empty", !rle.packed().empty());

    const std::vector<uint8_t> packed = rle.packed();

    VHExtTool7RLE unpacker;
    safeassert(name + " unpack b",
               unpacker.CallUnpackTool(packed, wd + "/b_unpack") == vok);
    safeassert(name + " b roundtrip", unpacker.unpacked() == src);

    VHExtTool7RLE dual;
    safeassert(name + " pack d",
               dual.CallPackDualTool(src, wd + "/d_pack") == vok);
    safeassert(name + " ctl not empty", !dual.ctl().empty());
    safeassert(name + " dat not empty", !dual.dat().empty());

    const std::vector<uint8_t> ctl = dual.ctl();
    const std::vector<uint8_t> dat = dual.dat();

    VHExtTool7RLE dualunpacker;
    safeassert(name + " unpack d",
               dualunpacker.CallUnpackDualTool(ctl, dat, wd + "/d_unpack") == vok);
    safeassert(name + " d roundtrip", dualunpacker.unpacked() == src);
}

/**
 * @brief Проверяет пользовательские пороги и повторный вызов.
 * @param src Исходный массив.
 * @param wd Рабочая папка теста.
 */
static void checkOptionsAndRepeat(const std::vector<uint8_t> & src,
                                  const std::string & wd) {

    VHExtTool7RLE::PackOptions opt;
    opt.minrle = 8;
    opt.maxrle = 64;

    VHExtTool7RLE rle;
    safeassert("custom options pack", rle.CallPackTool(src, wd + "/opt", opt) == vok);

    VHExtTool7RLE unpacker;
    safeassert("custom options unpack",
               unpacker.CallUnpackTool(rle.packed(), wd + "/opt_unpack") == vok);
    safeassert("custom options roundtrip", unpacker.unpacked() == src);

    VHExtTool7RLE repeat;
    safeassert("repeat pack 1", repeat.CallPackTool(src, wd + "/repeat") == vok);
    safeassert("repeat pack 2", repeat.CallPackTool(src, wd + "/repeat") == vok);
}

/**
 * @brief Проверяет негативные случаи.
 * @param wd Рабочая папка теста.
 */
static void checkBadParams(const std::string & wd) {

    VHExtTool7RLE rle;
    const std::vector<uint8_t> src = {0x00, 0x01, 0x01, 0x02, 0x03};

    safeassert("empty source pack",
               rle.CallPackTool({}, wd + "/ng") == VHExternalTools::errToolBadParams);

    safeassert("empty packed unpack",
               rle.CallUnpackTool({}, wd + "/ng") == VHExternalTools::errToolBadParams);

    safeassert("empty working folder",
               rle.CallPackTool(src, "") == VHExternalTools::errToolBadParams);

    VHExtTool7RLE::PackOptions low;
    low.minrle = 3;
    safeassert("minrle below range",
               rle.CallPackTool(src, wd + "/ng", low) == VHExternalTools::errToolBadConfig);

    VHExtTool7RLE::PackOptions high;
    high.maxrle = 128;
    safeassert("maxrle above range",
               rle.CallPackTool(src, wd + "/ng", high) == VHExternalTools::errToolBadConfig);

    VHExtTool7RLE::PackOptions inverted;
    inverted.minrle = 64;
    inverted.maxrle = 32;
    safeassert("minrle above maxrle",
               rle.CallPackTool(src, wd + "/ng", inverted) == VHExternalTools::errToolBadConfig);

    safeassert("empty ctl dual", 
               rle.CallUnpackDualTool({}, src, wd + "/ng") ==
                   VHExternalTools::errToolBadParams);

    safeassert("empty dat dual",
               rle.CallUnpackDualTool(src, {}, wd + "/ng") ==
                   VHExternalTools::errToolBadParams);

    // Битый поток: утилита завершается с кодом 3 (ошибка кодека).
    const std::vector<uint8_t> garbage = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07};
    safeassert("invalid stream",
               rle.CallUnpackTool(garbage, wd + "/ng") ==
                   VHExternalTools::errToolNACK);
}

int main() {

    const std::string wd = workFolder();

    if (VHFSYS::DirExist(wd))
        VHFSYS::RemoveNestedDir(wd);

    safeassert("work folder created", VHFSYS::CreateNestedDir(wd) == vok);

    // 1. Нет папки с утилитами -> errToolNotFound
    VHExternalToolsPath::SetToolsPath(wd + "/notools");
    {
        VHExtTool7RLE rle;
        const std::vector<uint8_t> src = {0x00, 0x01, 0x02};
        safeassert("missing tool -> errToolNotFound",
                   rle.CallPackTool(src, wd + "/missing") ==
                       VHExternalTools::errToolNotFound);
    }

    // 2. Реальная утилита
    VHExternalToolsPath::SetToolsPath(RLE_TOOLS_DIR);

    if (VHExternalTools::CheckTool(VHExternalTools::ToolType::PreRLE) != vok) {
        std::cout << "pushk2pre7rle not available in " << RLE_TOOLS_DIR << ": skipped" << std::endl;
        return 0;
    }

    const std::vector<uint8_t> cells = VHFSYS::ReadVectorFromFile(RLE_CELLS_FILE);
    safeassert("cells data readable", !cells.empty());
    checkRoundtrip(cells, wd, "cells");

    const std::vector<uint8_t> zx = VHFSYS::ReadVectorFromFile(RLE_ZX_FILE);
    safeassert("zx data readable", !zx.empty());
    checkRoundtrip(zx, wd, "zx");

    checkOptionsAndRepeat(cells, wd);
    checkBadParams(wd);

    std::cout << "TestVHExtTool7RLE: all checks passed" << std::endl;
    return 0;
}
