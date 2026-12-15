#include <cstring>

#include "sldwnd.hpp"
#include "structs/structinparams.hpp"
#include "pack81repsc.hpp"
#include "dbgclasses.hpp"
#include "logkeyslist.hpp"

#include "dbg/globaldbg.hpp"

enum enAssertModule {
    mod_assert_default = 0,
    mod_assert_pck81   = 1,
};


static constexpr std::string_view   str_cache_issue     = "Ouch: Cache L issue!";
static constexpr std::string_view   str_cuterr_irange   = "ERROR: CutKeyAllOccurrences() invalid range !";
static constexpr std::string_view   str_cuterr_failed   = "ERROR: CutKeyAllOccurrences() CutArea() failed!";


SlidingWindow::SlidingWindow() {
}

void SlidingWindow::SetSource(const std::vector<uint8_t> & arrsrc) {

    // Working with specified memory block
    srcmem = arrsrc;

    // One solid full chunk at start
    rnglst.setinitial(arrsrc.size());

}

bool SlidingWindow::isRangesAvail() const {
    return rnglst.size();
}


/**
 * @brief Быстрый подсчет совпадений в блоке
 * @details Подсчитывает повторы на всех валидных участках блока
 *
 * @param memblk исходный блок памяти
 * @param rangeslist список диапазонов сканирования
 * @param key шаблон
 * 
 * @return количество повторов
 */
int SlidingWindow::CountKeysInBlock(

    const std::vector<uint8_t> & memblk,
    const VHRangesList & rangeslist,
    const keyloc & key

) {
    int rcnt = 0;

    bm_calckeyinblock.start();

    for(int idx = 0; idx < rangeslist.size(); idx++)
    {
        const VHRange & rng = rangeslist[idx];
        if(rng.w() >= key.len)
        {
            int cnt = CountKeysInRange(memblk, rng, key);
            if(cnt < 0)
            {
                rcnt = -1;
                idx = rangeslist.size();
            }
            else
            {
                rcnt += cnt;
            }
        }
    }

    bm_calckeyinblock.stop();

    return rcnt;
}


/**
 * @brief Сбор совпадений в блоке
 * 
 * @param memblk исходный блок памяти
 * @param rangeslist сканируемые участки
 * @param key шаблон
 * @param newidx переназначение индекса
 */
const RepCounter & SlidingWindow::CollectRepsInBlock(
    // const std::vector<uint8_t> & memblk,
    // const VHRangesList & rangeslist,
    const keyloc & key,
    uint16_t newidx
) {

    reps.clear();

    for(int idx = 0; idx < rnglst.size(); idx++) {
        const VHRange & rng = rnglst[idx];
        if(rng.w() >= key.len) {
            repsrng = CollectRepsInRange(srcmem, rng, key, newidx);
            reps.append(repsrng);
        }
    }

    return reps;
}


/**
 * @brief Быстрый подсчет совпадений на участке
 * 
 * @param memblk блок памяти
 * @param range диапазон для поиска
 * @param keyoffs позиция ключа
 * @param keylen длинна ключа
 * 
 * @return количество совпадений
 */
int SlidingWindow::CountKeysInRange(

    const std::vector<uint8_t> & memblk,
    const VHRange & range,
    const keyloc & key

) {

    int rcnt = 0;
    std::size_t curpos = range.pos();
    std::size_t lenleft = range.w();

    while(lenleft >= key.len) {

        bool match = std::memcmp(
            memblk.data() + key.pos,
            memblk.data() + curpos,
            key.len) == 0;

        if(match) {
            rcnt++;
            curpos += key.len;
            lenleft -= key.len;
        } else {
            curpos++;
            lenleft--;
        }

    }

    return rcnt;
}

/**
 * 
 */
const RepCounter & SlidingWindow::CollectRepsInRange(

    const std::vector<uint8_t> & memblk,
    const VHRange & range,
    const keyloc & key,
    uint16_t newidx

) {

    std::size_t curpos = range.pos();
    std::size_t lenleft = range.w();

    repstmp.clear();
    repstmp.reserve(F1K);

    while(lenleft >= key.len) {

        bool match = std::memcmp(
            memblk.data() + key.pos,
            memblk.data() + curpos,
            key.len) == 0;

        if(match) {
            RepPoint pnt(curpos, newidx);
            repstmp.insert(pnt);
            curpos      += key.len;
            lenleft     -= key.len;
        } else {
            curpos++;
            lenleft--;
        }

    }

    return repstmp;
}


/**
 * 
 * 
 */
int SlidingWindow::FindNewKeyInBlockTS(

    const std::vector<uint8_t> & arrsrc,
    const BlockMetaCache & cache,
    const VHRangesList & rangelist,
    const KeysDB & keyslist,
    uint16_t searchpos,
    std::size_t level

) {

    int keypos;

    bm_findkey.start();

    // === DEBUGGING ===
    // if(possearch >= srclen)
    // {
    //     asm("nop");
    // }
    // === DEBUGGING ===

    // kfound = FindNewKey(srcdat, srclen, possearch, lvocab, &offsvocab);
    // if(kfound) {
    //     if(offsvocab >= 1974) {
    //         asm("nop");
    //     }

    // Есть участки для анализа ?
    if(rangelist.empty()) {
        keypos = -1;
    } else {
        keypos = ScanForNewKey(arrsrc, cache, rangelist, keyslist, searchpos, level);
    }

    bm_findkey.stop();

    return keypos;
}


