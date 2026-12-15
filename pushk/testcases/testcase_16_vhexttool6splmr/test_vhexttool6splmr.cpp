/**
 * @file test_vhexttool6splmr.cpp
 * @brief Тест класса VHExtTool6Splmr на реальной утилите pushk2pre6splmr.
 *
 * Проверяет: split/merge всех ZX-файлов (6144.768), сохранение частей,
 * сборку без потерь, один part 6912, повторный вызов в той же папке,
 * негативные случаи (пустой источник, нулевой размер, несовпадение суммы,
 * пустые части, пустая папка, отсутствие утилиты).
 */

#include <cstdlib>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "vhfsys.hpp"
#include "tools/exttoolspath/exttoolspath.hpp"
#include "tools/vhexttool6splmr/vhexttool6splmr.hpp"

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
    return std::string(SPLMR_TEST_ROOT) + "/tmp_splmr_test";
}

/**
 * @brief Возвращает путь к ZX-файлу по номеру.
 * @param number Номер примера (1..6).
 * @return Путь к файлу.
 */
static std::string zxFile(int number) {
    return std::string(SPLMR_ZX_DIR) + "/example" + std::to_string(number) + ".scr";
}

/**
 * @brief Проверяет split/merge одного ZX-файла.
 * @param wd Рабочая папка теста.
 * @param number Номер примера.
 */
static void checkZxFile(const std::string & wd, int number) {

    const std::vector<uint8_t> src = VHFSYS::ReadVectorFromFile(zxFile(number));
    safeassert("zx data readable", !src.empty());
    safeassert("zx data size", src.size() == 6912);

    VHExtTool6Splmr splmr;
    const std::vector<size_t> sizes = {6144, 768};

    safeassert("splmr split call", splmr.CallSplitTool(src, sizes, wd + "/split") == vok);
    safeassert("splmr parts count", splmr.parts().size() == 2);
    safeassert("splmr part0 size", splmr.parts()[0].size() == 6144);
    safeassert("splmr part1 size", splmr.parts()[1].size() == 768);

    const std::vector<std::vector<uint8_t>> parts = splmr.parts();

    VHExtTool6Splmr merger;
    safeassert("splmr merge call", merger.CallMergeTool(parts, wd + "/merge") == vok);
    safeassert("splmr merge size", merger.merged().size() == src.size());
    safeassert("splmr roundtrip", merger.merged() == src);
}

/**
 * @brief Проверяет один part и повторный вызов в той же папке.
 * @param wd Рабочая папка теста.
 */
static void checkEdgeCases(const std::string & wd) {

    const std::vector<uint8_t> src = VHFSYS::ReadVectorFromFile(zxFile(1));
    VHExtTool6Splmr splmr;
    const std::vector<size_t> one = {6912};

    safeassert("splmr single part call", splmr.CallSplitTool(src, one, wd + "/single") == vok);
    safeassert("splmr single part count", splmr.parts().size() == 1);
    safeassert("splmr single part size", splmr.parts()[0].size() == 6912);

    safeassert("splmr repeated call 1", splmr.CallSplitTool(src, one, wd + "/repeat") == vok);
    safeassert("splmr repeated call 2", splmr.CallSplitTool(src, one, wd + "/repeat") == vok);
}

/**
 * @brief Проверяет негативные случаи.
 * @param wd Рабочая папка теста.
 */
static void checkBadParams(const std::string & wd) {

    VHExtTool6Splmr splmr;
    const std::vector<uint8_t> src(6912, 0x00);

    safeassert("empty source",
               splmr.CallSplitTool({}, {6912}, wd + "/ng") ==
                   VHExternalTools::errToolBadParams);

    safeassert("empty sizes",
               splmr.CallSplitTool(src, {}, wd + "/ng") ==
                   VHExternalTools::errToolBadParams);

    safeassert("zero size",
               splmr.CallSplitTool(src, {6144, 0, 768}, wd + "/ng") ==
                   VHExternalTools::errToolBadParams);

    safeassert("sum mismatch",
               splmr.CallSplitTool(src, {6144, 767}, wd + "/ng") ==
                   VHExternalTools::errToolBadParams);

    safeassert("empty working folder",
               splmr.CallSplitTool(src, {6912}, "") ==
                   VHExternalTools::errToolBadParams);

    safeassert("merge empty parts",
               splmr.CallMergeTool({}, wd + "/ng") ==
                   VHExternalTools::errToolBadParams);

    safeassert("merge empty part",
               splmr.CallMergeTool({std::vector<uint8_t>{}, src}, wd + "/ng") ==
                   VHExternalTools::errToolBadParams);

    safeassert("merge empty working folder",
               splmr.CallMergeTool({src}, "") ==
                   VHExternalTools::errToolBadParams);
}

int main() {

    const std::string wd = workFolder();

    if (VHFSYS::DirExist(wd))
        VHFSYS::RemoveNestedDir(wd);

    safeassert("work folder created", VHFSYS::CreateNestedDir(wd) == vok);

    // 1. Нет папки с утилитами -> errToolNotFound
    VHExternalToolsPath::SetToolsPath(wd + "/notools");
    {
        VHExtTool6Splmr splmr;
        const std::vector<uint8_t> src(6912, 0x00);
        safeassert("missing tool -> errToolNotFound",
                   splmr.CallSplitTool(src, {6912}, wd + "/missing") ==
                       VHExternalTools::errToolNotFound);
    }

    // 2. Реальная утилита
    VHExternalToolsPath::SetToolsPath(SPLMR_TOOLS_DIR);

    if (VHExternalTools::CheckTool(VHExternalTools::ToolType::PreSplMr) != vok) {
        std::cout << "pushk2pre6splmr not available in " << SPLMR_TOOLS_DIR << ": skipped" << std::endl;
        return 0;
    }

    for (int number = 1; number <= 6; number++)
        checkZxFile(wd, number);

    checkEdgeCases(wd);
    checkBadParams(wd);

    std::cout << "TestVHExtTool6Splmr: all checks passed" << std::endl;
    return 0;
}
