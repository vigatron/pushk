#include "vhpack81inspector.hpp"
#include "vhpushk2/vhpack81operator/vhpack81operator.hpp"

// Need to detect vertical gradient
#include "tools/vhexttool2spc/vhexttool2spc.hpp"

//
verr VHPack81Inspector::Inspect(
    const std::string &strWorkingFolder,
    const std::string &fname,
    const stUserHints &hints,
    DataArrType *pResult)
{

    // Check file exists
    if (!VHFSYS::FileExist(fname))
        return verrmsg(1, "eErrFileNotFound " + fname);

    // Get file size
    std::uint64_t fileSize = 0;
    if (!GetFileSize(fname, fileSize))
        return verrmsg(4, "eErrFileUnreadable " + fname);

    // Detect extension
    std::string ext = DetectExtension(fname);
    if (ext.empty())
        return verrmsg(2, "eErrInvalidPath " + fname);


    // Map extension to type

    // .cells and size matched ?
    if ((ext == EXT_CELLS) && (fileSize == F16K))
    {
        VHExtTool2Spc spc;
        size_t linesize = F1K*2;
        verr vRetCodeTool = spc.CallSpcToolFile(fname, 0, linesize, strWorkingFolder);
        if( vok != vRetCodeTool)
            return verrmsg(3, "spc-tool call failed / not available");

        size_t retsize = spc.result().distinct;

        // cells vertical gradient detection draft
        // Simplified first line vertical gradient signs (should be same for all 8 lines)
        if(retsize == 2) {
            *pResult = DataArrType::CellsVGrad;
            return vok;
        }

        *pResult = DataArrType::CellsStd;
        return vok;
    }

    // .scr and size matched ?
    const size_t zx_scr_size = (F2K * 3) + (32 * 24);
    if ((ext == EXT_SCR) && (fileSize == zx_scr_size))
    {
        *pResult = DataArrType::ZxScr;
        return vok;
    }

    // .xsvf
    if (ext == EXT_XSVF)
    {
        *pResult = DataArrType::Xsvf;
        return vok;
    }

    // .bf16
    if ((ext == EXT_BF16) && ( !(fileSize & 1) ))
    {
        *pResult = DataArrType::Bf16;
        return vok;
    }

    // TODO: Hints, later - try to recognize unknown ext as .cells
    // if(hints.userhint_vhcells256 ) type = eTypeCells256;

    *pResult = DataArrType::Def;
    return vok;
}

//
/** */
std::string VHPack81Inspector::DetectExtension(const std::string &fname) const noexcept
{
    // Extract filename from path
    std::string filename = VHFSYS::ExtractFilename(fname);
    if (filename.empty())
        return {};

    return VHFSYS::ExtractFileExt(fname);
}

/** */
bool VHPack81Inspector::GetFileSize(const std::string &fname, std::uint64_t &outSize) const noexcept
{
    VHFile vhfile(fname);
    return vhfile.filesize(&outSize);
}

