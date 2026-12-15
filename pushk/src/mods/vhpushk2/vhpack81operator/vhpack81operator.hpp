#pragma once

#include "vhplatform.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

class sInParams;
struct sPck;

/// @brief Operator IDs (4-bit, 0..15) per ai/description/operators.md "Summary table"
/// @note 0 = reserved/no-op, 1..12 = assigned, 13..15 = free
enum OperatorID : uint8_t
{
    None = 0,
    CellsMove = 1,         ///< CELLS/move  — MOVE_FILTER_B
    CellsRDrop32 = 2,      ///< CELLS/rdrop — block 32 B
    CellsRDrop64 = 3,      ///< CELLS/rdrop — block 64 B
    CellsRDrop2048 = 4,    ///< CELLS/rdrop — block 2048 B
    ZxSplit = 5,           ///< ZX/split    — SplMr 6144/768
    ZxMove = 6,            ///< ZX/move     — MOVE_FILTER_ZX
    XsvfSplit = 7,         ///< XSVF/xsvf   — CTL/DATA split
    XsvfRle = 8,           ///< XSVF/rle    — 7-bit RLE dual
    Bf16Split = 9,         ///< BF16/bf16   — sign/exp/mantissa split
    HuffPack256 = 10,      ///< HuffPack    — Huffman packing, bs=256,  ss=256
    HuffPack512 = 11,      ///< HuffPack    — Huffman packing, bs=512,  ss=512
    HuffPack1024 = 12      ///< HuffPack    — Huffman packing, bs=1024, ss=1024
};

/**
 * @brief Executes a single PUSHK pipeline operator step.
 *
 * Dispatches the requested operator to the matching external pre-filter
 * and stores up to two output artefacts in arrResultStd / arrResultExt.
 */
class VHPack81Operator
{
  public:
    /**
     * @brief Error codes of VHPack81Operator.
     * @note Значения 10..100 перенесены из `TrackError` вместе с EnterPackProc();
     *       диапазон 1000..2000+ не пересекается с VHPushk2CLI (1)
     *       и VHPushK2CLIConfig (2..6).
     */
    enum OperatorError : uint16_t
    {
        Ok = 0,
        ApplyFiltersFailed = 10,        ///< ApplyFilters() failed
        SetupLoggerFailed = 12,         ///< SetupLogger() failed
        TrackSizeLimit = 100,           ///< Track size limit reached
        ExternalToolFailed = 1000,      ///< External tool call failed
        WrongResultData = 1001,         ///< Wrong result data returned by tool
        GlobalKeyScanFailed = 1002,     ///< CollectGlobalKeys() failed
        CallToolSVGScanFailed = 1003,   ///< CallToolSVGScan() failed
        UnknownOperator = 2000,         ///< Unknown operator ID
        OperatorMissed = 2001,          ///< Operator is not present / not applicable
        errWriteOriginalBytearr
    };

    /// @brief Number of output artefacts (streams) produced by each operator.
    /// Index corresponds to OperatorID value (0..15).
    /// Per operators.md: CellsRDrop32/64/2048=2, ZxSplit=2, XsvfSplit=2, XsvfRle=2,
    /// Bf16Split=2 (e8 + sm8 outputs used by the pipeline; the utility has 5
    /// configurable outputs in total), others=1, None=0.
    static constexpr std::array<uint8_t, 16> s_artefactsCount = {
        0,  // None (0) - reserved/no-op
        1,  // CellsMove (1)
        2,  // CellsRDrop32 (2) - data + RDROP table
        2,  // CellsRDrop64 (3) - data + RDROP table
        2,  // CellsRDrop2048 (4) - data + RDROP table
        2,  // ZxSplit (5) - bitmap 6144 + attributes 768
        1,  // ZxMove (6)
        2,  // XsvfSplit (7) - CTL + DATA streams
        2,  // XsvfRle (8) - dual mode: ctl + dat
        2,  // Bf16Split (9) - e8 + sm8 (pipeline merge streams)
        1,  // HuffPack256 (10)
        1,  // HuffPack512 (11)
        1,  // HuffPack1024 (12)
        0, 0, 0  // Reserved/free (13-15)
    };

    /// @brief Get number of output artefacts for a given operator.
    /// @param opid Operator ID.
    /// @return Number of artefacts (0 for None/invalid).
    static constexpr uint8_t ArtefactsCount(OperatorID opid) noexcept
    {
        uint8_t idx = static_cast<uint8_t>(opid);
        return (idx < s_artefactsCount.size()) ? s_artefactsCount[idx] : 0;
    }

    /**
     * @brief Default constructor.
     */
    VHPack81Operator() = default;

    /**
     * @brief Default destructor.
     */
    ~VHPack81Operator() = default;

    /**
     * @brief Sets the base working folder used by the external tools.
     * @param fld Base working folder path.
     */
    void SetOperatorBaseFolder(const std::string &fld);

    /**
     * @brief Returns the primary output stream of the last operation.
     * @return Reference to arrResultStd (artefact 1).
     */
    const std::vector<uint8_t> &GetStdResult() const;

    /**
     * @brief Returns the secondary output stream of the last operation.
     * @return Reference to arrResultExt (artefact 2).
     */
    const std::vector<uint8_t> &GetExtResult() const;

    /**
     * @brief Returns the serialized global keys (GKeys) of the last packed block.
     * @return Reference to buffGKeys.
     */
    const std::vector<uint8_t> &GetBuffGKeys() const;