// -------------------------------------------------------------
//
// -------------------------------------------------------------
int SlidingWindow::ScanForNewKey(

    const std::vector<uint8_t> & arrsrc,
    const BlockMetaCache & cache,
    const VHRangesList & rangelist,
    const KeysDB & keyslist,

    // Точка старта поиска
    uint16_t    scankeyoffs,
    uint8_t     llkey

) {

    // FindInitial() or ClosestForware() 
    // Ищем ищем сегмент данных который соответствует scankeyoffs
    // либо (!) следует сразу за scankeyoffs
    int idx = 0;

    if(scankeyoffs < rangelist[idx].pos())
        scankeyoffs = rangelist[idx].pos();

    if(!rangelist[idx].cover(scankeyoffs) ) {
        idx++;
        if(idx >= rangelist.size())
            return -1;
    }

    // Scan rest of chunks
    bool loop = true;

    while(loop) {

        const VHRange & rng = rangelist[idx];

        // Не помещается ключ ? Берем следующий участок
        int bytesleft = rng.w() - (scankeyoffs - rng.pos());
        if ( bytesleft < llkey ) {
            idx++;
            if(idx >= rangelist.size())
                return -1;
            scankeyoffs = rangelist[idx].pos(); 
            continue;
        }

        // Check Key in localblk database
        int idxexist = -1;
        bool flagPossiblyInCache = cache.check( arrsrc.size(), scankeyoffs, llkey );

        // CRC mark found, check : content avail ?
        if( flagPossiblyInCache ) {
            const uint8_t * pkey = arrsrc.data() + scankeyoffs;
            idxexist = keyslist.FindIdx( pkey, llkey );
        }

        bool cachemailf = (!flagPossiblyInCache)&&( idxexist != -1);
        asrts(!cachemailf, mod_assert_pck81, str_cache_issue);

        if (idxexist == -1) {
            return scankeyoffs;
        }

        scankeyoffs++;
    }

    return -1;
}


// Проход по уровню L
int SlidingWindow::SearchBestIdxAtLevel(
    BlockMetaCache & cache,
    int level,                          // ! *** УРОВЕНЬ
    const sInParams &iparams

) {
    
    bool        flagrunning	= true;
    uint16_t    possearch	= 0;

    bool        logmsg_level_counter = iparams.dbg.dbgScanKeysAllDepths_dmpiteration;
    bool        logmsg_bm_findnewkey = iparams.dbg.dbgScanKeysAllDepths_bm_newkey;
    bool        logmsg_bm_calckeysmatches = iparams.dbg.dbgScanKeysAllDepths_bm_calccount;

    if(logmsg_level_counter) {
        dbg.itxt("SearchBestIdxAtLevel %d\n", level);
        dbg.flush();
    }

    keys_local_level.clear();   // TODO: keys_lcl.reserve()
    reps_local_leys.clear();    // TODO: reps_lcl.reserve()

    bm_scanlocaldepth.start();

    while (flagrunning)
    {

        // Ищем новую последовательность заданной длинны
        int newkeypos = FindNewKeyInBlockTS(srcmem, cache, rnglst, keys_local_level, possearch, level);
        if(newkeypos == -1)
            break;

        // dbg.I2("ScanKeysAllDepths() kfound @ %d, l=%d", newkeypos, lvocab);

        // В следующей итерации
        possearch = newkeypos + 1;

        // Calculate matches
        keyloc keyoccurances = {
            .pos = static_cast<std::size_t>(newkeypos),
            .len = static_cast<std::size_t>(level) };
        int cntmatch = CountKeysInBlock(srcmem, rnglst, keyoccurances);
        if(cntmatch < 0) return -1;

        // Add candid Key to Local List + mark L1Cache
        cache.mark(srcmem.size(), newkeypos, level);
        keys_local_level.add( data(), newkeypos, level, cntmatch);

        // Show Benchmarks ?
        bool logflag = logmsg_bm_findnewkey || logmsg_bm_calckeysmatches;
        if(logflag) {
            dbg.itxt("keyoffs = %d", newkeypos);

            if(logmsg_bm_findnewkey) {
                long dly_findkey = bm_findkey.result_us();
                dbg.i1txt(" BM nkey=%dus ckey=%dus ", dly_findkey);
            }

            if(logmsg_bm_calckeysmatches) {
                long dly_calckey = bm_calckeyinblock.result_us();
                dbg.i1txt(" BM nkey=%dus ckey=%dus\n", dly_calckey);
            }
        }

    }

    bm_scanlocaldepth.stop();

    // long tstamp_sec = tstamp.result_sec();
    // dbg.i2txt("delay min:sec %d:%d\n", tstamp_sec / 60, tstamp_sec % 60);

    // if( params->dbg.dmpSeqKeys) {
    //     if( keys_local_level.size() ) {
    //         dbg.i2txt ("SEQ x%2d  count %5d  | ", lvocab, keys_local_level.size());
    //         dbg.itxt  (" Delay %'d usec\n", ts_measure_scanlocaldepth.result() );
    //         dbg.flush();
    //     }
    // }

    // Определяем максимальную разрядность ключей
    keys_local_level.CalcAllKeysResolution();
    keys_local_level.CalcAllKeysType();
    // LOGKeysList(eLogGroup_Def, keys_local_level, false);

    int idx = keys_local_level.FindMaxRate(level);
    return idx;
}

// -------------------------------------
//  Apply key: Cut from all occurrences 
// -------------------------------------
bool SlidingWindow::CutParts(uint16_t len, const RepCounter & reps) {

    for(int i=0; i < reps.size(); i++) {
        uint16_t offs = reps[i].offs;
        int idx = rnglst.FindByRange(offs, len);
        asrts(idx != -1, mod_assert_default, str_cuterr_irange);
        bool cutoperation = rnglst.CutArea(offs, len, idx);
        asrts(cutoperation, mod_assert_default, str_cuterr_failed);
    }

    dbgcut.itxt("Chunks count after key cut: %d\n", rnglst.size());
    dbgcut.flush();
    return true; }
