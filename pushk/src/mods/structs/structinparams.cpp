#include "structs/structinparams.hpp"


sInParams::sInParams() {

    // Settings
    optReenum = 0;
    optRDrop = 0;
    optSplit = 0;
    optRLEqwnd = 0;
    optCntr = 0;

    scsize = 2 * 1024;
    bsize = 2 * 1024;

    devFunction = 0;

    dbg.ena = true;
    dbg.dmpmem = true;
    dbg.dmpreps = true;
    dbg.stopAtIteration = -1;

    // Functions Log
    dbg.dbgScanKeysAllDepths_bpkAtIteration = 2;
    dbg.dbgScanKeysAllDepths_dmpiteration = false;
    dbg.dbgScanKeysAllDepths_bm_newkey = false;
    dbg.dbgScanKeysAllDepths_bm_calccount = false;

    dbg.dbgScanAllKeysAllLevels_KeysCountCandid = false;
}

/** */
void sInParams::setWorkingFolder(std::string path) {
    _logsfld = path;
}

/** */
const std::string & sInParams::getWorkingFolder() const
{
    return _logsfld;
}

/**
 * 
 */
void sInParams::setSrcFile(const std::string & fname) {
    _srcfile = fname;
}

/** */
void sInParams::setDstFile(const std::string & fname) {
    _dstfile = fname;
}

/**
 * 
 */
const std::string & sInParams::getSrcFile() const {
    return _srcfile;
}

/**
 * 
 */
const std::string & sInParams::getDstFile() const {
    return _dstfile;
}

/**
 * 
 */
std::string sInParams::getShortFileName() const {
    return extract_filename(_srcfile);
}

// -----------------------------------------------------------------------------------
std::string sInParams::getStemFileName() const {
    std::filesystem::path p(_srcfile);
    return p.stem();
}


// -----------------------------------------------------------------------------------
// No path, it's just a filename
// -----------------------------------------------------------------------------------
std::string sInParams::extract_filename(const std::string &fullPath) const {
    size_t last_slash = fullPath.find_last_of("/\\");
    if (last_slash == std::string::npos) {
        return fullPath;
    }
    return fullPath.substr(last_slash + 1);
}

// -----------------------------------------------------------------------------------
// std::string sInParams::getFullFileName() const { return _srcfile; }

// // -----------------------------------------------------------------------------------
// const char *sInParams::getFullFileNamec() const {
//     return _srcfile.c_str();
// }

// // -----------------------------------------------------------------------------------
// std::string sInParams::getRootFolder() const {
//     std::string pth = _logsfld + "/v81logs_" + extract_filename(_srcfile);
//     return pth;
// }

// // -----------------------------------------------------------------------------------
// std::string sInParams::getRootFile(std::string fname) const {
//     std::string r = getRootFolder() + "/" + fname;
//     return r;
// }

// // -----------------------------------------------------------------------------------
// std::string sInParams::getLogsPartFolder(int partn) const {
//     std::string outlocpath = std::string("v81packlogs") + std::to_string(partn);
//     std::string outpath = getRootFolder() + "/" + outlocpath;
//     return outpath;
// }

// // -----------------------------------------------------------------------------------
// std::string sInParams::flogname(int partn, std::string fname) {

//     if (partn == -1) {
//         std::string r = getRootFolder() + "/" + fname;
//         return r;
//     }

//     std::string fpath = getLogsPartFolder(partn);
//     std::string r = fpath + "/" + fname;
//     return r;
// }
