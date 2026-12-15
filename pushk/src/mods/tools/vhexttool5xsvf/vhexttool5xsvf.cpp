#include "vhexttool5xsvf.hpp"

#include "vhlibfsys/src/vhfsys.hpp"

/**
 * @brief Конструктор VHExtTool5XSVF.
 */
VHExtTool5XSVF::VHExtTool5XSVF() {
}

/**
 * @brief Делит XSVF-файл на потоки cmd и data.
 * @param arrsrc Исходный XSVF.
 * @param workingfolder Базовая папка операции.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool5XSVF::CallSplitTool(
    const std::vector<uint8_t> & arrsrc,
    const std::string & workingfolder) {

    Clear();

    if (workingfolder.empty() || arrsrc.empty())
        return verror(VHExternalTools::errToolBadParams);

    std::string folder;
    if (auto err = PrepareFolder(workingfolder, folder); err != vok)
        return err;

    const std::string srcfile = folder + "/xsvf_src.xsvf";
    const std::string cmdfile = folder + "/xsvf_cmd.bin";
    const std::string datafile = folder + "/xsvf_data.bin";

    if (auto err = WriteSource(srcfile, arrsrc, "source"); err != vok)
        return err;

    const std::vector<std::string> args = {
        "-split",
        "-infile", srcfile,
        "-outfile_xsvf_cmd", cmdfile,
        "-outfile_xsvf_data", datafile};

    if (auto err = RunTool(args); err != vok)
        return err;

    if (auto err = ReadResult(cmdfile, cmdarr); err != vok)
        return err;

    return ReadResult(datafile, dataarr);
}

/**
 * @brief Собирает XSVF-файл из потоков cmd и data.
 * @param cmd Поток команд.
 * @param data Поток данных.
 * @param workingfolder Базовая папка операции.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool5XSVF::CallMergeTool(
    const std::vector<uint8_t> & cmd,
    const std::vector<uint8_t> & data,
    const std::string & workingfolder) {

    Clear();

    if (workingfolder.empty() || cmd.empty() || data.empty())
        return verror(VHExternalTools::errToolBadParams);

    std::string folder;
    if (auto err = PrepareFolder(workingfolder, folder); err != vok)
        return err;

    const std::string cmdfile = folder + "/xsvf_in_cmd.bin";
    const std::string datafile = folder + "/xsvf_in_data.bin";
    const std::string outfile = folder + "/xsvf_merged.xsvf";

    if (auto err = WriteSource(cmdfile, cmd, "cmd stream"); err != vok)
        return err;

    if (auto err = WriteSource(datafile, data, "data stream"); err != vok)
        return err;

    const std::vector<std::string> args = {
        "-merge",
        "-infile_xsvf_cmd", cmdfile,
        "-infile_xsvf_data", datafile,
        "-outfile", outfile};

    if (auto err = RunTool(args); err != vok)
        return err;

    return ReadResult(outfile, mergedarr);
}

/**
 * @brief Возвращает поток команд последнего CallSplitTool().
 * @return Ссылка на поток команд.
 */
const std::vector<uint8_t> & VHExtTool5XSVF::cmd() const {
    return cmdarr;
}

/**
 * @brief Возвращает поток данных последнего CallSplitTool().
 * @return Ссылка на поток данных.
 */
const std::vector<uint8_t> & VHExtTool5XSVF::data() const {
    return dataarr;
}

/**
 * @brief Возвращает результат последнего CallMergeTool().
 * @return Ссылка на собранный XSVF.
 */
const std::vector<uint8_t> & VHExtTool5XSVF::merged() const {
    return mergedarr;
}

/**
 * @brief Очищает результаты предыдущих вызовов.
 */
void VHExtTool5XSVF::Clear() {
    cmdarr.clear();
    dataarr.clear();
    mergedarr.clear();
}

/**
 * @brief Пересоздаёт рабочую подпапку операции xsvf.
 * @param workingfolder Базовая папка операции.
 * @param outfolder Полный путь к созданной подпапке.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool5XSVF::PrepareFolder(const std::string & workingfolder,
                                   std::string & outfolder) {

    outfolder = workingfolder + "/xsvf";

    if (VHFSYS::DirExist(outfolder)) {
        if (VHFSYS::RemoveNestedDir(outfolder) != VHFSYS::vok)
            return verrmsg(VHExternalTools::errToolFolderError,
                           "VHExtTool5XSVF: cant remove old working folder " + outfolder);
    }

    if (VHFSYS::CreateNestedDir(outfolder) != VHFSYS::vok)
        return verrmsg(VHExternalTools::errToolFolderError,
                       "VHExtTool5XSVF: cant create working folder " + outfolder);

    return vok;
}

/**
 * @brief Записывает входной файл операции.
 * @param filename Путь к файлу.
 * @param data Данные.
 * @param what Описание файла для сообщения об ошибке.
 * @return vok при успехе, иначе errToolFileError.
 */
verr VHExtTool5XSVF::WriteSource(const std::string & filename,
                                 const std::vector<uint8_t> & data,
                                 const std::string & what) {

    if (VHFSYS::WriteVectorToFile(filename, data) != VHFSYS::vok)
        return verrmsg(VHExternalTools::errToolFileError,
                       "VHExtTool5XSVF: cant write " + what + " file " + filename);

    return vok;
}

/**
 * @brief Проверяет наличие утилиты и вызывает её с аргументами.
 * @param args Аргументы командной строки утилиты.
 * @return Результат CheckTool()/CallTool() без подмены кодов.
 */
verr VHExtTool5XSVF::RunTool(const std::vector<std::string> & args) {

    if (auto err = VHExternalTools::CheckTool(VHExternalTools::ToolType::PreXSVF); err != vok)
        return err;

    const std::string toolpath =
        VHExternalTools::GetToolPath(VHExternalTools::ToolType::PreXSVF);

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
verr VHExtTool5XSVF::ReadResult(const std::string & filename,
                                std::vector<uint8_t> & out) {

    out = VHFSYS::ReadVectorFromFile(filename);

    if (out.empty())
        return verror(VHExternalTools::errToolBadResult);

    return vok;
}
