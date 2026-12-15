#pragma once

#include <cstdint>
#include <vector>

#include "pack81keysdb.hpp"
#include "pack81rangeslist.hpp"
#include "pack81repsc.hpp"

#include "vhtimerstamp.hpp"

#include "vhmetablock_cache.hpp"

class sInParams;

// -------------------------------------------------------------
// Sliding Window
// -------------------------------------------------------------
class SlidingWindow {

  public:

    struct keyloc {
        std::size_t pos;
        std::size_t len;
    };

    //
    SlidingWindow();

    //
    void SetSource(const std::vector<uint8_t> &arrsrc);

    //
    void ClearLevelKeys() {
        keys_local_level.clear();
    }

    //
    const std::vector<uint8_t> &data() {
        return srcmem;
    }

    //
    const VHRangesList &getrangelist() {
        return rnglst;
    }

    //
    const sKey &getkey(int idx) {
        return keys_local_level[idx];
    }

    //
    const int keyscount() {
        return keys_local_level.size();
    }

    // Проход по уровню и сбор повторов
    int SearchBestIdxAtLevel(
        BlockMetaCache &cache,
        int level,
        const sInParams &iparams);

    //
    int FindNewKeyInBlockTS(
        const std::vector<uint8_t> &arrsrc,
        const BlockMetaCache &cache,
        const VHRangesList &rangelist,
        const KeysDB &keyslist,
        uint16_t searchpos,
        std::size_t level);

    //
    int CountKeysInBlock(
        const std::vector<uint8_t> &memblk,
        const VHRangesList &rangeslist,
        const keyloc &key);

    //
    const RepCounter &CollectRepsInBlock(
        // const std::vector<uint8_t> & memblk,
        // const VHRangesList & rangeslist,
        const keyloc &key,
        uint16_t newidx);

    //
    bool isRangesAvail() const;

    //
    bool CutParts(uint16_t len, const RepCounter &reps);

  private:
    std::vector<uint8_t> srcmem;

    // Список активных участков блока для анализа
    VHRangesList rnglst;

    // Локальный список последовательностей для заданной длинны
    KeysDB keys_local_level;

    // Точки повтора локальных ключей для заданной длинны
    RepCounter reps_local_leys;

    // Benchmarks
    VHTimerStamp bm_scanlocaldepth;
    VHTimerStamp bm_findkey;
    VHTimerStamp bm_calckeyinblock;

    // Обьекты на участке
    RepCounter repsrng;

    // Список всех обьектов на всех участках
    RepCounter reps;

    //
    RepCounter repstmp;

    //
    int ScanForNewKey(
        const std::vector<uint8_t> &arrsrc,
        const BlockMetaCache &cache,
        const VHRangesList &rangelist,
        const KeysDB &keyslist,
        uint16_t scankeyoffs,
        uint8_t llkey);

    //
    int CountKeysInRange(
        const std::vector<uint8_t> &memblk,
        const VHRange &range,
        const keyloc &key);

    //
    const RepCounter &CollectRepsInRange(
        const std::vector<uint8_t> &memblk,
        const VHRange &range,
        const keyloc &key,
        uint16_t newidx);
};
