#pragma once

#include "vhplatform.hpp"
#include "pack81logopts.hpp"
#include "structspck.hpp"
#include "stuserhints.hpp"
#include <filesystem>

// Максимальный размера блока
// rce: Recombo enabled
// int optRecombo;

class sInParams
{

  public:
    /**
     * @brief Режим работы приложения.
     */
    enum enMode
    {
        eModePack = 0,    ///< Упаковка файла (`-pack`)
        eModeUnpack       ///< Распаковка файла (`-unpack`)
    };

    explicit sInParams();

    // Input file name with full path
    void setSrcFile(const std::string &fname);
    const std::string &getSrcFile() const;
    std::string getShortFileName() const;
    std::string getStemFileName() const;    // ???

    // Режим работы (`-pack` / `-unpack`)
    enMode mode = eModePack;

    // Logs folder
    void setWorkingFolder(std::string path);
    const std::string &getWorkingFolder() const;

    // Output file
    void setDstFile(const std::string &fname);
    const std::string &getDstFile() const;

    //
    stUserHints sUserHints;

    //
    uint16_t optRDrop;

    //
    int optReenum;    // Global Re-enumeration table

    //
    int optSplit;      // 4-bit режим
    int optRLEqwnd;    // RLE step width
    int optCntr;

    uint16_t scsize;    // Scan block size
    uint16_t bsize;     // Pack block size

    int devFunction;

    // Tmp Not Used
    bool derivb;
    bool derivl;
    // bool algocell;

    // Параметры режима отладки
    sLogOpts dbg;

    // TODO: Implement CLI option "--show-sysinfo"
    bool showSysInfo = false;

  private:
    //
    std::string _srcfile;    // Original file name
    std::string _dstfile;    // Output file name
    std::string _logsfld;    // отладочная информация, логи

    std::string extract_filename(const std::string &fullPath) const;
};

// Calculated at runtime
// int skipHdrBytes;
