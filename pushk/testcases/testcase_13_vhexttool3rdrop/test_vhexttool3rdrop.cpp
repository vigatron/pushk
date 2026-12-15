/**
 * @file test_vhexttool3rdrop.cpp
 * @brief Тест класса VHExtTool3RDrop на реальной утилите pushk2pre3rdrop.
 *
 * Проверяет: split-преобразование блока, сохранение размера данных,
 * непустую RDROP-таблицу, детерминизм результата, round-trip split/merge,
 * валидацию параметров и отсутствие утилиты.
 */

#include <cstdlib>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "vhfsys.hpp"
#include "tools/exttoolspath/exttoolspath.hpp"
#include "tools/vhexttool3rdrop/vhexttool3rdrop.hpp"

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
    return std::string(RDROP_TEST_ROOT) + "/tmp_rdrop_test";
}

/**
 * @brief Выполняет split-преобразование и возвращает объект с результатом.
 * @param src Исходный массив.
 * @param bsize Размер блока.
 * @param folder Рабочая папка операции.
 * @return Объект с результатом последнего вызова.
 */
static VHExtTool3RDrop runSplit(const std::vector<uint8_t> & src,
                                size_t bsize,
                                const std::string & folder) {

    VHExtTool3RDrop rdrop;
    const size_t offset = 0;
    const size_t count = src.size() / bsize;

    safeassert("rdrop call", rdrop.CallRDropToolSplit(src, offset, count, bsize, folder) == vok);
    safeassert("rdrop result not empty", !rdrop.resultarr().empty());
    safeassert("rdrop result size", rdrop.resultarr().size() == src.size());
    safeassert("rdrop table not empty", !rdrop.resulttbl().empty());

    return rdrop;
}

/**
 * @brief Проверяет основной сценарий split.
 * @param wd Рабочая папка теста.
 */
static void checkSplit(const std::string & wd) {

    const std::vector<uint8_t> src = VHFSYS::ReadVectorFromFile(RDROP_DATA_FILE);
    safeassert("rdrop data readable", !src.empty());
    safeassert("rdrop data aligned", src.size() % 64 == 0);

    const VHExtTool3RDrop first = runSplit(src, 64, wd + "/rdrop_first");
    const VHExtTool3RDrop second = runSplit(src, 64, wd + "/rdrop_second");

    safeassert("rdrop transform applied", first.resultarr() != src);
    safeassert("rdrop deterministic data", first.resultarr() == second.resultarr());
    safeassert("rdrop deterministic table", first.resulttbl() == second.resulttbl());

    safeassert("rdrop output file exists",
               VHFSYS::FileExist(wd + "/rdrop_first/rdrop/rdrp_out.bin"));
    safeassert("rdrop table file exists",
               VHFSYS::FileExist(wd + "/rdrop_first/rdrop/rdrp_tbl.bin"));
}

/**
 * @brief Проверяет round-trip split -> merge для заданного размера блока.
 * @param wd Рабочая папка теста.
 * @param src Исходный массив.
 * @param bsize Размер блока.
 */
static void checkRoundTrip(const std::string & wd,
                           const std::vector<uint8_t> & src,
                           size_t bsize) {

    const std::string prefix = wd + "/rdrop_rt" + std::to_string(bsize);
    const size_t offset = 0;
    const size_t count = src.size() / bsize;

    VHExtTool3RDrop rdrop;

    safeassert("rdrop roundtrip split",
               rdrop.CallRDropToolSplit(src, offset, count, bsize, prefix + "_split") == vok);
    safeassert("rdrop roundtrip merge",
               rdrop.CallRDropToolMerge(rdrop.resultarr(), rdrop.resulttbl(),
                                        offset, count, bsize, prefix + "_merge") == vok);
    safeassert("rdrop roundtrip restored", rdrop.merged() == src);
    safeassert("rdrop merge output file exists",
               VHFSYS::FileExist(prefix + "_merge/rdrop/rdrp_out.bin"));
}

