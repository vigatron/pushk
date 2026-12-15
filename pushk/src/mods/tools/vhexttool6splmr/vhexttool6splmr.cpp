#include "vhexttool6splmr.hpp"

#include "vhlibfsys/src/vhfsys.hpp"

#include <limits>
#include <sstream>

/**
 * @brief Конструктор VHExtTool6Splmr.
 */
VHExtTool6Splmr::VHExtTool6Splmr() {
}

/**
 * @brief Делит массив на части заданных размеров через pushk2pre6splmr.
 * @param arrsrc Исходный массив байт.
 * @param partsizes Размеры частей в байтах.
 * @param workingfolder Базовая папка операции.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool6Splmr::CallSplitTool(
    const std::vector<uint8_t> & arrsrc,
    const std::vector<size_t> & partsizes,
    const std::string & workingfolder) {

    partarr.clear();
    mergedarr.clear();

    if (workingfolder.empty())
        return verror(VHExternalTools::errToolBadParams);

    if (auto err = ValidateParts(arrsrc, partsizes); err != vok)
        return err;

    std::string folder;
    if (auto err = PrepareFolder(workingfolder, folder); err != vok)
        return err;

    std::string srcfile;
    if (auto err = WriteSource(folder, arrsrc, srcfile); err != vok)
        return err;

    const std::vector<std::string> args = {
        "-split",
        "-splitfile", srcfile,
        "-splitfolder", folder,
        "-splitarr", BuildSplitArr(partsizes)};

    if (auto err = RunTool(args); err != vok)
        return err;

    for (size_t idx = 0; idx < partsizes.size(); idx++) {
        std::vector<uint8_t> part;
        const std::string partfile = folder + "/splmr_src.bin.vhpart" + std::to_string(idx);

        if (auto err = ReadResult(partfile, part); err != vok)
            return err;

        partarr.push_back(std::move(part));
    }

    return vok;
}

/**
 * @brief Собирает исходный массив из частей через pushk2pre6splmr.
 * @param parts Части в порядке следования.
 * @param workingfolder Базовая папка операции.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool6Splmr::CallMergeTool(
    const std::vector<std::vector<uint8_t>> & parts,
    const std::string & workingfolder) {

    partarr.clear();
    mergedarr.clear();

    if (workingfolder.empty() || parts.empty())
        return verror(VHExternalTools::errToolBadParams);

    size_t sum = 0;
    for (const std::vector<uint8_t> & part : parts) {
        if (part.empty() || part.size() > std::numeric_limits<size_t>::max() - sum)
            return verror(VHExternalTools::errToolBadParams);
        sum += part.size();
    }

    std::string folder;
    if (auto err = PrepareFolder(workingfolder, folder); err != vok)
        return err;

    std::string mergefile;
    if (auto err = WriteParts(folder, parts, mergefile); err != vok)
        return err;

    const std::vector<std::string> args = {
        "-merge",
        "-mergefile", mergefile,
        "-mergefolder", folder,
        "-mergecount", std::to_string(parts.size())};

    if (auto err = RunTool(args); err != vok)
        return err;

    if (auto err = ReadResult(mergefile, mergedarr); err != vok)
        return err;

    if (mergedarr.size() != sum)
        return verror(VHExternalTools::errToolBadResult);

    return vok;
}

/**
 * @brief Возвращает части последнего успешного CallSplitTool().
 * @return Ссылка на массив частей.
 */
const std::vector<std::vector<uint8_t>> & VHExtTool6Splmr::parts() const {
    return partarr;
}

/**
 * @brief Возвращает результат последнего успешного CallMergeTool().
 * @return Ссылка на собранный массив.
 */
const std::vector<uint8_t> & VHExtTool6Splmr::merged() const {
    return mergedarr;
}

/**
 * @brief Проверяет размеры частей и их сумму.
 * @param arrsrc Исходный массив.
 * @param partsizes Размеры частей.
 * @return vok или errToolBadParams.
 */
