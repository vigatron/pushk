#include "vhpack81pipeline.hpp"

#include <iterator>  // std::size

namespace {

// Invalid pipeline settings
const VHPack81Pipeline::stPipelineChunk pipeline_invalid = {
    OperatorID::None, 0, 0, 0 };

// OPERATORS SEQUENCE - DataType 1 ( default )
static const VHPack81Pipeline::stPipelineChunk pipeline_operators_datatype0[] =
{
    {OperatorID::HuffPack1024, 0, 1, 0}
};

static const uint8_t arrSerialized_datatype0[] = {1};

// -----------------------------------------------------------------------------
// FileType / DataType #1 ( .cells standard )
// Tracks:
// 0-orig, 1-moved, 2-rdrpbin, 3-rdrbtbl, 4-packed_rdrop_bin, 5-packed_rdrop_tbl
// OPERATORS SEQUENCE
// -----------------------------------------------------------------------------
static const VHPack81Pipeline::stPipelineChunk pipeline_operators_datatype1[] =
{
    { OperatorID::CellsMove,      0,  1, 0},
    { OperatorID::CellsRDrop64,   1,  2, 3},
    { OperatorID::HuffPack1024,   2,  4, 0},
    { OperatorID::HuffPack512,    3,  5, 0}
};

static const uint8_t arrSerialized_datatype1[] = {4, 5};

// -----------------------------------------------------------------------------
// OPERATORS SEQUENCE - DataType 2 ( .cells )
// -----------------------------------------------------------------------------
static const VHPack81Pipeline::stPipelineChunk pipeline_operators_datatype2[] =
{
    { OperatorID::CellsRDrop2048, 0,  1, 2},
    { OperatorID::CellsMove,      1,  3, 0},
    { OperatorID::HuffPack1024,   3,  4, 0}
};

static const uint8_t arrSerialized_datatype2[] = {2, 4};

// -----------------------------------------------------------------------------
// OPERATORS SEQUENCE - DataType 3 ( .scr )
// -----------------------------------------------------------------------------
static const VHPack81Pipeline::stPipelineChunk pipeline_operators_datatype3[] =
{
    { OperatorID::ZxSplit,        0,  1, 2},
    { OperatorID::ZxMove,         1,  3, 0},
    // { OperatorID::HuffPack512,    3,  4, 0},
    // { OperatorID::HuffPack1024,   2,  5, 0}
};

static const uint8_t arrSerialized_datatype3[] = {2, 3};

// static const VHPack81Pipeline::stPipelineChunk pipeline_operators_datatype3[] =
// {
//     { OperatorID::ZxSplit,        0,  1, 2},    // 1 - scr, 2 - attr
//     { OperatorID::ZxMove,         1,  3, 0},    // 3 - scr (after move)
//     { OperatorID::CellsRDrop32,   3,  4, 5},    // #4 # 5 is RDROP bin + tbl
//     { OperatorID::HuffPack512,    4,  6, 0},    // Packing bin (after rdrop)
//     { OperatorID::HuffPack512,    5,  7, 0},    // packing tbl (after rdrop)
//     { OperatorID::HuffPack512,    2,  8, 0}     // packing atr
// };

// static const uint8_t arrSerialized_datatype3[] = {6, 7, 8};


// -----------------------------------------------------------------------------
// OPERATORS SEQUENCE - DataType 4 ( .xsvf )
// -----------------------------------------------------------------------------
// static const VHPack81Pipeline::stPipelineChunk pipeline_operators_datatype4[] =
// {
//     { OperatorID::XsvfSplit,      0,  1, 2}, // cmd + bin
//     { OperatorID::XsvfRle,        2,  3, 4}, // bin > rle_ctl + rle_dat
//     { OperatorID::HuffPack512,    1,  5, 0}, // pack xsvf cmds
//     { OperatorID::HuffPack512,    3,  6, 0}, // pack rle ctls
//     { OperatorID::HuffPack512,    4,  7, 0}  // pack dat
// };

// static const uint8_t arrSerialized_datatype4[] = {5, 6, 7};

static const VHPack81Pipeline::stPipelineChunk pipeline_operators_datatype4[] =
{
    { OperatorID::XsvfSplit,      0,  1, 2}, // cmd + bin
    { OperatorID::XsvfRle,        2,  3, 4}, // bin > rle_ctl + rle_dat
};

static const uint8_t arrSerialized_datatype4[] = {1, 3, 4};

// --------------------------
// * Full Stage / TODO
// --------------------------
// 0 - Original             |
// 1 - XSVF Cmds            |
// 2 - XSVF Bin             |
// 3 - RLE Ctrl             |
// 4 - RLE Data             |
// 5 - RLE Ctrl RDrop BIN   |
// 6 - RLE Ctrl RDrop TBL   |
// 7 - RLE Data RDrop Bin   |
// 8 - RLE Data RDrop TBL   |


// -----------------------------------------------------------------------------
// OPERATORS SEQUENCE - DataType 5 ( .bf16 )
// -----------------------------------------------------------------------------
static const VHPack81Pipeline::stPipelineChunk pipeline_operators_datatype5[] =
{
    { OperatorID::Bf16Split,      0,  1, 2},
    { OperatorID::CellsRDrop32,   1,  3, 4},
    { OperatorID::HuffPack512,    3,  5, 0}
};

static const uint8_t arrSerialized_datatype5[] = {2, 4, 5};


// -----------------------------------------------------------------------------
// Table of pipeline presets, indexed by DataArrType value
// -----------------------------------------------------------------------------
struct stPipelineTable
{
    const VHPack81Pipeline::stPipelineChunk *chunks;
    uint8_t count;
    const uint8_t *serialized_blocks;
    uint8_t serialized_blocks_count;
};

const stPipelineTable pipeline_tables[] =
{
    { pipeline_operators_datatype0, std::size(pipeline_operators_datatype0),
      arrSerialized_datatype0, std::size(arrSerialized_datatype0) },
    { pipeline_operators_datatype1, std::size(pipeline_operators_datatype1),
      arrSerialized_datatype1, std::size(arrSerialized_datatype1) },
    { pipeline_operators_datatype2, std::size(pipeline_operators_datatype2),
      arrSerialized_datatype2, std::size(arrSerialized_datatype2) },
    { pipeline_operators_datatype3, std::size(pipeline_operators_datatype3),
      arrSerialized_datatype3, std::size(arrSerialized_datatype3) },
    { pipeline_operators_datatype4, std::size(pipeline_operators_datatype4),
      arrSerialized_datatype4, std::size(arrSerialized_datatype4) },
    { pipeline_operators_datatype5, std::size(pipeline_operators_datatype5),
      arrSerialized_datatype5, std::size(arrSerialized_datatype5) },
};

static_assert(std::size(pipeline_tables) == static_cast<size_t>(DataArrType::Count),
              "pipeline_tables must cover all DataArrType values");

} // namespace

