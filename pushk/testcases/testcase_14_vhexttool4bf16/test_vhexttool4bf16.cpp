/**
 * @file test_vhexttool4bf16.cpp
 * @brief Тест класса VHExtTool4BF16 на реальной утилите pushk2pre4bf16.
 *
 * Проверяет: split четырёх BF16-векторов, размеры выходов, связь sm8 = sign+m8,
 * упаковку s1 (MSB-first), восстановление исходного массива, повторный вызов,
 * негативные случаи (пустой вход, нечётный размер, пустая папка, нет утилиты).
 */

#include <cstdlib>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "vhfsys.hpp"
#include "tools/exttoolspath/exttoolspath.hpp"
#include "tools/vhexttool4bf16/vhexttool4bf16.hpp"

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
    return std::string(BF16_TEST_ROOT) + "/tmp_bf16_test";
}

/**
 * @brief Проверяет связь sm8 = (s8 << 7) | m8 и упаковку s1.
 * @param res Результат разделения.
 * @param values Число BF16-значений.
 */
static void checkFieldRelations(const VHExtTool4BF16::SplitResult & res,
                                size_t values) {

    for (size_t idx = 0; idx < values; idx++) {
        const uint8_t sm8 = static_cast<uint8_t>((res.s8[idx] << 7) | res.m8[idx]);
        safeassert("sm8 relation", res.sm8[idx] == sm8);

        const uint8_t s1bit =
            static_cast<uint8_t>((res.s1[idx / 8] >> (7 - (idx % 8))) & 1);
        safeassert("s1 bit relation", s1bit == res.s8[idx]);
    }
}

/**
 * @brief Восстанавливает BF16-массив из s8/e8/m8 и сверяет с исходником.
 * @param res Результат разделения.
 * @param src Исходный массив.
 */
static void checkReconstruction(const VHExtTool4BF16::SplitResult & res,
                                const std::vector<uint8_t> & src) {

    const size_t values = VHExtTool4BF16::ValueCount(src.size());
    std::vector<uint8_t> restored(src.size());

    for (size_t idx = 0; idx < values; idx++) {
        const uint16_t value = static_cast<uint16_t>(
            (res.s8[idx] << 15) | (res.e8[idx] << 7) | res.m8[idx]);

        restored[2 * idx] = static_cast<uint8_t>(value & 0xFF);
        restored[2 * idx + 1] = static_cast<uint8_t>(value >> 8);
    }

    safeassert("bf16 reconstruction", restored == src);
}

/**
 * @brief Проверяет split одного BF16-файла.
 * @param wd Рабочая папка теста.
 * @param filename Имя файла в data/vectors.
 */
static void checkVector(const std::string & wd, const std::string & filename) {

    const std::string path = std::string(BF16_VECTORS_DIR) + "/" + filename;
    const std::vector<uint8_t> src = VHFSYS::ReadVectorFromFile(path);

    safeassert(filename + " readable", !src.empty());
    safeassert(filename + " even size", src.size() % 2 == 0);

    VHExtTool4BF16 bf16;
    safeassert(filename + " split", bf16.CallSplitTool(src, wd + "/split") == vok);

    const VHExtTool4BF16::SplitResult & res = bf16.result();
    const size_t values = VHExtTool4BF16::ValueCount(src.size());
    const size_t s1bytes = (values + 7) / 8;

    safeassert(filename + " values", values == src.size() / 2);
    safeassert(filename + " s1 size", res.s1.size() == s1bytes);
    safeassert(filename + " s8 size", res.s8.size() == values);
    safeassert(filename + " e8 size", res.e8.size() == values);
    safeassert(filename + " m8 size", res.m8.size() == values);
    safeassert(filename + " sm8 size", res.sm8.size() == values);

    checkFieldRelations(res, values);
    checkReconstruction(res, src);
}

/**
 * @brief Проверяет повторный вызов в той же папке.
 * @param wd Рабочая папка теста.
 */
static void checkRepeat(const std::string & wd) {

    const std::string path =
        std::string(BF16_VECTORS_DIR) + "/qwen3.5-0.8b-vec-1024.bf16";
    const std::vector<uint8_t> src = VHFSYS::ReadVectorFromFile(path);

    VHExtTool4BF16 bf16;
    safeassert("repeat split 1", bf16.CallSplitTool(src, wd + "/repeat") == vok);
    safeassert("repeat split 2", bf16.CallSplitTool(src, wd + "/repeat") == vok);
}

/**
 * @brief Проверяет негативные случаи.
 * @param wd Рабочая папка теста.
 */
static void checkBadParams(const std::string & wd) {

    VHExtTool4BF16 bf16;

    safeassert("empty source",
               bf16.CallSplitTool({}, wd + "/ng") ==
                   VHExternalTools::errToolBadParams);

    const std::vector<uint8_t> odd = {0x00, 0x01, 0x02};
    safeassert("odd size",
               bf16.CallSplitTool(odd, wd + "/ng") ==
                   VHExternalTools::errToolBadParams);

    const std::vector<uint8_t> even = {0x00, 0x01, 0x02, 0x03};
    safeassert("empty working folder",
               bf16.CallSplitTool(even, "") ==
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
        VHExtTool4BF16 bf16;
        const std::vector<uint8_t> src = {0x00, 0x01};
        safeassert("missing tool -> errToolNotFound",
                   bf16.CallSplitTool(src, wd + "/missing") ==
                       VHExternalTools::errToolNotFound);
    }

    // 2. Реальная утилита
    VHExternalToolsPath::SetToolsPath(BF16_TOOLS_DIR);

    if (VHExternalTools::CheckTool(VHExternalTools::ToolType::PreBF16) != vok) {
        std::cout << "pushk2pre4bf16 not available in " << BF16_TOOLS_DIR << ": skipped" << std::endl;
        return 0;
    }

    checkVector(wd, "qwen3.5-0.8b-vec-1024.bf16");
    checkVector(wd, "qwen3.5-2b-vec-2048.bf16");
    checkVector(wd, "qwen3.5-4b-vec-2560.bf16");
    checkVector(wd, "qwen3.5-9b-vec-4096.bf16");

    checkRepeat(wd);
    checkBadParams(wd);

    std::cout << "TestVHExtTool4BF16: all checks passed" << std::endl;
    return 0;
}
