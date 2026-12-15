#include "vhexttoolscan.hpp"

#include <cstdlib>
#include <sys/wait.h>

// Tool Name
const std::string VHExtToolScan::toolNameScan = "pushk2scn1svg";

/**
 * @brief Вызывает утилиту pushk2scn1svg для преобразования исходного файла.
 * @param srcfile Путь к исходному файлу.
 * @param outfolder Папка для результата работы утилиты.
 * @return vok при успешном завершении, иначе код ошибки запуска утилиты.
 */
verr VHExtToolScan::CallToolSVGScan(const std::string & srcfile, const std::string & outfolder) {

    const verr check = VHExternalTools::CheckToolSVGScan();
    if (check != vok)
        return check;

    const std::string & toolsFolder = VHExternalToolsPath::GetToolsFolder();

    if (toolsFolder.empty())
        return verror(VHExternalTools::errToolNotFound);

    const std::string toolPath = toolsFolder + "/" + toolNameScan;

    std::string cmd = VHExternalTools::ShellQuote(toolPath);
    cmd += " -fname " + VHExternalTools::ShellQuote(srcfile);
    cmd += " -outfolder " + VHExternalTools::ShellQuote(outfolder);

    const int r = std::system(cmd.c_str());

    if (r == -1)
        return verror(VHExternalTools::errToolNotFound);

    if (!WIFEXITED(r))
        return verror(VHExternalTools::errToolExecError);

    const int retcode = WEXITSTATUS(r);

    if (retcode == 127)
        return verror(VHExternalTools::errToolNotFound);

    if (retcode != 0)
        return verror(VHExternalTools::errToolNACK);

    return vok;
}