/** */
uint8_t VHPack81Pipeline::GetPipelineCount(DataArrType dtype)
{
    const size_t idx = static_cast<uint8_t>(dtype);
    if (idx >= std::size(pipeline_tables)) {
        return 0;
    }
    return pipeline_tables[idx].count;
}

/** */
const VHPack81Pipeline::stPipelineChunk & VHPack81Pipeline::GetPipeline(DataArrType dtype, uint8_t pos)
{
    const size_t idx = static_cast<uint8_t>(dtype);
    if (idx >= std::size(pipeline_tables)) {
        return pipeline_invalid;
    }
    const stPipelineTable &tbl = pipeline_tables[idx];
    if (pos >= tbl.count) {
        return pipeline_invalid;
    }
    return tbl.chunks[pos];
}

/** */
uint8_t VHPack81Pipeline::CalcTracksCountTotal(DataArrType dtype)
{
    const size_t idx = static_cast<uint8_t>(dtype);
    if (idx >= std::size(pipeline_tables)) {
        return 0;
    }
    const stPipelineTable &tbl = pipeline_tables[idx];
    uint8_t max_track = 0;
    for (uint8_t pos = 0; pos < tbl.count; ++pos) {
        const stPipelineChunk &chunk = tbl.chunks[pos];
        if (chunk.dst1_track_id > max_track) max_track = chunk.dst1_track_id;
        if (chunk.dst2_track_id > max_track) max_track = chunk.dst2_track_id;
    }
    return static_cast<uint8_t>(max_track + 1);
}

/** */
std::vector<uint8_t> VHPack81Pipeline::GetPipelineSerializedBlocks(DataArrType dtype)
{
    const size_t idx = static_cast<uint8_t>(dtype);
    if (idx >= std::size(pipeline_tables)) {
        return {};
    }
    const stPipelineTable &tbl = pipeline_tables[idx];
    if (tbl.serialized_blocks_count == 0) {
        return {};
    }
    return std::vector<uint8_t>(tbl.serialized_blocks,
                                tbl.serialized_blocks + tbl.serialized_blocks_count);
}