verr VHExtTool6Splmr::ValidateParts(const std::vector<uint8_t> & arrsrc,
                                    const std::vector<size_t> & partsizes) {

    if (arrsrc.empty() || partsizes.empty())
        return verror(VHExternalTools::errToolBadParams);

    size_t sum = 0;
    for (const size_t size : partsizes) {
        if (size == 0 || size > arrsrc.size() - sum)
            return verror(VHExternalTools::errToolBadParams);
        sum += size;
    }

    if (sum != arrsrc.size())
        return verror(VHExternalTools::errToolBadParams);

    return vok;
}

/**
 * @brief Формирует строку размеров частей для -splitarr.
 * @param partsizes Размеры частей.
 * @return Строка вида "6144.768".
 */
std::string VHExtTool6Splmr::BuildSplitArr(const std::vector<size_t> & partsizes) {

    std::ostringstream oss;

    for (size_t idx = 0; idx < partsizes.size(); idx++) {
        if (idx)
            oss << '.';
        oss << partsizes[idx];
    }

    return oss.str();
}

/**
 * @brief Пересоздаёт рабочую подпапку операции splmr.
 * @param workingfolder Базовая папка операции.
 * @param outfolder Полный путь к созданной подпапке.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool6Splmr::PrepareFolder(const std::string & workingfolder,
                                    std::string & outfolder) {

    outfolder = workingfolder + "/splmr";

    if (VHFSYS::DirExist(outfolder)) {
        if (VHFSYS::RemoveNestedDir(outfolder) != VHFSYS::vok)
            return verrmsg(VHExternalTools::errToolFolderError,
                           "VHExtTool6Splmr: cant remove old working folder " + outfolder);
    }

    if (VHFSYS::CreateNestedDir(outfolder) != VHFSYS::vok)
        return verrmsg(VHExternalTools::errToolFolderError,
                       "VHExtTool6Splmr: cant create working folder " + outfolder);

    return vok;
}

/**
 * @brief Записывает исходный массив в файл рабочей папки.
 * @param folder Рабочая папка операции.
 * @param arrsrc Исходный массив.
 * @param outsrcfile Путь к созданному файлу.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool6Splmr::WriteSource(const std::string & folder,
                                  const std::vector<uint8_t> & arrsrc,
                                  std::string & outsrcfile) {

    outsrcfile = folder + "/splmr_src.bin";

    if (VHFSYS::WriteVectorToFile(outsrcfile, arrsrc) != VHFSYS::vok)
        return verrmsg(VHExternalTools::errToolFileError,
                       "VHExtTool6Splmr: cant write source file " + outsrcfile);

    return vok;
}

/**
 * @brief Записывает части для merge в рабочую папку.
 * @param folder Рабочая папка операции.
 * @param parts Части в порядке следования.
 * @param outmergefile Путь к файлу, который создаст утилита.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool6Splmr::WriteParts(const std::string & folder,
                                 const std::vector<std::vector<uint8_t>> & parts,
                                 std::string & outmergefile) {

    outmergefile = folder + "/splmr_out.bin";

    for (size_t idx = 0; idx < parts.size(); idx++) {
        const std::string partfile = outmergefile + ".vhpart" + std::to_string(idx);

        if (VHFSYS::WriteVectorToFile(partfile, parts[idx]) != VHFSYS::vok)
            return verrmsg(VHExternalTools::errToolFileError,
                           "VHExtTool6Splmr: cant write part file " + partfile);
    }

    return vok;
}

/**
 * @brief Проверяет наличие утилиты и вызывает её с аргументами.
 * @param args Аргументы командной строки утилиты.
 * @return Результат CheckTool()/CallTool() без подмены кодов.
 */
verr VHExtTool6Splmr::RunTool(const std::vector<std::string> & args) {

    if (auto err = VHExternalTools::CheckTool(VHExternalTools::ToolType::PreSplMr); err != vok)
        return err;

    const std::string toolpath =
        VHExternalTools::GetToolPath(VHExternalTools::ToolType::PreSplMr);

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
verr VHExtTool6Splmr::ReadResult(const std::string & filename,
                                 std::vector<uint8_t> & out) {

    out = VHFSYS::ReadVectorFromFile(filename);

    if (out.empty())
        return verror(VHExternalTools::errToolBadResult);

    return vok;
}
