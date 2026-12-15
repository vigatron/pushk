#include "vhpack81operator.hpp"

#include "structs/structinparams.hpp"

#include "outstream/outstream.hpp"
#include "pck81mgr/pck81mgr.hpp"

#include "vhfsys.hpp"
#include "dbg/globaldbg.hpp"

// Operator uses filters depending on operator idx
#include "tools/vhexttool1move/vhexttool1move.hpp"
#include "tools/vhexttool3rdrop/vhexttool3rdrop.hpp"
#include "tools/vhexttool4bf16/vhexttool4bf16.hpp"
#include "tools/vhexttool5xsvf/vhexttool5xsvf.hpp"
#include "tools/vhexttool6splmr/vhexttool6splmr.hpp"
#include "tools/vhexttool7rle/vhexttool7rle.hpp"
#include "tools/vhexttoolscan/vhexttoolscan.hpp"

/**
 * @brief Sets the base working folder used by the external tools.
 * @param fld Base working folder path.
 */
void VHPack81Operator::SetOperatorBaseFolder(const std::string &fld)
{
    iofolder = fld;
}

/**
 * @brief Returns the primary output stream of the last operation.
 * @return Reference to arrResultStd (artefact 1).
 */
const std::vector<uint8_t> &VHPack81Operator::GetStdResult() const
{
    return arrResultStd;
}

/**
 * @brief Returns the secondary output stream of the last operation.
 * @return Reference to arrResultExt (artefact 2).
 */
const std::vector<uint8_t> &VHPack81Operator::GetExtResult() const
{
    return arrResultExt;
}

/**
 * @brief Returns the serialized global keys (GKeys) of the last packed block.
 * @return Reference to buffGKeys.
 */
const std::vector<uint8_t> &VHPack81Operator::GetBuffGKeys() const
{
    return buffGKeys;
}

/**
 * @brief Returns the Huffman packing result (LIDX + codes) of the last packed block.
 * @return Reference to buffHfmn.
 */
const std::vector<uint8_t> &VHPack81Operator::GetBuffLIDXAndHuffman() const
{
    return buffHfmn;
}

/**
 * @brief Returns the number of artefacts for the last processed operator.
 * @return Artefact count from s_artefactsCount for last_opidx.
 */
uint8_t VHPack81Operator::ArtefactsCount() const
{
    return ArtefactsCount(last_opidx);
}

/**
 * @brief Dispatches one pipeline operator step.
 *
 * Skeleton: working filters are connected branch by branch; unimplemented
 * operators return verrmsg with code 2000 and the operator id.
 *
 * @param arrsrc Source data array.
 * @param opidx Operator identifier.
 * @param iparams Input parameters (currently unused).
 * @return vok on success, otherwise an error code. OperatorID::None
 *         currently reports OperatorError::OperatorMissed.
 */
verr VHPack81Operator::ProcessOperator(
    const std::vector<uint8_t> &arrsrc,
    OperatorID opidx,
    sInParams &iparams)
{
    last_opidx = opidx;
    verr rExecRCode = verror(OperatorError::ExternalToolFailed);

    switch (opidx)
    {
    case OperatorID::None:
        rExecRCode = verror(OperatorError::OperatorMissed);
        break;

    case OperatorID::CellsMove:
        rExecRCode = ApplyFilter_VHCELLS256(arrsrc);
        break;

    case OperatorID::CellsRDrop32:
        rExecRCode = ApplyFilter_CellsRDrop(arrsrc, 32);
        break;

    case OperatorID::CellsRDrop64:
        rExecRCode = ApplyFilter_CellsRDrop(arrsrc, 64);
        break;

    case OperatorID::CellsRDrop2048:
        rExecRCode = ApplyFilter_CellsRDrop(arrsrc, 2048);
        break;

    case OperatorID::ZxSplit:
        rExecRCode = ApplyFilter_ZxSplit(arrsrc);
        break;

    case OperatorID::ZxMove:
        rExecRCode = ApplyFilter_ZxMove(arrsrc);
        break;

    case OperatorID::XsvfSplit:
        rExecRCode = ApplyFilter_XsvfSplit(arrsrc);
        break;

    case OperatorID::XsvfRle:
        rExecRCode = ApplyFilter_XsvfRle(arrsrc);
        break;

    case OperatorID::Bf16Split:
        rExecRCode = ApplyFilter_Bf16Split(arrsrc);
        break;

    case OperatorID::HuffPack256:
    {
        iparams.scsize = 256;
        iparams.bsize = 256;
        rExecRCode = EnterPackProc(iofolder, arrsrc, iparams);
    }
    break;

    case OperatorID::HuffPack512:
    {
        iparams.scsize = 512;
        iparams.bsize = 512;
        rExecRCode = EnterPackProc(iofolder, arrsrc, iparams);
    }
    break;

    case OperatorID::HuffPack1024:
    {
        iparams.scsize = 1024;
        iparams.bsize = 1024;
        rExecRCode = EnterPackProc(iofolder, arrsrc, iparams);
    }
    break;

    default:
        return verrmsg(OperatorError::UnknownOperator, "ProcessOperator: unknown operator #" + std::to_string((uint8_t)opidx));
    }

    if (rExecRCode != vok)
    {
        dbg.I2("Filter failed", (uint8_t)opidx, rExecRCode);
        return verrmsg(rExecRCode, "Filter Processing error");
    }

    return vok;
}

