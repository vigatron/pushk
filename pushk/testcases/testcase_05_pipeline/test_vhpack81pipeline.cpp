#include <cassert>
#include <string>
#include <iostream>
#include <vector>
#include "vhpack81pipeline.hpp"
#include "vhplatform.hpp"

static void safeassert(const std::string & msg, bool expr) {
    if(!expr) {
        std::cout << "safeassert() FAILED on " << msg << std::endl;
        exit(1);
    }
}

static void testGetPipelineDispatch() {
    std::cout << "\n[Test 1] GetPipeline / GetPipelineCount dispatch" << std::endl;

    // ZxScr/Xsvf presets are currently reduced to the split/RLE filters
    // (HuffPack chunks disabled until Huffman supports >129 leaves).
    const uint8_t expectedCounts[] = {1, 4, 3, 2, 2, 3};
    for (uint8_t t = 0; t < static_cast<uint8_t>(DataArrType::Count); ++t) {
        safeassert("GetPipelineCount matches preset size",
                   VHPack81Pipeline::GetPipelineCount(static_cast<DataArrType>(t)) == expectedCounts[t]);
    }

    // Out-of-range / invalid dtype
    const VHPack81Pipeline::stPipelineChunk & inv =
        VHPack81Pipeline::GetPipeline(static_cast<DataArrType>(DataArrType::Count), 0);
    safeassert("invalid dtype -> OperatorID::None", inv.operator_id == OperatorID::None);
    safeassert("invalid dtype -> count 0",
               VHPack81Pipeline::GetPipelineCount(static_cast<DataArrType>(DataArrType::Count)) == 0);

    // Def preset
    const auto & def0 = VHPack81Pipeline::GetPipeline(DataArrType::Def, 0);
    safeassert("Def[0] is HuffPack1024", def0.operator_id == OperatorID::HuffPack1024);
    safeassert("Def[0] tracks 0->1", def0.src_track_id == 0 && def0.dst1_track_id == 1);
    safeassert("Def[1] is invalid",
               VHPack81Pipeline::GetPipeline(DataArrType::Def, 1).operator_id == OperatorID::None);

    // CellsStd preset: last chunk and out-of-range
    const auto & cells3 = VHPack81Pipeline::GetPipeline(DataArrType::CellsStd, 3);
    safeassert("CellsStd[3] is HuffPack512", cells3.operator_id == OperatorID::HuffPack512);
    safeassert("CellsStd[3] tracks 3->5", cells3.src_track_id == 3 && cells3.dst1_track_id == 5);
    safeassert("CellsStd[4] is invalid",
               VHPack81Pipeline::GetPipeline(DataArrType::CellsStd, 4).operator_id == OperatorID::None);

    // ZxScr preset
    const auto & zx0 = VHPack81Pipeline::GetPipeline(DataArrType::ZxScr, 0);
    safeassert("ZxScr[0] is ZxSplit", zx0.operator_id == OperatorID::ZxSplit);
    safeassert("ZxScr[0] tracks 0->1,2", zx0.src_track_id == 0 && zx0.dst1_track_id == 1 && zx0.dst2_track_id == 2);
    const auto & zx1 = VHPack81Pipeline::GetPipeline(DataArrType::ZxScr, 1);
    safeassert("ZxScr[1] is ZxMove", zx1.operator_id == OperatorID::ZxMove);
    safeassert("ZxScr[1] tracks 1->3", zx1.src_track_id == 1 && zx1.dst1_track_id == 3);
    safeassert("ZxScr[2] is invalid",
               VHPack81Pipeline::GetPipeline(DataArrType::ZxScr, 2).operator_id == OperatorID::None);

    // Xsvf preset
    const auto & xsvf0 = VHPack81Pipeline::GetPipeline(DataArrType::Xsvf, 0);
    safeassert("Xsvf[0] is XsvfSplit", xsvf0.operator_id == OperatorID::XsvfSplit);
    safeassert("Xsvf[0] tracks 0->1,2", xsvf0.src_track_id == 0 && xsvf0.dst1_track_id == 1 && xsvf0.dst2_track_id == 2);
    const auto & xsvf1 = VHPack81Pipeline::GetPipeline(DataArrType::Xsvf, 1);
    safeassert("Xsvf[1] is XsvfRle", xsvf1.operator_id == OperatorID::XsvfRle);
    safeassert("Xsvf[1] tracks 2->3,4", xsvf1.src_track_id == 2 && xsvf1.dst1_track_id == 3 && xsvf1.dst2_track_id == 4);
    safeassert("Xsvf[2] is invalid",
               VHPack81Pipeline::GetPipeline(DataArrType::Xsvf, 2).operator_id == OperatorID::None);

    // Bf16 preset: Bf16Split produces 2 pipeline streams (e8 + sm8)
    const auto & bf0 = VHPack81Pipeline::GetPipeline(DataArrType::Bf16, 0);
    safeassert("Bf16[0] is Bf16Split", bf0.operator_id == OperatorID::Bf16Split);
    safeassert("Bf16[0] tracks 0->1,2", bf0.src_track_id == 0 && bf0.dst1_track_id == 1 && bf0.dst2_track_id == 2);
    safeassert("Bf16Split has 2 pipeline artefacts",
               VHPack81Operator::ArtefactsCount(OperatorID::Bf16Split) == 2);
    safeassert("Bf16[3] is invalid",
               VHPack81Pipeline::GetPipeline(DataArrType::Bf16, 3).operator_id == OperatorID::None);

    std::cout << "  PASS" << std::endl;
}

