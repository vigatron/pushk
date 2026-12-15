/**
 * @file test_vhexttool1move.cpp
 * @brief Тест класса VHExtTool1Move на реальной утилите pushk2pre1move.
 *
 * Проверяет: генерацию YAML, прямой вызов с пресетами cl_filter_b и zx_filter_b,
 * сохранение размера блока, детерминизм результата, отсутствие утилиты.
 */

#include <cstdlib>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "vhfsys.hpp"
#include "tools/exttoolspath/exttoolspath.hpp"
#include "tools/vhexttool1move/vhexttool1move.hpp"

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
    return std::string(MOVE_TEST_ROOT) + "/tmp_move_test";
}

/**
 * @brief Проверяет генерацию YAML для пресета cl_filter_b.
 */
static void checkYaml() {

    const std::string yaml =
        VHExtTool1Move::GenerateMoveFilterYaml(VHExtTool1Move::PresetClFilterB());

    safeassert("yaml counter", yaml.find("counter:") != std::string::npos);
    safeassert("yaml volume", yaml.find("volume: 2048") != std::string::npos);
    safeassert("yaml unitsz", yaml.find("unitsz: 8") != std::string::npos);
    safeassert("yaml dst format", yaml.find("format: 11") != std::string::npos);

    const std::vector<uint8_t> yamlbytes =
        VHExtTool1Move::GenerateMoveFilterYamlBytes(VHExtTool1Move::PresetClFilterB());

    safeassert("yaml bytes size", yamlbytes.size() == yaml.size());
    safeassert("yaml bytes content", std::string(yamlbytes.begin(), yamlbytes.end()) == yaml);
}

/**
 * @brief Проверяет вызов move-фильтра на массиве данных.
 * @param src Исходный массив.
 * @param cfg Конфигурация фильтра.
 * @param folder Рабочая папка операции.
 * @return Результат преобразования.
 */
static std::vector<uint8_t> runMove(const std::vector<uint8_t> & src,
                                    const VHExtTool1Move::MoveFilterConfig & cfg,
                                    const std::string & folder) {

    VHExtTool1Move move;
    const std::vector<uint8_t> yaml = VHExtTool1Move::GenerateMoveFilterYamlBytes(cfg);

    safeassert("move call", move.CallMoveTool(src, 0, yaml, folder) == vok);
    safeassert("move result not empty", !move.result().empty());
    safeassert("move result size", move.result().size() == src.size());

    return move.result();
}

/**
 * @brief Проверяет основной сценарий: cells и zx пресеты.
 * @param wd Рабочая папка теста.
 */
static void checkPresets(const std::string & wd) {

    const std::vector<uint8_t> cells = VHFSYS::ReadVectorFromFile(MOVE_CELLS_FILE);
    safeassert("cells data readable", !cells.empty());

    const std::vector<uint8_t> movedcells =
        runMove(cells, VHExtTool1Move::PresetClFilterB(), wd + "/move_cells");

    safeassert("cells transform applied", movedcells != cells);

    const std::vector<uint8_t> movedcells2 =
        runMove(cells, VHExtTool1Move::PresetClFilterB(), wd + "/move_cells_2");

    safeassert("cells deterministic", movedcells == movedcells2);

    const std::vector<uint8_t> zx = VHFSYS::ReadVectorFromFile(MOVE_ZX_FILE);
    safeassert("zx data readable", !zx.empty());

    const std::vector<uint8_t> movedzx =
        runMove(zx, VHExtTool1Move::PresetZxFilterB(), wd + "/move_zx");

    safeassert("zx transform applied", movedzx != zx);
    safeassert("zx size preserved", movedzx.size() == 6912);
}

/**
 * @brief Проверяет генерацию YAML для обратного пресета cl_filter_br.
 */