// -----------------------------------------------------------------------------------
//	TopLevelPack	Big size ( >1M )
//	MidLevelPack	16K (48K?) max, globalkeys
//	LowLevelPack	0-16K with localkeys
// -----------------------------------------------------------------------------------

/**
 * @brief Packs one data block of a pipeline stream (GKeys + Huffman).
 * @details Detect file type & tracks count.
 * @param workingFolder Working folder of the stream.
 * @param arr Source data block.
 * @param iparams Input parameters.
 * @return vok on success, otherwise an error code.
 */
verr VHPack81Operator::EnterPackProc(
    const std::string &workingFolder,
    const std::vector<uint8_t> &arr,
    sInParams &iparams)
{

    if (arr.size() > (32*F1K))
        return verrmsg(OperatorError::TrackSizeLimit, "Track size limit reached");

    //
    uint16_t partn = 0;

    // Def Top Block size
    uint16_t partsz = 16 * F1K;

    //
    uint16_t offs_in = 0;
    uint16_t offs_out = 0;

    // if (vok != PrepareWorkingFolder())
    //     return verrmsg(1001, "PrepareWorkingFolder() failed");

    std::string fnameOrigBin = workingFolder + "/Original.bin";
    verr vRetCodeWriteOrig = VHFSYS::WriteVectorToFile(fnameOrigBin, arr);
    if(vRetCodeWriteOrig != vok)
        return verrmsg(errWriteOriginalBytearr, "Cant save original dataarray before pack");


    verr vRetScanMap = GenerateHeatingMap(arr, workingFolder);
    if (vRetScanMap != vok)
        return verrmsg(CallToolSVGScanFailed, "external tool scan/heating map failed");

    // Блок памяти результата
    std::vector<uint8_t> arrout(F1K * 256);

    //
    int src_bytes_left = arr.size();

    //
    while (src_bytes_left)
    {

        if (vok != SetupLogger(iparams, workingFolder))
            return verrmsg(OperatorError::SetupLoggerFailed, "SetupLogger error");

        // Top Blocks Packing
        int pack_bytes_count = (partsz > src_bytes_left) ? src_bytes_left : partsz;

        std::vector<uint8_t> arrPacking = arr;

        sPck spck = {

            // midblock props
            .orig_src = arrPacking.data() + offs_in,
            .orig_size = (uint32_t)pack_bytes_count,
            .orig_skphdr = 0,

            // Subpart number
            .rnt_part = partn,

            // Result
            .dst = arrout.data() + offs_out,
            .dstsz = 0,
            .dstlim = F1K * 64};

        //
        verr r = PackAndWrite(workingFolder, &spck, iparams);

        dbg.txtnl("Logs saved to folder : " + workingFolder);
        dbg.nl();

        if (r != vok)
            return r;

        partn++;

        offs_in += pack_bytes_count;
        src_bytes_left -= pack_bytes_count;
        offs_out += spck.rbits >> 3;
    }

    return vok;
}

/**
 * @brief Packs one block with VHPCK81Mgr: global keys + local Huffman packing.
 * @param workingFolder Working folder (meta cache subfolder, logs).
 * @param spck Pack metadata and output buffer.
 * @param iparams Input parameters.
 * @return vok on success, otherwise an error code.
 */
