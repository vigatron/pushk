#include "vhpushk2_cliconfig.hpp"

#include "../cli/vhpushk2cli.hpp"
#include "vhfsys.hpp"
#include "dbg/globaldbg.hpp"
#include "structs/structinparams.hpp"
#include "tools/exttoolspath/exttoolspath.hpp"

using namespace VHArgsParser;

/** */
verr VHPushK2CLIConfig::FillParametersPackMode(sInParams &iparams)
{
    verr status;

    status = FillToolsFolder();
    if (vok != status) return status;

    status = FillInputFile(iparams);
    if (vok != status) return status;

    status = FillOutputFile(iparams);
    if (vok != status) return status;

    status = FillLogFolder(iparams);
    if (vok != status) return status;

    FillBasicParams(iparams);

    return FillHints(iparams);
}

/** */
verr VHPushK2CLIConfig::FillParametersUnpackMode(sInParams &iparams)
{
    verr status;

    status = FillToolsFolder();
    if (vok != status) return status;

    status = FillInputFile(iparams);
    if (vok != status) return status;

    status = FillOutputFile(iparams);
    if (vok != status) return status;

    status = FillLogFolder(iparams);
    if (vok != status) return status;

    return vok;
}


/** */
verr VHPushK2CLIConfig::FillMode(sInParams &iparams)
{
    const std::string &cmd = m_cli.parser().GetCommand();

    if (cmd == "-pack")
    {
        iparams.mode = sInParams::eModePack;
        return FillParametersPackMode(iparams);
    }

    if (cmd == "-unpack")
    {
        iparams.mode = sInParams::eModeUnpack;
        return FillParametersUnpackMode(iparams);
    }

    dbg.txtnl("Command is not specified: use -pack or -unpack");
    return verror(eErrNoCommand);
}

/** */
verr VHPushK2CLIConfig::FillInputFile(sInParams &iparams)
{
    iparams.setSrcFile(m_cli.parser().GetFileName("-srcfile"));
    if (!iparams.getSrcFile().size())
    {
        dbg.txtnl("Source file is not specified: use -srcfile");
        return verror(eErrNoSrcFile);
    }
    return vok;
}

/** */
verr VHPushK2CLIConfig::FillOutputFile(sInParams &iparams)
{
    const std::string &dstfname = m_cli.parser().GetFileName("-dstfile");

    // Явно заданный файл используем как есть, без правки расширения
    if (!dstfname.empty())
    {
        iparams.setDstFile(dstfname);
        return vok;
    }

    // Распаковка: имя восстановленного файла — исходное без расширения `.pushk`
    if (sInParams::eModeUnpack == iparams.mode)
    {
        const std::string &srcfname = iparams.getSrcFile();
        const std::string restored = replace_output_extension(srcfname);

        if (restored.empty() || restored == srcfname)
        {
            dbg.txtnl("Destination file is not specified: use -dstfile");
            return verror(eErrNoDstFile);
        }

        iparams.setDstFile(restored);
        return vok;
    }

    // Упаковка: по умолчанию результат рядом с исходным файлом
    iparams.setDstFile(iparams.getSrcFile() + ".pushk");
    return vok;
}

/** */
std::string VHPushK2CLIConfig::replace_output_extension(const std::string & fname)
{
    const std::string ext = ".pushk";

    if (fname.size() <= ext.size())
        return fname;

    const char prev = fname[fname.size() - ext.size() - 1];
    if (prev == '/' || prev == '\\')
        return fname;

    if (fname.compare(fname.size() - ext.size(), ext.size(), ext) != 0)
        return fname;

    return fname.substr(0, fname.size() - ext.size());
}

/** */
verr VHPushK2CLIConfig::FillLogFolder(sInParams &iparams)
{
    const std::string &clilogfolder = m_cli.parser().GetString("-logfolder");
    std::string workingfolder;

    if (clilogfolder.empty())
    {
        std::error_code ec;
        std::string tmpfolder = std::filesystem::temp_directory_path(ec);
        if (!VHFSYS::DirExist(tmpfolder))
            return false;

        std::string ramfolder = tmpfolder + "/ramdisk";
        workingfolder = VHFSYS::DirExist(ramfolder) ? ramfolder : tmpfolder;
        workingfolder += "/pushk2/" + iparams.getShortFileName();
    }
    else
    {
        workingfolder = clilogfolder;
    }

    if (!VHFSYS::DirExist(workingfolder))
    {
        if (VHFSYS::CreateNestedDir(workingfolder) != vok)
            return verror(eErrLogFolder);
    }

    iparams.setWorkingFolder(workingfolder);
    return vok;
}

/**
 * @brief Применяет путь к внешним утилитам из параметра `-toolsfolder`.
 * @details Пустая строка оставляет путь по умолчанию (`$HOME/bin/pushk2`).
 *          Явно заданная папка проверяется на существование.
 * @return vok при успехе, `eErrToolsFolder` если заданная папка не найдена.
 */
verr VHPushK2CLIConfig::FillToolsFolder()
{
    const std::string &clitoolsfolder = m_cli.parser().GetString("-toolsfolder");

    VHExternalToolsPath::SetToolsPath(clitoolsfolder);

    if (clitoolsfolder.empty())
        return vok;

    const std::string &toolsfolder = VHExternalToolsPath::GetToolsFolder();

    if (toolsfolder.empty() || !VHFSYS::DirExist(toolsfolder))
    {
        dbg.txtnl("External tools folder is not found: " + clitoolsfolder);
        return verror(eErrToolsFolder);
    }

    return vok;
}

/** */
void VHPushK2CLIConfig::FillBasicParams(sInParams &iparams)
{
    const VHArgsParser::VHCmdLineParser &cmdline = m_cli.parser();

    iparams.bsize = cmdline.GetInt("-B");
    iparams.scsize = cmdline.GetInt("-S");
    iparams.optCntr = cmdline.GetOpt("-cntr") ? 1 : 0;
    iparams.optRDrop = cmdline.GetInt("-cd");
    iparams.optReenum = 0;
    iparams.optSplit = 0;
    iparams.optRLEqwnd = 0;
    iparams.devFunction = 0;
}

/** */
verr VHPushK2CLIConfig::FillHints(sInParams &iparams)
{
    const VHArgsParser::VHCmdLineParser &cmdline = m_cli.parser();

    iparams.sUserHints.userhint_vhcells256 = cmdline.GetOpt("-userhint-vhcells256");
    iparams.sUserHints.userhint_zxscr = cmdline.GetOpt("-userhint-vhzxscr");
    iparams.sUserHints.userhint_xsvf = cmdline.GetOpt("-userhint-xsvf");
    iparams.sUserHints.userhint_bf16arr = cmdline.GetOpt("-userhint-bf16array");

    return vok;
}
