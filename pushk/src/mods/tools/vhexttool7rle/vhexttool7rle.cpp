#include "vhexttool7rle.hpp"

#include "vhlibfsys/src/vhfsys.hpp"

/**
 * @brief Конструктор VHExtTool7RLE.
 */
VHExtTool7RLE::VHExtTool7RLE() {
}

/**
 * @brief Упаковывает массив в b-mode (буферный режим).
 * @param arrsrc Исходный массив байт.
 * @param workingfolder Базовая папка операции.
 * @param opt Пороги RLE.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool7RLE::CallPackTool(
    const std::vector<uint8_t> & arrsrc,
    const std::string & workingfolder) {

    return CallPackTool(arrsrc, workingfolder, PackOptions{});
}

/**
 * @brief Упаковывает массив в b-mode с заданными порогами RLE.
 * @param arrsrc Исходный массив байт.
 * @param workingfolder Базовая папка операции.
 * @param opt Пороги RLE.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool7RLE::CallPackTool(
    const std::vector<uint8_t> & arrsrc,
    const std::string & workingfolder,
    const PackOptions & opt) {

    Clear();

    if (workingfolder.empty() || arrsrc.empty())
        return verror(VHExternalTools::errToolBadParams);

    if (auto err = ValidateOptions(opt); err != vok)
        return err;

    std::string folder;
    if (auto err = PrepareFolder(workingfolder, folder); err != vok)
        return err;

    const std::string srcfile = folder + "/rle_src.bin";
    const std::string outfile = folder + "/rle_packed.bin";

    if (auto err = WriteSource(srcfile, arrsrc, "source"); err != vok)
        return err;

    const std::vector<std::string> args = {
        "-pack", "-modeb", "-force",
        "-infile", srcfile,
        "-outfile", outfile,
        "-minrle", std::to_string(opt.minrle),
        "-maxrle", std::to_string(opt.maxrle)};

    if (auto err = RunTool(args); err != vok)
        return err;

    return ReadResult(outfile, packedarr);
}

/**
 * @brief Распаковывает поток b/s-mode.
 * @param packed Упакованный поток.
 * @param workingfolder Базовая папка операции.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool7RLE::CallUnpackTool(
    const std::vector<uint8_t> & packed,
    const std::string & workingfolder) {

    Clear();

    if (workingfolder.empty() || packed.empty())
        return verror(VHExternalTools::errToolBadParams);

    std::string folder;
    if (auto err = PrepareFolder(workingfolder, folder); err != vok)
        return err;

    const std::string infile = folder + "/rle_packed.bin";
    const std::string outfile = folder + "/rle_unpacked.bin";

    if (auto err = WriteSource(infile, packed, "packed stream"); err != vok)
        return err;

    const std::vector<std::string> args = {
        "-unpack", "-modeb", "-force",
        "-infile", infile,
        "-outfile", outfile};

    if (auto err = RunTool(args); err != vok)
        return err;

    return ReadResult(outfile, unpackedarr);
}

/**
 * @brief Упаковывает массив в d-mode (дуальный режим ctl + dat).
 * @param arrsrc Исходный массив байт.
 * @param workingfolder Базовая папка операции.
 * @param opt Пороги RLE.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool7RLE::CallPackDualTool(
    const std::vector<uint8_t> & arrsrc,
    const std::string & workingfolder) {

    return CallPackDualTool(arrsrc, workingfolder, PackOptions{});
}

/**
 * @brief Упаковывает массив в d-mode с заданными порогами RLE.
 * @param arrsrc Исходный массив байт.
 * @param workingfolder Базовая папка операции.
 * @param opt Пороги RLE.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool7RLE::CallPackDualTool(
    const std::vector<uint8_t> & arrsrc,
    const std::string & workingfolder,
    const PackOptions & opt) {

    Clear();

    if (workingfolder.empty() || arrsrc.empty())
        return verror(VHExternalTools::errToolBadParams);

    if (auto err = ValidateOptions(opt); err != vok)
        return err;

    std::string folder;
    if (auto err = PrepareFolder(workingfolder, folder); err != vok)
        return err;

    const std::string srcfile = folder + "/rle_src.bin";
    const std::string outctl = folder + "/rle_out.ctl";
    const std::string outdat = folder + "/rle_out.dat";

    if (auto err = WriteSource(srcfile, arrsrc, "source"); err != vok)
        return err;

    const std::vector<std::string> args = {
        "-pack", "-moded", "-force",
        "-infile", srcfile,
        "-outfile_ctl", outctl,
        "-outfile_dat", outdat,
        "-minrle", std::to_string(opt.minrle),
        "-maxrle", std::to_string(opt.maxrle)};

    if (auto err = RunTool(args); err != vok)
        return err;

    if (auto err = ReadResult(outctl, ctlarr); err != vok)
        return err;

    return ReadResult(outdat, datarr);
}

/**
 * @brief Распаковывает пару потоков ctl + dat (d-mode).
 * @param ctl Управляющий поток.
 * @param dat Поток данных.
 * @param workingfolder Базовая папка операции.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool7RLE::CallUnpackDualTool(
    const std::vector<uint8_t> & ctl,
    const std::vector<uint8_t> & dat,
    const std::string & workingfolder) {

    Clear();

    if (workingfolder.empty() || ctl.empty() || dat.empty())
        return verror(VHExternalTools::errToolBadParams);

    std::string folder;
    if (auto err = PrepareFolder(workingfolder, folder); err != vok)
        return err;

    const std::string inctl = folder + "/rle_in.ctl";
    const std::string indat = folder + "/rle_in.dat";
    const std::string outfile = folder + "/rle_unpacked.bin";

    if (auto err = WriteSource(inctl, ctl, "ctl stream"); err != vok)
        return err;

    if (auto err = WriteSource(indat, dat, "dat stream"); err != vok)
        return err;

    const std::vector<std::string> args = {
        "-unpack", "-moded", "-force",
        "-infile_ctl", inctl,
        "-infile_dat", indat,
        "-outfile", outfile};

    if (auto err = RunTool(args); err != vok)
        return err;

    return ReadResult(outfile, unpackedarr);
}

/**
 * @brief Возвращает результат последнего CallPackTool().
 * @return Ссылка на упакованный массив.
 */