verr VHPack81Operator::PackAndWrite(
    const std::string &workingFolder,
    sPck *spck,
    sInParams &iparams)
{

    // Объект упаковщика
    VHPCK81Mgr pckmgr;

    // ------------------------
    // Scan part : GKeys & GPos
    // ------------------------
    std::string cachefolder = workingFolder + "/meta";
    verr errkeys = pckmgr.CollectGlobalKeys(spck, cachefolder, iparams);
    if (vok != errkeys)
        return verrmsg(OperatorError::GlobalKeyScanFailed, "GlobalKey scan failed");

    // ------------------------
    // ### Process container
    // ------------------------
    pckmgr.SetContainerEnableFlag(iparams.optCntr);
    pckmgr.ProcessContainerRelated(spck, iparams);

    // ------------------------
    // Store Global Keys
    // ------------------------
    {
        buffGKeys.resize(F8K);
        VHPck81OutBitStream bstreamGKeys;
        bstreamGKeys.Setup(buffGKeys.data());

        const KeysDB &gkeys = pckmgr.GetGlobalKeys();
        bstreamGKeys.BitstreamWriteGlobalKeys(gkeys);

        size_t bcnt = bstreamGKeys.GetBitPtrObj().bytescnt();
        buffGKeys.resize(bcnt);
    }

    // ------------------------
    // VHBitPtr & bitptr
    // ------------------------
    {
        dbg.txtnl("Starting Huffman compression ...");

        buffHfmn.resize(F8K);
        VHPck81OutBitStream bstreamHuffman;
        bstreamHuffman.Setup(buffHfmn.data());

        verr errLocalPack = pckmgr.PackLocalUsingGKeys(
            spck,
            workingFolder,
            iparams,
            bstreamHuffman.GetBitPtrObj());

        if (errLocalPack != vok)
            return verrmsg(errLocalPack, "PackLocalUsingGKeys() failed");

        size_t bcnt = bstreamHuffman.GetBitPtrObj().bytescnt();
        buffHfmn.resize(bcnt);
    }

    // Store as track artefact
    std::vector<uint8_t> arrContent = HuffmanAssembleContent(workingFolder, buffGKeys, buffHfmn);
    arrResultStd = arrContent;

    return vok;
}

/**
 * @brief Generic Move-filter call (pushk2pre1move) with a ready YAML config.
 * @param arrsrc Source data array.
 * @param yml_byte_vector Filter YAML configuration.
 * @return vok on success, otherwise an error code.
 */
verr VHPack81Operator::ApplyFilter1Move_General(
    const std::vector<uint8_t> &arrsrc,
    const std::vector<uint8_t> &yml_byte_vector)
{
    VHExtTool1Move prefilterMove;

    size_t fromOffset = 0;
    if (vok != prefilterMove.CallMoveTool(arrsrc, fromOffset, yml_byte_vector, iofolder))
    {
        return verrmsg(OperatorError::ExternalToolFailed, "External Tool TransformMove() failed!");
    }

    // Replace original arr with transformed
    arrResultStd = prefilterMove.result();

    return vok;
}

/**
 * @brief Cells/move filter (MOVE_FILTER_B, cl_filter_b preset).
 * @param arrsrc Source data array.
 * @return vok on success, otherwise an error code.
 */
verr VHPack81Operator::ApplyFilter_VHCELLS256(const std::vector<uint8_t> &arrsrc)
{
    // Use the new YAML generation from the cl_filter_b preset (default)
    const std::vector<uint8_t> yml_byte_vector =
        VHExtTool1Move::GenerateMoveFilterYamlBytes(VHExtTool1Move::PresetClFilterB());

    return ApplyFilter1Move_General(arrsrc, yml_byte_vector);
}

/**
 * @brief ZX/move filter (MOVE_FILTER_ZX, zx_filter_b preset).
 * @param arrsrc Source data array.
 * @return vok on success, otherwise an error code.
 */
verr VHPack81Operator::ApplyFilter_ZxMove(const std::vector<uint8_t> &arrsrc)
{
    const std::vector<uint8_t> yml_byte_vector =
        VHExtTool1Move::GenerateMoveFilterYamlBytes(VHExtTool1Move::PresetZxFilterB());

    return ApplyFilter1Move_General(arrsrc, yml_byte_vector);
}

