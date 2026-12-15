#pragma once

#include "vhplatform.hpp"
#include "dbg/pack81dbg.hpp"
#include "vhfsys.hpp"
#include "vhfile.hpp"
#include <cstdint>
#include <filesystem>
#include <string>

#include "vhpack81pipeline.hpp"

class VHPack81Inspector {
public:

    VHPack81Inspector() = default;
    ~VHPack81Inspector() = default;

    //
    verr Inspect(
        const std::string &strWorkingFolder,
        const std::string & fname,
        const stUserHints & hints,
        DataArrType * pResult
    );

private:
    // Helper functions
    std::string DetectExtension(const std::string & fname) const noexcept;

    //
    bool GetFileSize(const std::string & fname, std::uint64_t & outSize) const noexcept;

    // Known extensions
    static constexpr const char* EXT_CELLS = "cells";
    static constexpr const char* EXT_SCR   = "scr";
    static constexpr const char* EXT_XSVF  = "xsvf";
    static constexpr const char* EXT_BF16  = "bf16";


};

