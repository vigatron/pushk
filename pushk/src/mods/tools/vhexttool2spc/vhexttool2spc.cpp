#include "vhexttool2spc.hpp"

#include "vhlibfsys/src/vhfsys.hpp"

#include <cstring>
#include <filesystem>
#include <limits>
#include <system_error>

/**
 * @brief Конструктор VHExtTool2Spc.
 */
VHExtTool2Spc::VHExtTool2Spc() {
}

/**
 * @brief Выполняет анализ массива байт через pushk2pre2spc.
 * @param arrsrc Исходный массив байт (записывается в рабочую папку).
 * @param offset Смещение в массиве (0..65535).
 * @param length Число анализируемых байт, 0 — до конца массива.
 * @param workingfolder Базовая папка операции (файлы размещаются в подпапке spc).
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool2Spc::CallSpcTool(
    const std::vector<uint8_t> & arrsrc,
    size_t offset,
    size_t length,
    const std::string & workingfolder) {

    res = SpectrumResult{};

    if (workingfolder.empty())
        return verror(errorSpcBadParams);

    if (auto err = ValidateBounds(arrsrc.size(), offset, length); err != vok)
        return err;

    std::string folder;
    if (auto err = PrepareFolder(workingfolder, folder); err != vok)
        return err;

    std::string srcfile;
    if (auto err = WriteSource(folder, arrsrc, srcfile); err != vok)
        return err;

    const std::string statfile = folder + "/spc_stat.bin";

    if (auto err = RunTool(srcfile, offset, length, statfile); err != vok)
        return err;

    if (auto err = ReadStatFile(statfile); err != vok)
        return err;

    BuildPresence();
    return vok;
}

/**
 * @brief Выполняет анализ существующего файла через pushk2pre2spc.
 * @param srcfile Путь к исходному файлу.
 * @param offset Смещение в файле (0..65535).
 * @param length Число анализируемых байт, 0 — до конца файла.
 * @param workingfolder Базовая папка операции (файлы размещаются в подпапке spc).
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool2Spc::CallSpcToolFile(
    const std::string & srcfile,
    size_t offset,
    size_t length,
    const std::string & workingfolder) {

    res = SpectrumResult{};

    if (workingfolder.empty() || srcfile.empty())
        return verror(errorSpcBadParams);

    std::error_code ec;
    const std::uintmax_t fsize = std::filesystem::file_size(srcfile, ec);
    if (ec)
        return verror(errorSpcBadParams);

    if (fsize > std::numeric_limits<size_t>::max())
        return verror(errorSpcBadParams);

    if (auto err = ValidateBounds(static_cast<size_t>(fsize), offset, length); err != vok)
        return err;

    std::string folder;
    if (auto err = PrepareFolder(workingfolder, folder); err != vok)
        return err;

    const std::string statfile = folder + "/spc_stat.bin";

    if (auto err = RunTool(srcfile, offset, length, statfile); err != vok)
        return err;

    if (auto err = ReadStatFile(statfile); err != vok)
        return err;

    BuildPresence();
    return vok;
}

/**
 * @brief Возвращает результат последнего успешного вызова.
 * @return Ссылка на структуру спектра.
 */
const VHExtTool2Spc::SpectrumResult & VHExtTool2Spc::result() const {
    return res;
}

/**
 * @brief Проверяет размер источника, лимит offset и границы блока.
 * @param srcsize Размер источника в байтах.
 * @param offset Смещение в источнике.
 * @param length Число байт, 0 — до конца источника.
 * @return vok или errorSpcBadParams.
 */
verr VHExtTool2Spc::ValidateBounds(size_t srcsize, size_t offset, size_t length) {

    if (srcsize == 0)
        return verror(errorSpcBadParams);

    if (offset > maxOffset || offset >= srcsize)
        return verror(errorSpcBadParams);

    if (length != 0 && length > srcsize - offset)
        return verror(errorSpcBadParams);

    return vok;
}

/**
 * @brief Пересоздаёт рабочую подпапку операции.
 * @param workingfolder Базовая папка операции.
 * @param outfolder Полный путь к созданной подпапке spc.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool2Spc::PrepareFolder(const std::string & workingfolder, std::string & outfolder) {

    outfolder = workingfolder + "/spc";

    if (VHFSYS::DirExist(outfolder)) {
        if (VHFSYS::RemoveNestedDir(outfolder) != VHFSYS::vok)
            return verrmsg(VHExternalTools::errToolFolderError, "VHExtTool2Spc: cant remove old working folder " + outfolder);
    }

    if (VHFSYS::CreateNestedDir(outfolder) != VHFSYS::vok)
        return verrmsg(VHExternalTools::errToolFolderError, "VHExtTool2Spc: cant create working folder " + outfolder);

    return vok;
}

/**
 * @brief Записывает исходный массив в файл рабочей папки.
 * @param folder Рабочая папка операции.
 * @param arrsrc Исходный массив байт.
 * @param outsrcfile Путь к созданному файлу.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool2Spc::WriteSource(const std::string & folder,
                                const std::vector<uint8_t> & arrsrc,
                                std::string & outsrcfile) {

    outsrcfile = folder + "/spc_src.bin";

    if (VHFSYS::WriteVectorToFile(outsrcfile, arrsrc) != VHFSYS::vok)
        return verrmsg(VHExternalTools::errToolFileError, "VHExtTool2Spc: cant write source file " + outsrcfile);

    return vok;
}

/**
 * @brief Проверяет утилиту и вызывает её с параметрами анализа.
 * @param srcfile Исходный файл.
 * @param offset Смещение.
 * @param length Число байт (0 — до конца файла).
 * @param statfile Путь к выходному stat-файлу.
 * @return Результат CheckToolSpc()/CallTool() без подмены кодов.
 */
verr VHExtTool2Spc::RunTool(const std::string & srcfile,
                            size_t offset,
                            size_t length,
                            const std::string & statfile) {

    if (auto err = VHExternalTools::CheckToolSpc(); err != vok)
        return err;

    const std::string toolPath = VHExternalTools::GetFullToolPath(VHExternalTools::toolNameSpct);
    if (toolPath.empty())
        return verror(VHExternalTools::errToolNotFound);

    const std::vector<std::string> args = {
        "-srcfile", srcfile,
        "-offset", std::to_string(offset),
        "-size", std::to_string(length),
        "-statfile", statfile};

    const std::pair<verr, std::vector<std::string>> execres =
        VHExternalTools::CallTool(toolPath, args);

    return execres.first;
}

/**
 * @brief Читает stat-файл в spectrum результата.
 * @param statfile Путь к stat-файлу.
 * @return vok или errorSpcBadStatFile.
 */
verr VHExtTool2Spc::ReadStatFile(const std::string & statfile) {

    const std::vector<uint8_t> raw = VHFSYS::ReadVectorFromFile(statfile);

    if (raw.size() != statFileBytes)
        return verror(errorSpcBadStatFile);

    std::memcpy(res.spectrum.data(), raw.data(), statFileBytes);
    return vok;
}

/**
 * @brief Заполняет presence и distinct по прочитанному спектру.
 */
void VHExtTool2Spc::BuildPresence() {

    res.distinct = 0;

    for (size_t sym = 0; sym < res.spectrum.size(); sym++) {
        const bool present = res.spectrum[sym] != 0;

        res.presence[sym] = present ? 1 : 0;

        if (present)
            res.distinct++;
    }
}