/**
 * @brief RDROP filter (pushk2pre3rdrop) with the given block size.
 * @param arrsrc Source data array.
 * @param bsize RDROP block size in bytes.
 * @return vok on success, otherwise an error code.
 */
verr VHPack81Operator::ApplyFilter_CellsRDrop(const std::vector<uint8_t> &arrsrc, uint16_t bsize)
{
    VHExtTool3RDrop prefilterRDrop;

    // Call tool
    size_t offset = 0;
    size_t count = arrsrc.size() / bsize;

    if (vok != prefilterRDrop.CallRDropToolSplit(arrsrc, offset, count, bsize, iofolder))
    {
        return verrmsg(OperatorError::ExternalToolFailed, "External Tool RDrop() failed!");
    }

    arrResultStd = prefilterRDrop.resultarr();
    if (arrResultStd.empty())
        return verrmsg(OperatorError::WrongResultData, "RDrop() failed, wrong result data");

    arrResultExt = prefilterRDrop.resulttbl();
    if (arrResultExt.empty())
        return verrmsg(OperatorError::WrongResultData, "RDrop() failed, wrong result tbl");

    return vok;
}

/**
 * @brief ZX split filter (pushk2pre6splmr): bitmap 6144 / attributes 768.
 * @param arrsrc Source data array (exactly 6912 bytes).
 * @return vok on success, otherwise an error code.
 */
verr VHPack81Operator::ApplyFilter_ZxSplit(const std::vector<uint8_t> &arrsrc)
{
    // Check input size matches expected 6144 + 768 = 6912
    if (arrsrc.size() != 6912)
        return verrmsg(OperatorError::ExternalToolFailed, "ZxSplit: input size must be 6912 bytes");

    VHExtTool6Splmr tool;
    const std::vector<size_t> partsizes = {6144, 768};

    if (vok != tool.CallSplitTool(arrsrc, partsizes, iofolder))
        return verrmsg(OperatorError::ExternalToolFailed, "ZxSplit: SplMr tool failed");

    const auto &parts = tool.parts();
    if (parts.size() != 2)
        return verrmsg(OperatorError::ExternalToolFailed, "ZxSplit: expected 2 parts");

    // part 0 = bitmap (6144, part 1 = attributes (768)
    arrResultStd = parts[0];
    arrResultExt = parts[1];

    return vok;
}

/**
 * @brief XSVF split filter (pushk2pre5xsvf): cmd + data streams.
 * @param arrsrc Source data array.
 * @return vok on success, otherwise an error code.
 */
verr VHPack81Operator::ApplyFilter_XsvfSplit(const std::vector<uint8_t> &arrsrc)
{
    if (arrsrc.empty())
        return verrmsg(OperatorError::ExternalToolFailed, "XsvfSplit: empty input");

    VHExtTool5XSVF tool;
    if (vok != tool.CallSplitTool(arrsrc, iofolder))
        return verrmsg(OperatorError::ExternalToolFailed, "XsvfSplit: XSVF tool failed");

    arrResultStd = tool.cmd();
    arrResultExt = tool.data();

    if (arrResultStd.empty() || arrResultExt.empty())
        return verrmsg(OperatorError::ExternalToolFailed, "XsvfSplit: empty output streams");

    return vok;
}

/**
 * @brief XSVF RLE filter (pushk2pre7rle, d-mode): ctl + dat streams.
 * @param arrsrc Source data array.
 * @return vok on success, otherwise an error code.
 */
verr VHPack81Operator::ApplyFilter_XsvfRle(const std::vector<uint8_t> &arrsrc)
{
    if (arrsrc.empty())
        return verrmsg(OperatorError::ExternalToolFailed, "XsvfRle: empty input");

    VHExtTool7RLE tool;
    if (vok != tool.CallPackDualTool(arrsrc, iofolder))
        return verrmsg(OperatorError::ExternalToolFailed, "XsvfRle: RLE d-mode tool failed");

    arrResultStd = tool.ctl();
    arrResultExt = tool.dat();

    if (arrResultStd.empty() || arrResultExt.empty())
        return verrmsg(OperatorError::ExternalToolFailed, "XsvfRle: empty ctl or dat output");

    return vok;
}