static void checkInverseYaml() {

    const std::string yaml =
        VHExtTool1Move::GenerateMoveFilterYaml(VHExtTool1Move::PresetClFilterBr());

    // Обратный пресет = swap src/dst: moved-формат 11 становится источником
    safeassert("br counter", yaml.find("counter:") != std::string::npos);
    safeassert("br volume", yaml.find("volume: 2048") != std::string::npos);
    safeassert("br unitsz", yaml.find("unitsz: 8") != std::string::npos);

    // `format: 11` обязан стоять в секции src (в прямом пресете он в dst)
    const size_t srcpos = yaml.find("  src:");
    const size_t dstpos = yaml.find("  dst:");
    const size_t fmtpos = yaml.find("format: 11");

    safeassert("br src section", srcpos != std::string::npos);
    safeassert("br dst section", dstpos != std::string::npos);
    safeassert("br moved format in src", srcpos < fmtpos && fmtpos < dstpos);

    // counter обратного пресета должен совпадать с прямым
    const VHExtTool1Move::MoveFilterConfig br = VHExtTool1Move::PresetClFilterBr();
    const VHExtTool1Move::MoveFilterConfig fwd = VHExtTool1Move::PresetClFilterB();

    safeassert("br counter init", br.counter.init == fwd.counter.init);
    safeassert("br counter step", br.counter.step == fwd.counter.step);
    safeassert("br counter volume", br.counter.volume == fwd.counter.volume);
    safeassert("br counter unitsz", br.counter.unitsz == fwd.counter.unitsz);

    // swap src/dst
    safeassert("br src is fwd dst", br.src.size() == fwd.dst.size());
    safeassert("br dst is fwd src", br.dst.size() == fwd.src.size());
    safeassert("br src format value", br.src[0].format == fwd.dst[0].format);
    safeassert("br dst format value", br.dst[0].format == fwd.src[0].format);
}

/**
 * @brief Проверяет round-trip: прямой пресет, затем обратный восстанавливает данные.
 * @param src Исходный массив.
 * @param fwd Прямая конфигурация.
 * @param br Обратная конфигурация.
 * @param folder Рабочая папка операции.
 */
static void checkRoundTrip(const std::vector<uint8_t> & src,
                           const VHExtTool1Move::MoveFilterConfig & fwd,
                           const VHExtTool1Move::MoveFilterConfig & br,
                           const std::string & folder) {

    const std::vector<uint8_t> moved = runMove(src, fwd, folder + "/fwd");
    safeassert("roundtrip moved differs", moved != src);

    const std::vector<uint8_t> restored = runMove(moved, br, folder + "/br");
    safeassert("roundtrip restored size", restored.size() == src.size());
    safeassert("roundtrip restored content", restored == src);
}

/**
 * @brief Проверяет round-trip обратных пресетов на реальных данных.
 * @param wd Рабочая папка теста.
 */
static void checkRoundTrips(const std::string & wd) {

    const std::vector<uint8_t> cells = VHFSYS::ReadVectorFromFile(MOVE_CELLS_FILE);
    safeassert("cells data readable", !cells.empty());
    checkRoundTrip(cells,
                   VHExtTool1Move::PresetClFilterB(),
                   VHExtTool1Move::PresetClFilterBr(),
                   wd + "/rt_cells");

    const std::vector<uint8_t> zx = VHFSYS::ReadVectorFromFile(MOVE_ZX_FILE);
    safeassert("zx data readable", !zx.empty());
    checkRoundTrip(zx,
                   VHExtTool1Move::PresetZxFilterB(),
                   VHExtTool1Move::PresetZxFilterBr(),
                   wd + "/rt_zx");
}

int main() {

    const std::string wd = workFolder();

    if (VHFSYS::DirExist(wd))
        VHFSYS::RemoveNestedDir(wd);

    safeassert("work folder created", VHFSYS::CreateNestedDir(wd) == vok);

    // 1. Нет папки с утилитами -> errToolNotFound
    VHExternalToolsPath::SetToolsPath(wd + "/notools");
    {
        VHExtTool1Move move;
        const std::vector<uint8_t> src = {0x00, 0x01, 0x02, 0x03};
        const std::vector<uint8_t> yaml =
            VHExtTool1Move::GenerateMoveFilterYamlBytes(VHExtTool1Move::PresetClFilterB());

        safeassert("missing tool -> errToolNotFound",
                   move.CallMoveTool(src, 0, yaml, wd + "/move_missing") ==
                       VHExternalTools::errToolNotFound);
    }

    // 2. Реальная утилита
    VHExternalToolsPath::SetToolsPath(MOVE_TOOLS_DIR);

    if (VHExternalTools::CheckToolMove() != vok) {
        std::cout << "pushk2pre1move not available in " << MOVE_TOOLS_DIR << ": skipped" << std::endl;
        return 0;
    }

    checkYaml();
    checkInverseYaml();
    checkPresets(wd);
    checkRoundTrips(wd);

    std::cout << "TestVHExtTool1Move: all checks passed" << std::endl;
    return 0;
}