/**
 * @brief Проверяет валидацию параметров split/merge и merge без утилиты.
 * @param wd Рабочая папка теста.
 * @param src Исходный массив.
 * @param bsize Размер блока.
 */
static void checkParams(const std::string & wd,
                        const std::vector<uint8_t> & src,
                        size_t bsize) {

    const std::string folder = wd + "/rdrop_params";
    const size_t count = src.size() / bsize;
    const verr bad = VHExternalTools::errToolBadParams;

    VHExtTool3RDrop rdrop;
    safeassert("params split ok",
               rdrop.CallRDropToolSplit(src, 0, count, bsize, folder) == vok);

    const std::vector<uint8_t> data = rdrop.resultarr();
    const std::vector<uint8_t> tbl = rdrop.resulttbl();

    // Ошибки split-вызова
    safeassert("split zero block size rejected",
               rdrop.CallRDropToolSplit(src, 0, count, 0, folder) == bad);
    safeassert("split zero count rejected",
               rdrop.CallRDropToolSplit(src, 0, 0, bsize, folder) == bad);
    safeassert("split count > maxCells rejected",
               rdrop.CallRDropToolSplit(src, 0, 257, bsize, folder) == bad);
    safeassert("split too many cells rejected",
               rdrop.CallRDropToolSplit(src, 0, 256, 32, folder) == bad);
    safeassert("split out of bounds rejected",
               rdrop.CallRDropToolSplit(src, 0, count, src.size(), folder) == bad);
    safeassert("split empty folder rejected",
               rdrop.CallRDropToolSplit(src, 0, count, bsize, "") == bad);

    // Ошибки merge-вызова
    safeassert("merge offset != 0 rejected",
               rdrop.CallRDropToolMerge(data, tbl, 1, count, bsize, folder) == bad);

    const std::vector<uint8_t> emptytbl;
    safeassert("merge empty table rejected",
               rdrop.CallRDropToolMerge(data, emptytbl, 0, count, bsize, folder) == bad);

    std::vector<uint8_t> badtbl = tbl;
    badtbl[0] = 17;
    safeassert("merge bad layers count rejected",
               rdrop.CallRDropToolMerge(data, badtbl, 0, count, bsize, folder) == bad);

    safeassert("merge count > maxCells rejected",
               rdrop.CallRDropToolMerge(data, tbl, 0, 257, bsize, folder) == bad);
    safeassert("merge empty folder rejected",
               rdrop.CallRDropToolMerge(data, tbl, 0, count, bsize, "") == bad);
}

int main() {

    const std::string wd = workFolder();

    if (VHFSYS::DirExist(wd))
        VHFSYS::RemoveNestedDir(wd);

    safeassert("work folder created", VHFSYS::CreateNestedDir(wd) == vok);

    // 1. Нет папки с утилитами -> errToolNotFound
    VHExternalToolsPath::SetToolsPath(wd + "/notools");
    {
        VHExtTool3RDrop rdrop;
        const std::vector<uint8_t> src(64, 0x00);
        safeassert("missing tool -> errToolNotFound",
                   rdrop.CallRDropToolSplit(src, 0, 1, 64, wd + "/rdrop_missing") ==
                       VHExternalTools::errToolNotFound);
    }

    // 2. Реальная утилита
    VHExternalToolsPath::SetToolsPath(RDROP_TOOLS_DIR);

    if (VHExternalTools::CheckToolRDrop() != vok) {
        std::cout << "pushk2pre3rdrop not available in " << RDROP_TOOLS_DIR << ": skipped" << std::endl;
        return 0;
    }

    const std::vector<uint8_t> src = VHFSYS::ReadVectorFromFile(RDROP_DATA_FILE);
    safeassert("rdrop data readable", !src.empty());

    checkSplit(wd);
    checkRoundTrip(wd, src, 64);
    checkRoundTrip(wd, src, 2048);
    checkParams(wd, src, 64);

    std::cout << "TestVHExtTool3RDrop: all checks passed" << std::endl;
    return 0;
}
