#include "vhexttool3rdrop.hpp"

#include "vhlibfsys/src/vhfsys.hpp"

namespace {

/// @brief Подпапка операции внутри базовой рабочей папки.
const char * const kSubFolder = "/rdrop";

/// @brief Рабочий файл: массив, который обрабатывает утилита.
const char * const kFileSrc = "/rdrp_src.bin";

/// @brief Рабочий файл: RDROP-таблица.
const char * const kFileTbl = "/rdrp_tbl.bin";

/// @brief Рабочий файл: результат утилиты.
const char * const kFileOut = "/rdrp_out.bin";

} // namespace

/**
 * @brief Конструктор VHExtTool3RDrop.
 */
VHExtTool3RDrop::VHExtTool3RDrop() {
}

/**
 * @brief Выполняет split-преобразование через pushk2pre3rdrop.
 * @param arrsrc Исходный массив байт.
 * @param offset Смещение в байтах (утилита использует только для проверки границ).
 * @param count Число блоков (не более 256).
 * @param bsize Размер блока в байтах.
 * @param workingfolder Базовая папка операции (файлы размещаются в подпапке rdrop).
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool3RDrop::CallRDropToolSplit(
    const std::vector<uint8_t> & arrsrc,
    size_t offset,
    size_t count,
    size_t bsize,
    const std::string & workingfolder) {

    dstarr.clear();
    dsttbl.clear();

    if (workingfolder.empty())
        return verror(VHExternalTools::errToolBadParams);

    if (auto err = ValidateBlocks(arrsrc, offset, count, bsize); err != vok)
        return err;

    std::string folder;
    if (auto err = PrepareFolder(workingfolder, folder); err != vok)
        return err;

    if (auto err = WriteFile(folder + kFileSrc, arrsrc, "source"); err != vok)
        return err;

    return SplitRun(folder, offset, count, bsize);
}

/**
 * @brief Выполняет merge-сборку исходного массива через pushk2pre3rdrop.
 * @details Параметры блоков должны совпадать с параметрами split-вызова:
 *          утилита восстанавливает `count` блоков по `bsize` байт от начала
 *          файла, смещение в merge не используется (допускается только 0).
 * @param arrsrc Преобразованный массив байт (результат split).
 * @param arrtbl RDROP-таблица (результат split).
 * @param offset Смещение в байтах; допускается только 0.
 * @param count Число блоков (не более 256).
 * @param bsize Размер блока в байтах.
 * @param workingfolder Базовая папка операции (файлы размещаются в подпапке rdrop).
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool3RDrop::CallRDropToolMerge(
    const std::vector<uint8_t> & arrsrc,
    const std::vector<uint8_t> & arrtbl,
    size_t offset,
    size_t count,
    size_t bsize,
    const std::string & workingfolder) {

    mergedarr.clear();

    if (workingfolder.empty())
        return verror(VHExternalTools::errToolBadParams);

    if (auto err = ValidateBlocks(arrsrc, offset, count, bsize); err != vok)
        return err;

    if (auto err = ValidateMerge(arrtbl, offset); err != vok)
        return err;

    std::string folder;
    if (auto err = PrepareFolder(workingfolder, folder); err != vok)
        return err;

    if (auto err = WriteMergeInputs(folder, arrsrc, arrtbl); err != vok)
        return err;

    return MergeRun(folder, offset, count, bsize, arrsrc.size());
}

/**
 * @brief Возвращает результат последнего CallRDropToolSplit().
 * @return Ссылка на преобразованный массив (пустой при ошибке).
 */
const std::vector<uint8_t> & VHExtTool3RDrop::resultarr() const {
    return dstarr;
}

/**
 * @brief Возвращает RDROP-таблицу последнего CallRDropToolSplit().
 * @return Ссылка на таблицу (пустая при ошибке).
 */
const std::vector<uint8_t> & VHExtTool3RDrop::resulttbl() const {
    return dsttbl;
}

/**
 * @brief Возвращает результат последнего CallRDropToolMerge().
 * @return Ссылка на восстановленный массив (пустой при ошибке).
 */
const std::vector<uint8_t> & VHExtTool3RDrop::merged() const {
    return mergedarr;
}

/**
 * @brief Проверяет параметры блочной операции (split и merge).
 * @details Утилита обрабатывает файл целиком, а таблица слоя имеет 256 байт,
 *          поэтому массивы более 256 блоков обрабатывать нельзя.
 * @param arrsrc Массив байт, который обрабатывает утилита.
 * @param offset Смещение в байтах.
 * @param count Число блоков.
 * @param bsize Размер блока в байтах.
 * @return vok или errToolBadParams.
 */
verr VHExtTool3RDrop::ValidateBlocks(const std::vector<uint8_t> & arrsrc,
                                     size_t offset,
                                     size_t count,
                                     size_t bsize) {

    if (arrsrc.empty() || !bsize || !count || count > maxCells)
        return verror(VHExternalTools::errToolBadParams);

    if ((arrsrc.size() / bsize) > maxCells)
        return verror(VHExternalTools::errToolBadParams);

    if (offset > arrsrc.size())
        return verror(VHExternalTools::errToolBadParams);

    if (count > (arrsrc.size() - offset) / bsize)
        return verror(VHExternalTools::errToolBadParams);

    return vok;
}

/**
 * @brief Проверяет RDROP-таблицу и смещение merge-вызова.
 * @param arrtbl RDROP-таблица.
 * @param offset Смещение в байтах (в merge допускается только 0).
 * @return vok или errToolBadParams.
 */
