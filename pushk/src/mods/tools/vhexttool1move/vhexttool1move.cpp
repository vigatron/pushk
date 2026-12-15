#include "vhexttool1move.hpp"

#include "vhlibfsys/src/vhfsys.hpp"

// ===== Preset Implementations =====

VHExtTool1Move::MoveFilterConfig VHExtTool1Move::PresetClFilterB() {
    MoveFilterConfig cfg;
    cfg.counter = {0, 1, 2048, 8};
    cfg.src = {{8, 8}, {3, 2048}};
    cfg.dst = {{11, 8}};
    return cfg;
}

VHExtTool1Move::MoveFilterConfig VHExtTool1Move::PresetZxFilterB() {
    MoveFilterConfig cfg;
    cfg.counter = {0, 1, 6144, 1};
    cfg.src = {{2, 2048}, {3, 32}, {5, 1}, {3, 256}};
    cfg.dst = {{14, 1}};
    return cfg;
}

VHExtTool1Move::MoveFilterConfig VHExtTool1Move::PresetClFilterBr() {
    return InverseMoveFilterConfig(PresetClFilterB());
}

VHExtTool1Move::MoveFilterConfig VHExtTool1Move::PresetZxFilterBr() {
    return InverseMoveFilterConfig(PresetZxFilterB());
}

VHExtTool1Move::MoveFilterConfig VHExtTool1Move::InverseMoveFilterConfig(const MoveFilterConfig &cfg) {
    MoveFilterConfig inverse;
    inverse.counter = cfg.counter;
    inverse.src = cfg.dst;
    inverse.dst = cfg.src;
    return inverse;
}

// ===== YAML Generation =====

std::string VHExtTool1Move::GenerateMoveFilterYaml(const MoveFilterConfig& cfg) {
    std::ostringstream oss;

    oss << "counter:\n"
        << "  init: " << cfg.counter.init << "\n"
        << "  step: " << cfg.counter.step << "\n"
        << "  volume: " << cfg.counter.volume << "\n"
        << "  unitsz: " << cfg.counter.unitsz << "\n\n"
        << "transform:\n"
        << "  src:\n";

    for (const auto& entry : cfg.src) {
        oss << "    - format: " << entry.format << "\n"
            << "      scaler: " << entry.scaler << "\n";
    }

    oss << "  dst:\n";
    for (const auto& entry : cfg.dst) {
        oss << "    - format: " << entry.format << "\n"
            << "      scaler: " << entry.scaler << "\n";
    }

    return oss.str();
}

std::vector<uint8_t> VHExtTool1Move::GenerateMoveFilterYamlBytes(const MoveFilterConfig& cfg) {
    std::string yaml = GenerateMoveFilterYaml(cfg);
    return std::vector<uint8_t>(yaml.begin(), yaml.end());
}

// 1. Create folder
// 2. Copy src file
// 3. Copy transform YAML config file
// 4. Call tool
// 5. Read result file

/**
 * @brief Конструктор VHExtTool1Move.
 */
VHExtTool1Move::VHExtTool1Move() {
}

/**
 * @brief Вызывает утилиту pushk2pre1move для преобразования данных.
 * @param arrsrc Исходный массив байт.
 * @param offset Смещение в исходном массиве.
 * @param arryml YAML конфигурация преобразования.
 * @param operationid Идентификатор операции.
 * @return vok при успешном завершении, иначе код ошибки.
 */
verr VHExtTool1Move::CallMoveTool(
    const std::vector<uint8_t> &arrsrc,
    const size_t offset,
    const std::vector<uint8_t> &arryml,
    const std::string & workingfolder) {

    // Check is tool available
    if (auto err = VHExternalTools::CheckToolMove(); err != vok)
        return verror(VHExternalTools::errToolNotFound);

    // Use subfolder "move" to isolate from other tools (scn1svgout, etc.)
    std::string moveFolder = workingfolder + "/move";

    // Delete previous if exist
    if (VHFSYS::DirExist(moveFolder))
    {
        if(VHFSYS::RemoveNestedDir(moveFolder) != vok)
            return verrmsg(VHExternalTools::errToolFolderError, "VHExtTool1Move: Cant remove old move tool folder " + moveFolder);
    }

    //
    if(VHFSYS::CreateNestedDir(moveFolder) != vok)
    {
        return verrmsg(VHExternalTools::errToolFolderError, "VHExtTool1Move: Cant create move filter folder " + moveFolder);
    }

    //
    std::string srcFile;
    std::string cfgFile;
    std::string dstFile;
    if (auto err = WriteInputFiles(moveFolder, arrsrc, arryml, srcFile, cfgFile, dstFile); err != vok) return err;

    const std::string bintoolWithFullPath = VHExternalTools::GetFullToolPath(VHExternalTools::toolNameMove);
    if (bintoolWithFullPath.empty())
        return verror(VHExternalTools::errToolNotFound);

    const std::vector<std::string> args = {srcFile, std::to_string(offset), cfgFile, dstFile};
    if (auto err = ExecuteTool(bintoolWithFullPath, args); err != vok) return err;

    return ReadResultFile(dstFile);
}

// ===== Private Helper Methods =====

verr VHExtTool1Move::WriteInputFiles(const std::string& folder,
                                    const std::vector<uint8_t>& arrsrc,
                                    const std::vector<uint8_t>& arryml,
                                    std::string& outSrcFile,
                                    std::string& outCfgFile,
                                    std::string& outDstFile) {
    outSrcFile = folder + "/pushk_src_file.bin";
    outCfgFile = folder + "/pushk_yml_file.yml";
    outDstFile = folder + "/pushk_dst_file.bin";

    if (VHFSYS::WriteVectorToFile(outSrcFile, arrsrc) != vok)
        return verrmsg(VHExternalTools::errToolFileError, "VHExtTool1Move: cant write source file " + outSrcFile);

    if (VHFSYS::WriteVectorToFile(outCfgFile, arryml) != vok)
        return verrmsg(VHExternalTools::errToolFileError, "VHExtTool1Move: cant write config file " + outCfgFile);

    return vok;
}

verr VHExtTool1Move::ExecuteTool(const std::string& toolPath,
                                const std::vector<std::string>& args) {
    const auto execres = VHExternalTools::CallTool(toolPath, args);
    return execres.first;
}

verr VHExtTool1Move::ReadResultFile(const std::string& dstFile) {
    dstarr = VHFSYS::ReadVectorFromFile(dstFile);
    if (dstarr.empty())
        return verror(VHExternalTools::errToolBadResult);
    return vok;
}

/**
 * @brief Возвращает результат последнего вызова CallMoveTool.
 * @return Ссылка на вектор с результатом.
 */
const std::vector<uint8_t> &VHExtTool1Move::result() {
    return dstarr;
}