/**
 * @brief BF16 split filter (pushk2pre4bf16): e8 + sm8 pipeline streams.
 * @param arrsrc Source data array (non-empty, even sized).
 * @return vok on success, otherwise an error code.
 */
verr VHPack81Operator::ApplyFilter_Bf16Split(const std::vector<uint8_t> &arrsrc)
{
    if (arrsrc.empty() || (arrsrc.size() % 2) != 0)
        return verrmsg(OperatorError::ExternalToolFailed, "Bf16Split: input must be non-empty and even-sized (uint16_t array)");

    VHExtTool4BF16 tool;
    if (vok != tool.CallSplitTool(arrsrc, iofolder))
        return verrmsg(OperatorError::ExternalToolFailed, "Bf16Split: BF16 tool failed");

    const auto &res = tool.result();

    // Pipeline uses e8 (exponent) + sm8 (sign+mantissa)
    arrResultStd = res.e8;
    arrResultExt = res.sm8;

    if (arrResultStd.empty() || arrResultExt.empty())
        return verrmsg(OperatorError::ExternalToolFailed, "Bf16Split: empty e8 or sm8 output");

    return vok;
}

/** */
verr VHPack81Operator::GenerateHeatingMap(
    const std::vector<uint8_t> &arr,
    const std::string &workingFolder)
{

    std::string docsoutpath = workingFolder + "/" + "scn1svgout";
    std::string docsfile = docsoutpath + "/" + "array.bin";

    if(VHFSYS::WriteVectorToFile(docsfile, arr) != vok)
        return verrmsg(OperatorError::CallToolSVGScanFailed, "CallToolSVGScan() source data array missed");

    if (vok != VHExtToolScan::CallToolSVGScan(docsfile, docsoutpath))
        return verrmsg(OperatorError::CallToolSVGScanFailed, "CallToolSVGScan() call failed");

    return vok;
}

/**
 * @brief Assembles the Huffman container content and saves diagnostic artefacts.
 *
 * Writes the passed serialized global keys and the Huffman packing result
 * to `<ofolder>/GKeys.bin` and `<ofolder>/LIDXHuff.bin`, then concatenates
 * them into a single byte array.
 *
 * @param ofolder Folder for the intermediate artefacts (GKeys/LIDXHuff).
 * @param arrGKeys Serialized global keys to store and prepend.
 * @param arrHuffm Huffman packing result (LIDX + codes) to store and append.
 * @return Concatenated arrGKeys + arrHuffm content, or an empty vector on
 *         write failure or empty input buffers.
 */
std::vector<uint8_t> VHPack81Operator::HuffmanAssembleContent(
    const std::string &ofolder,
    const std::vector<uint8_t> &arrGKeys,
    const std::vector<uint8_t> &arrHuffm)
{
    std::vector<uint8_t> empty;

    if (arrGKeys.empty() || arrHuffm.empty())
    {
        dbg.txtnl("AssembleContent: empty GKeys or Huffman buffer");
        return empty;
    }

    const std::string fnameGKeys = ofolder + "/GKeys.bin";
    if (VHFSYS::WriteVectorToFile(fnameGKeys, arrGKeys) != vok)
    {
        dbg.txtnl("Save failed: " + fnameGKeys);
        return empty;
    }

    const std::string fnameLidxHuff = ofolder + "/LIDXHuff.bin";
    if (VHFSYS::WriteVectorToFile(fnameLidxHuff, arrHuffm) != vok)
    {
        dbg.txtnl("Save failed: " + fnameLidxHuff);
        return empty;
    }

    std::vector<uint8_t> arrFinalContent;
    arrFinalContent.reserve(arrGKeys.size() + arrHuffm.size());

    arrFinalContent.insert(arrFinalContent.end(), arrGKeys.begin(), arrGKeys.end());
    arrFinalContent.insert(arrFinalContent.end(), arrHuffm.begin(), arrHuffm.end());

    const std::string fnamePackedBlock = ofolder + "/Packed.bin";
    if (VHFSYS::WriteVectorToFile(fnamePackedBlock, arrFinalContent) != vok)
    {
        dbg.txtnl("Save failed: " + fnamePackedBlock);
        return empty;
    }

    return arrFinalContent;
}