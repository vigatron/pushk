#include "vhexttool4bf16.hpp"

#include "vhlibfsys/src/vhfsys.hpp"

/**
 * @brief Конструктор VHExtTool4BF16.
 */
VHExtTool4BF16::VHExtTool4BF16() {
}

/**
 * @brief Разделяет массив BF16 на пять выходных массивов.
 * @param arrsrc Исходный массив.
 * @param workingfolder Базовая папка операции.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool4BF16::CallSplitTool(
    const std::vector<uint8_t> & arrsrc,
    const std::string & workingfolder) {

    res = SplitResult{};

    if (workingfolder.empty() || arrsrc.empty() || (arrsrc.size() % 2) != 0)
        return verror(VHExternalTools::errToolBadParams);

    std::string folder;
    if (auto err = PrepareFolder(workingfolder, folder); err != vok)
        return err;

    std::string srcfile;
    if (auto err = WriteSource(folder, arrsrc, srcfile); err != vok)
        return err;

    const std::string s1file = folder + "/bf16_s1.bin";
    const std::string s8file = folder + "/bf16_s8.bin";
    const std::string e8file = folder + "/bf16_e8.bin";
    const std::string m8file = folder + "/bf16_m8.bin";
    const std::string sm8file = folder + "/bf16_sm8.bin";

    const std::vector<std::string> args = {
        "-infile", srcfile,
        "-outfile_bf16_s1", s1file,
        "-outfile_bf16_s8", s8file,
        "-outfile_bf16_e8", e8file,
        "-outfile_bf16_m8", m8file,
        "-outfile_bf16_sm8", sm8file};

    if (auto err = RunTool(args); err != vok)
        return err;

    if (auto err = ReadResult(s1file, res.s1); err != vok)
        return err;

    if (auto err = ReadResult(s8file, res.s8); err != vok)
        return err;

    if (auto err = ReadResult(e8file, res.e8); err != vok)
        return err;

    if (auto err = ReadResult(m8file, res.m8); err != vok)
        return err;

    if (auto err = ReadResult(sm8file, res.sm8); err != vok)
        return err;

    return ValidateSizes(res, arrsrc.size());
}

/**
 * @brief Возвращает результат последнего успешного вызова.
 * @return Ссылка на структуру с пятью массивами.
 */
const VHExtTool4BF16::SplitResult & VHExtTool4BF16::result() const {
    return res;
}

/**
 * @brief Возвращает число BF16-значений для размера входа.
 * @param srcbytes Размер входного массива в байтах.
 * @return srcbytes / 2.
 */
size_t VHExtTool4BF16::ValueCount(size_t srcbytes) {
    return srcbytes / 2;
}

/**
 * @brief Пересоздаёт рабочую подпапку операции bf16.
 * @param workingfolder Базовая папка операции.
 * @param outfolder Полный путь к созданной подпапке.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool4BF16::PrepareFolder(const std::string & workingfolder,
                                   std::string & outfolder) {

    outfolder = workingfolder + "/bf16";

    if (VHFSYS::DirExist(outfolder)) {
        if (VHFSYS::RemoveNestedDir(outfolder) != VHFSYS::vok)
            return verrmsg(VHExternalTools::errToolFolderError,
                           "VHExtTool4BF16: cant remove old working folder " + outfolder);
    }

    if (VHFSYS::CreateNestedDir(outfolder) != VHFSYS::vok)
        return verrmsg(VHExternalTools::errToolFolderError,
                       "VHExtTool4BF16: cant create working folder " + outfolder);

    return vok;
}

/**
 * @brief Записывает исходный массив в файл рабочей папки.
 * @param folder Рабочая папка операции.
 * @param arrsrc Исходный массив.
 * @param outsrcfile Путь к созданному файлу.
 * @return vok при успехе, иначе код ошибки.
 */
verr VHExtTool4BF16::WriteSource(const std::string & folder,
                                 const std::vector<uint8_t> & arrsrc,
                                 std::string & outsrcfile) {

    outsrcfile = folder + "/bf16_src.bin";

    if (VHFSYS::WriteVectorToFile(outsrcfile, arrsrc) != VHFSYS::vok)
        return verrmsg(VHExternalTools::errToolFileError,
                       "VHExtTool4BF16: cant write source file " + outsrcfile);

    return vok;
}

/**
 * @brief Проверяет наличие утилиты и вызывает её с аргументами.
 * @param args Аргументы командной строки утилиты.
 * @return Результат CheckTool()/CallTool() без подмены кодов.
 */
verr VHExtTool4BF16::RunTool(const std::vector<std::string> & args) {

    if (auto err = VHExternalTools::CheckTool(VHExternalTools::ToolType::PreBF16); err != vok)
        return err;

    const std::string toolpath =
        VHExternalTools::GetToolPath(VHExternalTools::ToolType::PreBF16);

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
verr VHExtTool4BF16::ReadResult(const std::string & filename,
                                std::vector<uint8_t> & out) {

    out = VHFSYS::ReadVectorFromFile(filename);

    if (out.empty())
        return verror(VHExternalTools::errToolBadResult);

    return vok;
}

/**
 * @brief Проверяет размеры пяти выходных массивов.
 * @param value Результат разделения.
 * @param srcbytes Размер исходного массива в байтах.
 * @return vok или errToolBadResult.
 */
verr VHExtTool4BF16::ValidateSizes(const SplitResult & value, size_t srcbytes) {

    const size_t values = ValueCount(srcbytes);
    const size_t s1bytes = (values + 7) / 8;

    if (value.s1.size() != s1bytes)
        return verror(VHExternalTools::errToolBadResult);

    if (value.s8.size() != values || value.e8.size() != values ||
        value.m8.size() != values || value.sm8.size() != values)
        return verror(VHExternalTools::errToolBadResult);

    return vok;
}