static void testCalcTracksCountTotal() {
    std::cout << "\n[Test 2] CalcTracksCountTotal" << std::endl;

    const uint8_t expectedCounts[] = {2, 6, 5, 4, 5, 6};
    for (uint8_t t = 0; t < static_cast<uint8_t>(DataArrType::Count); ++t) {
        safeassert("CalcTracksCountTotal matches preset tracks",
                   VHPack81Pipeline::CalcTracksCountTotal(static_cast<DataArrType>(t)) == expectedCounts[t]);
    }

    // Out-of-range / invalid dtype
    safeassert("invalid dtype -> 0",
               VHPack81Pipeline::CalcTracksCountTotal(static_cast<DataArrType>(DataArrType::Count)) == 0);

    std::cout << "  PASS" << std::endl;
}

static void testGetPipelineSerializedBlocks() {
    std::cout << "\n[Test 3] GetPipelineSerializedBlocks" << std::endl;

    const std::vector<std::vector<uint8_t>> expectedBlocks = {
        {1},       // Def
        {4, 5},    // CellsStd
        {2, 4},    // CellsVGrad
        {2, 3},    // ZxScr
        {1, 3, 4}, // Xsvf
        {2, 4, 5}  // Bf16
    };
    for (uint8_t t = 0; t < static_cast<uint8_t>(DataArrType::Count); ++t) {
        safeassert("GetPipelineSerializedBlocks matches preset serialized tracks",
                   VHPack81Pipeline::GetPipelineSerializedBlocks(static_cast<DataArrType>(t)) == expectedBlocks[t]);
    }

    // Out-of-range / invalid dtype
    safeassert("invalid dtype -> empty",
               VHPack81Pipeline::GetPipelineSerializedBlocks(static_cast<DataArrType>(DataArrType::Count)).empty());
    safeassert("out-of-range dtype -> empty",
               VHPack81Pipeline::GetPipelineSerializedBlocks(static_cast<DataArrType>(255)).empty());

    // Returned value is a copy: mutating it must not corrupt the preset
    std::vector<uint8_t> blocks = VHPack81Pipeline::GetPipelineSerializedBlocks(DataArrType::CellsStd);
    safeassert("CellsStd blocks non-empty before mutation", !blocks.empty());
    blocks[0] = 255;
    safeassert("mutating returned copy does not affect preset",
               VHPack81Pipeline::GetPipelineSerializedBlocks(DataArrType::CellsStd) == expectedBlocks[1]);

    std::cout << "  PASS" << std::endl;
}

static void testHuffPackOperatorIds() {
    std::cout << "\n[Test 4] HuffPack256/512/1024 operator IDs and artefacts" << std::endl;

    // Numeric IDs (guards the 256 insertion shift: 512 and 1024 moved up by one)
    safeassert("HuffPack256 == 10",
               static_cast<uint8_t>(OperatorID::HuffPack256) == 10);
    safeassert("HuffPack512 == 11",
               static_cast<uint8_t>(OperatorID::HuffPack512) == 11);
    safeassert("HuffPack1024 == 12",
               static_cast<uint8_t>(OperatorID::HuffPack1024) == 12);

    // Each HuffPack operator produces exactly 1 artefact (s_artefactsCount
    // must stay aligned with the numeric OperatorID values above)
    safeassert("HuffPack256 has 1 artefact",
               VHPack81Operator::ArtefactsCount(OperatorID::HuffPack256) == 1);
    safeassert("HuffPack512 has 1 artefact",
               VHPack81Operator::ArtefactsCount(OperatorID::HuffPack512) == 1);
    safeassert("HuffPack1024 has 1 artefact",
               VHPack81Operator::ArtefactsCount(OperatorID::HuffPack1024) == 1);

    // Free codes 13..15 remain unassigned
    safeassert("code 13 (free) has 0 artefacts",
               VHPack81Operator::ArtefactsCount(static_cast<OperatorID>(13)) == 0);

    std::cout << "  PASS" << std::endl;
}

int main() {
    std::cout << "=== VHPack81Pipeline Test Suite ===" << std::endl;

    testGetPipelineDispatch();
    testCalcTracksCountTotal();
    testGetPipelineSerializedBlocks();
    testHuffPackOperatorIds();

    std::cout << "\n=== ALL TESTS PASSED ===" << std::endl;
    return 0;
}
