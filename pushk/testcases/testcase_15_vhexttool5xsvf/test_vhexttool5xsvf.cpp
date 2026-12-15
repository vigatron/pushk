/**
 * @file test_vhexttool5xsvf.cpp
 * @brief Тест класса VHExtTool5XSVF на реальной утилите pushk2pre5xsvf.
 *
 * Проверяет: split/merge обоих FPGA-файлов, инвариант cmd + data == src,
 * побайтовую сборку, повторный вызов, негативные случаи (пустой вход,
 * пустые потоки, пустая папка, битый XSVF, отсутствие утилиты).
 */

#include <cstdlib>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "vhfsys.hpp"
#include "tools/exttoolspath/exttoolspath.hpp"
#include "tools/vhexttool5xsvf/vhexttool5xsvf.hpp"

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
    return std::string(XSVF_TEST_ROOT) + "/tmp_xsvf_test";
}

/**
 * @brief Проверяет split/merge одного XSVF-файла.
 * @param wd Рабочая папка теста.
 * @param filename Имя файла в data/fpga.
 */
static void checkFile(const std::string & wd, const std::string & filename) {

    const std::string path = std::string(XSVF_FPGA_DIR) + "/" + filename;
    const std::vector<uint8_t> src = VHFSYS::ReadVectorFromFile(path);
    safeassert(filename + " readable", !src.empty());

    VHExtTool5XSVF splitter;
    safeassert(filename + " split", splitter.CallSplitTool(src, wd + "/split") == vok);
    safeassert(filename + " cmd not empty", !splitter.cmd().empty());
    safeassert(filename + " data not empty", !splitter.data().empty());
    safeassert(filename + " invariant",
               splitter.cmd().size() + splitter.data().size() == src.size());

    const std::vector<uint8_t> cmd = splitter.cmd();
    const std::vector<uint8_t> data = splitter.data();

    VHExtTool5XSVF merger;
    safeassert(filename + " merge", merger.CallMergeTool(cmd, data, wd + "/merge") == vok);
    safeassert(filename + " merged size", merger.merged().size() == src.size());
    safeassert(filename + " roundtrip", merger.merged() == src);
}

/**
 * @brief Проверяет повторный вызов в той же папке.
 * @param wd Рабочая папка теста.
 */
static void checkRepeat(const std::string & wd) {

    const std::vector<uint8_t> src =
        VHFSYS::ReadVectorFromFile(std::string(XSVF_FPGA_DIR) + "/gvif_video_core_test.xsvf");

    VHExtTool5XSVF splitter;
    safeassert("repeat split 1", splitter.CallSplitTool(src, wd + "/repeat") == vok);
    safeassert("repeat split 2", splitter.CallSplitTool(src, wd + "/repeat") == vok);
}

/**
 * @brief Проверяет негативные случаи.
 * @param wd Рабочая папка теста.
 */
static void checkBadParams(const std::string & wd) {

    VHExtTool5XSVF xsvf;
    const std::vector<uint8_t> src = {0x01, 0x02, 0x03, 0x04};

    safeassert("empty source",
               xsvf.CallSplitTool({}, wd + "/ng") ==
                   VHExternalTools::errToolBadParams);

    safeassert("empty working folder",
               xsvf.CallSplitTool(src, "") ==
                   VHExternalTools::errToolBadParams);

    safeassert("empty cmd",
               xsvf.CallMergeTool({}, src, wd + "/ng") ==
                   VHExternalTools::errToolBadParams);

    safeassert("empty data",
               xsvf.CallMergeTool(src, {}, wd + "/ng") ==
                   VHExternalTools::errToolBadParams);

    safeassert("merge empty working folder",
               xsvf.CallMergeTool(src, src, "") ==
                   VHExternalTools::errToolBadParams);

    // Битый XSVF: первые байты ZX-файла не являются корректным XSVF.
    const std::vector<uint8_t> zx = VHFSYS::ReadVectorFromFile(XSVF_BAD_FILE);
    safeassert("bad file readable", zx.size() > 64);

    const std::vector<uint8_t> bad(zx.begin(), zx.begin() + 64);
    safeassert("invalid xsvf", xsvf.CallSplitTool(bad, wd + "/bad") ==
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
        VHExtTool5XSVF xsvf;
        const std::vector<uint8_t> src = {0x01, 0x02};
        safeassert("missing tool -> errToolNotFound",
                   xsvf.CallSplitTool(src, wd + "/missing") ==
                       VHExternalTools::errToolNotFound);
    }

    // 2. Реальная утилита
    VHExternalToolsPath::SetToolsPath(XSVF_TOOLS_DIR);

    if (VHExternalTools::CheckTool(VHExternalTools::ToolType::PreXSVF) != vok) {
        std::cout << "pushk2pre5xsvf not available in " << XSVF_TOOLS_DIR << ": skipped" << std::endl;
        return 0;
    }

    checkFile(wd, "cmb32f407hdmir3_hdmi_demo.xsvf");
    checkFile(wd, "gvif_video_core_test.xsvf");
    checkRepeat(wd);
    checkBadParams(wd);

    std::cout << "TestVHExtTool5XSVF: all checks passed" << std::endl;
    return 0;
}