const std::vector<uint8_t> & VHExtTool7RLE::packed() const {
    return packedarr;
}

/**
 * @brief Возвращает результат последнего unpack-вызова.
 * @return Ссылка на распакованный массив.
 */
const std::vector<uint8_t> & VHExtTool7RLE::unpacked() const {
    return unpackedarr;
}

/**
 * @brief Возвращает ctl-поток последнего CallPackDualTool().
 * @return Ссылка на управляющий поток.
 */
const std::vector<uint8_t> & VHExtTool7RLE::ctl() const {
    return ctlarr;
}

/**
 * @brief Возвращает dat-поток последнего CallPackDualTool().
 * @return Ссылка на поток данных.
 */
const std::vector<uint8_t> & VHExtTool7RLE::dat() const {
    return datarr;
}

/**
 * @brief Очищает результаты предыдущих вызовов.
 */
void VHExtTool7RLE::Clear() {
    packedarr.clear();
    unpackedarr.clear();
    ctlarr.clear();
    datarr.clear();
}

/**
 * @brief Проверяет пороги RLE.
 * @param opt Пороги RLE.
 * @return vok или errToolBadConfig.
 */
verr VHExtTool7RLE::ValidateOptions(const PackOptions & opt) {

    if (opt.minrle < 4 || opt.minrle > 64)
        return verror(VHExternalTools::errToolBadConfig);

    if (opt.maxrle < 4 || opt.maxrle > 127)
        return verror(VHExternalTools::errToolBadConfig);

    if (opt.minrle > opt.maxrle)
        return verror(VHExternalTools::errToolBadConfig);

    return vok;
}

/**
 * @brief Пересоздаёт рабочую подпапку операции rle.
 * @param workingfolder Базовая папка операции.
 * @param outfolder Полный путь к созданной подпапке.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool7RLE::PrepareFolder(const std::string & workingfolder,
                                  std::string & outfolder) {

    outfolder = workingfolder + "/rle";

    if (VHFSYS::DirExist(outfolder)) {
        if (VHFSYS::RemoveNestedDir(outfolder) != VHFSYS::vok)
            return verrmsg(VHExternalTools::errToolFolderError,
                           "VHExtTool7RLE: cant remove old working folder " + outfolder);
    }

    if (VHFSYS::CreateNestedDir(outfolder) != VHFSYS::vok)
        return verrmsg(VHExternalTools::errToolFolderError,
                       "VHExtTool7RLE: cant create working folder " + outfolder);

    return vok;
}

/**
 * @brief Записывает входной файл операции.
 * @param filename Путь к файлу.
 * @param data Данные.
 * @param what Описание файла для сообщения об ошибке.
 * @return vok при успехе, иначе errToolFileError.
 */
verr VHExtTool7RLE::WriteSource(const std::string & filename,
                                const std::vector<uint8_t> & data,
                                const std::string & what) {

    if (VHFSYS::WriteVectorToFile(filename, data) != VHFSYS::vok)
        return verrmsg(VHExternalTools::errToolFileError,
                       "VHExtTool7RLE: cant write " + what + " file " + filename);

    return vok;
}

/**
 * @brief Проверяет наличие утилиты и вызывает её с аргументами.
 * @param args Аргументы командной строки утилиты.
 * @return Результат CheckTool()/CallTool() без подмены кодов.
 */
verr VHExtTool7RLE::RunTool(const std::vector<std::string> & args) {

    if (auto err = VHExternalTools::CheckTool(VHExternalTools::ToolType::PreRLE); err != vok)
        return err;

    const std::string toolpath =
        VHExternalTools::GetToolPath(VHExternalTools::ToolType::PreRLE);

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
verr VHExtTool7RLE::ReadResult(const std::string & filename,
                               std::vector<uint8_t> & out) {

    out = VHFSYS::ReadVectorFromFile(filename);

    if (out.empty())
        return verror(VHExternalTools::errToolBadResult);

    return vok;
}