verr VHExtTool3RDrop::ValidateMerge(const std::vector<uint8_t> & arrtbl,
                                    size_t offset) {

    // Merge-режим утилиты всегда восстанавливает данные от начала файла
    if (offset)
        return verror(VHExternalTools::errToolBadParams);

    // Первый байт таблицы - число слоёв, оно не может превышать 16
    if (arrtbl.empty() || arrtbl[0] > maxLayers)
        return verror(VHExternalTools::errToolBadParams);

    return vok;
}

/**
 * @brief Пересоздаёт рабочую подпапку операции rdrop.
 * @param workingfolder Базовая папка операции.
 * @param outfolder Полный путь к созданной подпапке.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool3RDrop::PrepareFolder(const std::string & workingfolder,
                                   std::string & outfolder) {

    outfolder = workingfolder + kSubFolder;

    if (VHFSYS::DirExist(outfolder)) {
        if (VHFSYS::RemoveNestedDir(outfolder) != vok)
            return verrmsg(VHExternalTools::errToolFolderError,
                           "VHExtTool3RDrop: cant remove old working folder " + outfolder);
    }

    if (VHFSYS::CreateNestedDir(outfolder) != vok)
        return verrmsg(VHExternalTools::errToolFolderError,
                       "VHExtTool3RDrop: cant create working folder " + outfolder);

    return vok;
}

/**
 * @brief Записывает массив в файл рабочей папки.
 * @param filename Путь к файлу.
 * @param data Данные для записи.
 * @param what Назначение файла для текста ошибки.
 * @return vok при успехе, иначе errToolFileError.
 */
verr VHExtTool3RDrop::WriteFile(const std::string & filename,
                                const std::vector<uint8_t> & data,
                                const std::string & what) {

    if (VHFSYS::WriteVectorToFile(filename, data) != vok)
        return verrmsg(VHExternalTools::errToolFileError,
                       "VHExtTool3RDrop: cant write " + what + " file " + filename);

    return vok;
}

/**
 * @brief Записывает входные файлы merge-вызова: данные и RDROP-таблицу.
 * @param folder Рабочая подпапка операции.
 * @param arrsrc Преобразованный массив байт.
 * @param arrtbl RDROP-таблица.
 * @return vok при успехе, иначе errToolFileError.
 */
verr VHExtTool3RDrop::WriteMergeInputs(const std::string & folder,
                                       const std::vector<uint8_t> & arrsrc,
                                       const std::vector<uint8_t> & arrtbl) {

    if (auto err = WriteFile(folder + kFileSrc, arrsrc, "source"); err != vok)
        return err;

    return WriteFile(folder + kFileTbl, arrtbl, "table");
}

/**
 * @brief Вызывает утилиту в режиме split и читает результаты.
 * @param folder Рабочая подпапка операции.
 * @param offset Смещение в байтах.
 * @param count Число блоков.
 * @param bsize Размер блока в байтах.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool3RDrop::SplitRun(const std::string & folder,
                               size_t offset,
                               size_t count,
                               size_t bsize) {

    const std::string tblfile = folder + kFileTbl;
    const std::string outfile = folder + kFileOut;

    const std::vector<std::string> args = {
        "s",
        folder + kFileSrc,
        tblfile,
        outfile,
        std::to_string(offset),
        std::to_string(count),
        std::to_string(bsize)};

    if (auto err = RunTool(args); err != vok)
        return err;

    if (auto err = ReadResult(tblfile, dsttbl); err != vok)
        return err;

    return ReadResult(outfile, dstarr);
}

/**
 * @brief Вызывает утилиту в режиме merge и читает результат.
 * @param folder Рабочая подпапка операции.
 * @param offset Смещение в байтах (всегда 0).
 * @param count Число блоков.
 * @param bsize Размер блока в байтах.
 * @param srcsize Ожидаемый размер восстановленного массива.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool3RDrop::MergeRun(const std::string & folder,
                               size_t offset,
                               size_t count,
                               size_t bsize,
                               size_t srcsize) {

    const std::string outfile = folder + kFileOut;

    const std::vector<std::string> args = {
        "m",
        folder + kFileSrc,
        folder + kFileTbl,
        outfile,
        std::to_string(offset),
        std::to_string(count),
        std::to_string(bsize)};

    if (auto err = RunTool(args); err != vok)
        return err;

    if (auto err = ReadResult(outfile, mergedarr); err != vok)
        return err;

    if (mergedarr.size() != srcsize) {
        mergedarr.clear();
        return verror(VHExternalTools::errToolBadResult);
    }

    return vok;
}

/**
 * @brief Проверяет наличие утилиты и вызывает её с аргументами.
 * @param args Аргументы командной строки утилиты.
 * @return Результат CheckToolRDrop()/CallTool() без подмены кодов.
 */
verr VHExtTool3RDrop::RunTool(const std::vector<std::string> & args) {

    if (auto err = VHExternalTools::CheckToolRDrop(); err != vok)
        return err;

    const std::string toolpath =
        VHExternalTools::GetFullToolPath(VHExternalTools::toolNameRDrp);

    if (toolpath.empty())
        return verror(VHExternalTools::errToolNotFound);

    const std::pair<verr, std::vector<std::string>> execres =
        VHExternalTools::CallTool(toolpath, args);

    return execres.first;
}

/**
 * @brief Читает файл результата и проверяет его на пустоту.
 * @param filename Путь к файлу.
 * @param out Прочитанные данные.
 * @return vok или errToolBadResult.
 */
verr VHExtTool3RDrop::ReadResult(const std::string & filename,
                                 std::vector<uint8_t> & out) {

    out = VHFSYS::ReadVectorFromFile(filename);

    if (out.empty())
        return verror(VHExternalTools::errToolBadResult);

    return vok;
}