    /**
     * @brief Returns the Huffman packing result (LIDX + codes) of the last packed block.
     * @return Reference to buffHfmn.
     */
    const std::vector<uint8_t> &GetBuffLIDXAndHuffman() const;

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
    std::vector<uint8_t> HuffmanAssembleContent(
        const std::string &ofolder,
        const std::vector<uint8_t> &arrGKeys,
        const std::vector<uint8_t> &arrHuffm);

    /**
     * @brief Dispatches one pipeline operator step.
     *
     * Runs the filter matching opidx and stores its outputs in
     * arrResultStd / arrResultExt.
     *
     * @param arr Source data array.
     * @param opidx Operator identifier.
     * @param iparams Input parameters (currently unused).
     * @return vok on success, otherwise an error code. OperatorID::None
     *         currently reports OperatorError::OperatorMissed.
     */
    verr ProcessOperator(const std::vector<uint8_t> &arr, OperatorID opidx, sInParams &iparams);

    /**
     * @brief Packs one data block of a pipeline stream (GKeys + Huffman).
     *
     * Runs the inspector SVG scan once, then splits the input into ≤16 KB
     * blocks and delegates each block to PackAndWrite().
     *
     * @param workingFolder Working folder of the stream (logs, meta cache, inspector output).
     * @param arr Source data block.
     * @param iparams Input parameters.
     * @return vok on success, otherwise an error code.
     */
    verr EnterPackProc(
        const std::string & workingFolder,
        const std::vector<uint8_t> &arr,
        sInParams &iparams);

    /**
     * @brief Returns the number of artefacts for the last processed operator.
     * @return Artefact count from s_artefactsCount for last_opidx.
     */
    uint8_t ArtefactsCount() const;

  private:

    /** @brief Identifier of the last processed operator. */
    OperatorID last_opidx = OperatorID::None;

    /** @brief Primary output stream (artefact 1). */
    std::vector<uint8_t> arrResultStd;

    /** @brief Secondary output stream (artefact 2). */
    std::vector<uint8_t> arrResultExt;

    /** @brief Base working folder used by the external tools. */
    std::string iofolder;

    /** @brief Serialized global keys (GKeys) of the last packed block. */
    std::vector<uint8_t> buffGKeys;

    /** @brief Huffman packing result (LIDX + codes) of the last packed block. */
    std::vector<uint8_t> buffHfmn;

    /**
     * @brief Packs one block with VHPCK81Mgr: global keys + local Huffman packing.
     * @param workingFolder Working folder (meta cache subfolder, logs).
     * @param spck Pack metadata and output buffer.
     * @param iparams Input parameters.
     * @return vok on success, otherwise an error code.
     */
    verr PackAndWrite(
        const std::string & workingFolder,
        sPck *spck,
        sInParams &iparams);

    /**
     * @brief Cells/move filter (MOVE_FILTER_B, cl_filter_b preset).
     * @param arrsrc Source data array.
     * @return vok on success, otherwise an error code.
     */
    verr ApplyFilter_VHCELLS256(const std::vector<uint8_t> & arrsrc);

    /**
     * @brief ZX/move filter (MOVE_FILTER_ZX, zx_filter_b preset).
     * @param arrsrc Source data array.
     * @return vok on success, otherwise an error code.
     */
    verr ApplyFilter_ZxMove(const std::vector<uint8_t> &arrsrc);

    /**
     * @brief RDROP filter (pushk2pre3rdrop) with the given block size.
     * @param arrsrc Source data array.
     * @param bsize RDROP block size in bytes.
     * @return vok on success, otherwise an error code.
     */
    verr ApplyFilter_CellsRDrop(const std::vector<uint8_t> &arrsrc, uint16_t bsize);

    /**
     * @brief ZX split filter (pushk2pre6splmr): bitmap 6144 / attributes 768.
     * @param arrsrc Source data array (exactly 6912 bytes).
     * @return vok on success, otherwise an error code.
     */
    verr ApplyFilter_ZxSplit(const std::vector<uint8_t> &arrsrc);

    /**
     * @brief XSVF split filter (pushk2pre5xsvf): cmd + data streams.
     * @param arrsrc Source data array.
     * @return vok on success, otherwise an error code.
     */
    verr ApplyFilter_XsvfSplit(const std::vector<uint8_t> &arrsrc);

    /**
     * @brief XSVF RLE filter (pushk2pre7rle, d-mode): ctl + dat streams.
     * @param arrsrc Source data array.
     * @return vok on success, otherwise an error code.
     */
    verr ApplyFilter_XsvfRle(const std::vector<uint8_t> &arrsrc);

    /**
     * @brief BF16 split filter (pushk2pre4bf16): e8 + sm8 pipeline streams.
     * @param arrsrc Source data array (non-empty, even sized).
     * @return vok on success, otherwise an error code.
     */
    verr ApplyFilter_Bf16Split(const std::vector<uint8_t> &arrsrc);

    /**
     * @brief Generic Move-filter call (pushk2pre1move) with a ready YAML config.
     * @param arrsrc Source data array.
     * @param yml_byte_vector Filter YAML configuration.
     * @return vok on success, otherwise an error code.
     */
    verr ApplyFilter1Move_General(const std::vector<uint8_t> & arrsrc, const std::vector<uint8_t> & yml_byte_vector);

    /**
     * Inspect & Generate Entropy Scanner report / log
     */
    verr GenerateHeatingMap(const std::vector<uint8_t> &arr, const std::string &workingFolder);
};
