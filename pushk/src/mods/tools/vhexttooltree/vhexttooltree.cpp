#include "vhexttooltree.hpp"

#include <cstdlib>
#include <sys/wait.h>

// Tool Name
const std::string VHExtToolTree::toolNameTree = "vhpack81treesvg";

/**
 * @brief Вызывает утилиту vhpack81treesvg для преобразования исходного файла.
 * @param outfolder Папка для результата работы утилиты.
 * @return vok при успешном завершении, иначе код ошибки запуска утилиты.
 */
verr VHExtToolTree::CallToolSVGTree(
    const std::string &tcode,
    const std::string &scode,
    size_t blockn,
    const std::string &outfolder) {

    // At least one param tcode / scode
    if (tcode.empty() && scode.empty())
        return verror(VHExternalTools::errToolBadParams);

    // Both at same time not allowed
    if (tcode.size() && scode.size())
        return verror(VHExternalTools::errToolBadParams);

    const verr check = VHExternalTools::CheckToolSVGTree();
    if (check != vok)
        return check;

    const std::string toolNameWithPath = VHExternalTools::GetFullToolPath(VHExternalTools::toolNameTree);
    if (toolNameWithPath.empty())
        return verror(VHExternalTools::errToolNotFound);

    // Prepare parameters array

    std::vector<std::string> arrparams = {
        "-outfolder", outfolder, "-blkn", std::to_string(blockn)
    };

    if (tcode.size()) {
        arrparams.push_back("-t");
        arrparams.push_back(tcode);
    }

    if(scode.size()) {
        arrparams.push_back("-v");
        arrparams.push_back(scode);
    }

    // Call Tree tool
    const std::pair<verr, std::vector<std::string>> execres =
        VHExternalTools::CallTool(toolNameWithPath, arrparams);

    //
    if (execres.first != vok)
        return verror(execres.first);

    // TODO: Output tool log to file ( ? )
    // std::string logf = strtcd.size() ? "svglogt.txt" : "svglogv.txt";

    return vok;
}


// cmdsvg += spc + "> " + stroutfolder + "/svglog.txt";
// cmdsvg += spc + "> " + logf;

// std::string strmsg = "SVG created " + strtcd + strspc;
// dbghuff.txtnl(!rcmd ? strmsg.c_str() : "error on .svg tcode generation");
// return !rcmd;
