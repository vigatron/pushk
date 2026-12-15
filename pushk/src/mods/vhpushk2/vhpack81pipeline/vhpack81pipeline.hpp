#pragma once

#include "vhplatform.hpp"
#include "vhpushk2/vhpack81operator/vhpack81operator.hpp"

#include <vector>

// -------------------------------------------------------
// DataArrayType #1-#6
// -------------------------------------------------------
// 0) <default>    Huffman only
// 1) .cells       Standard (pagesize=64 bytes)
// 2) .cells       vertical gradient (pagesize=2048 bytes)
// 3) .scr         ZX Screen Dump: bin + attrs
// 4) .xsvf        Xilinx JTAG file: cmds + data
// 5) .bf16        BF16 array, 2 bytes per value

/**
 * @brief Тип входных данных, определяющий пресет операторов конвейера.
 * @note Значения соответствуют разделам DataArrayType #0-#5.
 */
enum class DataArrType : uint8_t
{
    Def = 0,           ///< <default>: только Huffman
    CellsStd = 1,      ///< .cells, стандартный
    CellsVGrad = 2,    ///< .cells, вертикальный градиент (RDROP 2048)
    ZxScr = 3,         ///< .scr, ZX Screen Dump
    Xsvf = 4,          ///< .xsvf, Xilinx JTAG
    Bf16 = 5,          ///< .bf16, 2 байта на значение
    Count = 6
};

/**
 * @brief VHPack81Pipeline - hardcoded pipeline presets for PUSHK v81 compression.
 *
 * Stateless holder of static preset tables: the operator sequence for a
 * data type is fixed at compile time and selected by DataArrType.
 * The class is non-instantiable; all accessors are static.
 * There is no instance state and no serialization: a pipeline is
 * identified solely by its DataArrType value.
 */
class VHPack81Pipeline
{
  public:
    struct stPipelineChunk
    {
        OperatorID operator_id;
        uint8_t src_track_id;
        uint8_t dst1_track_id;
        uint8_t dst2_track_id;
    };

    // Non-instantiable: stateless preset holder, static accessors only
    VHPack81Pipeline() = delete;
    VHPack81Pipeline(const VHPack81Pipeline &) = delete;
    VHPack81Pipeline &operator=(const VHPack81Pipeline &) = delete;
    VHPack81Pipeline(VHPack81Pipeline &&) = delete;
    VHPack81Pipeline &operator=(VHPack81Pipeline &&) = delete;

    /**
     * @brief Get the number of pipeline chunks in the preset for a data type.
     * @param dtype Input data type.
     * @return Chunk count, or 0 for an invalid data type.
     */
    static uint8_t GetPipelineCount(DataArrType dtype);

    /**
     * @brief Get a pipeline chunk by index from the preset for a data type.
     * @param dtype Input data type.
     * @param pos Chunk index in the range [0, GetPipelineCount(dtype)).
     * @return Chunk reference, or pipeline_invalid (OperatorID::None)
     *         when dtype is invalid or pos is out of range.
     */
    static const stPipelineChunk &GetPipeline(DataArrType dtype, uint8_t pos);

    /**
     * @brief Calculate the total number of tracks in the preset for a data type.
     * @details Finds the maximum of dst1_track_id and dst2_track_id over all
     *          chunks of the preset and returns that maximum + 1 (track IDs
     *          are 0-based, so the result is the total track count).
     *          A dst2_track_id of 0 means "no second destination" and never
     *          affects the maximum, since dst1_track_id is always >= 1.
     * @param dtype Input data type.
     * @return Total track count (max dst track ID + 1), or 0 for an invalid data type.
     */
    static uint8_t CalcTracksCountTotal(DataArrType dtype);

    /** */
    static uint8_t ArtefactsCount(const stPipelineChunk & pipe)
    {
        uint cnt1 = (pipe.dst1_track_id != 0) ? 1: 0;
        uint cnt2 = (pipe.dst2_track_id != 0) ? 1: 0;
        return cnt1 + cnt2;
    }

    /**
     * @brief Get the list of pipeline tracks to be serialized for a data type.
     * @details Returns a copy of the preset's serialized-block list
     *          (arrSerialized_datatypeN in vhpack81pipeline.cpp): track IDs
     *          of the final tracks to be written to the container after the
     *          pipeline run, in container order. Mutating the returned copy
     *          does not affect the static preset tables.
     * @param dtype Input data type.
     * @return Serialized track IDs for dtype, or an empty vector for an
     *         invalid data type.
     */
    static std::vector<uint8_t> GetPipelineSerializedBlocks(DataArrType dtype);
};
