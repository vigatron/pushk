#include "pck81mgr.hpp"

#include "log/logkey/logkey.hpp"
#include "log/logkeyslist/logkeyslist.hpp"
#include "log/logreps/logrepsarray.hpp"

#include "logblock.hpp"
#include "logmisc.hpp"
#include "logratetbl.hpp"

#include "vhfsys.hpp"


// ============================================================================
// Стадия 2 : Многослойное сканирование блока
// ============================================================================

/**
 * @brief Многослойное сканирование одного блока (поиск локальных ключей).
 *
 * @details
 * Сбрасывает локальные коллекции блока (Reset()), при необходимости создает
 * каталог кэша, готовит CRC-L1 кэш метаблока и вызывает FindAllKeysInMidBlock()
 * для поиска ключей блока. Перенос локальных результатов в глобальные базы
 * выполняет вызывающий код (CollectGlobalKeys через
 * VHLidxGidx::TransferLocalGlobalKeysReps()).
 *
 * @param pck         структура паковки блока
 * @param cachefolder каталог кэша метаблока (создается при отсутствии)
 * @param params      входные параметры
 * @return vok при успехе; 1 - ошибка кэша; 2 - ошибка создания каталога;
 *         eErrKeys - ошибка поиска ключей
 */
verr VHPCK81Mgr::MultilayerScanMidBlock(
    const std::vector<uint8_t> & arrsrc,
    const std::string & cachefolder,
    sInParams & params) {

    Reset();

    // Load or Generate CRC-Metablock : TODO Big files
    if (!VHFSYS::DirExist(cachefolder)) {
        verr vmkdir = VHFSYS::CreateNestedDir(cachefolder);
        if (vmkdir != vok)
            return verrmsg(2, "meta-crc cache folder creation failed: " + cachefolder);
    }

    if (!cachel1.init(arrsrc, cachefolder)) {
        return verrmsg(1, "can't load or generate meta-crc-block: " + cachefolder);
    }

    // Original source block
    dbg.memblk(arrsrc);

    if (vok != FindAllKeysInMidBlock(arrsrc, params)) {
        dbg.txtnl("FindAllKeysInMidBlock() Keys scanning error");
        return verror(eErrKeys);
    }

    return vok;
}

/**
 * @brief Итеративный поиск и вырезание ключей в блоке.
 *
 * @details
 * Пока в блоке остаются доступные участки: выбирает лучший ключ по всем
 * уровням глубины (ScanAllKeysAllLevels), вырезает его вхождения
 * (sldwnd.CutParts) и добавляет результат в локальные keys_fin / reps_fin.
 * По завершении сортирует репы по смещению и рассчитывает атрибуты ключей.
 *
 * @param arrsrc  исходный блок данных
 * @param iparams входные параметры (в т.ч. dbg.stopAtIteration)
 * @return vok при успехе; 1 - ошибка CutParts()/незакрытые участки;
 *         3 - ошибка reps_fin.append()
 */
verr VHPCK81Mgr::FindAllKeysInMidBlock(
    const std::vector<uint8_t> & arrsrc,
    sInParams & iparams) {

    dbg.txtnl("FindAllKeysInMidBlock() Starting keys search ...");

    sldwnd.SetSource(arrsrc);

    gRntStatus.ResetIterationCouter();

    // 1. Обрабатываем доступные участки блока
    while (sldwnd.isRangesAvail()) {

        // Заголовок
        size_t blockNumber = gRntStatus.GetBlockNumber();
        size_t iteration = gRntStatus.GetIterationCounter();
        // sldwnd.getrangelist()
        LOGBlockNIterN(blockNumber, iteration);

        // LOG: Активные участки блока
        if (iparams.dbg.dmpmem)
            LOGShowAvailBlockMap(arrsrc, sldwnd.getrangelist());

        // Режим отладки : выход по достижению
        // уcтановленного количества итераций
        if (iparams.dbg.stopAtIteration != -1) {
            if (gRntStatus.GetIterationCounter() == iparams.dbg.stopAtIteration)
                break;
        }

        // Scan 63-...-8-7-6-5-4-3-2-1
        // if nothing left - goto pack stage
        bool flagdbg = iparams.dbg.dbgScanAllKeysAllLevels_KeysCountCandid;
        if (!ScanAllKeysAllLevels(arrsrc, MAX_KEY_DEPTH, flagdbg, iparams)) {
            break;
        }

        // BestSeq from all layers
        const sKey &keyBest = keys_rate_table.getbest();
        MULTILOGKey(keyBest);

        // Список с общим итерационным индексом
        const RepCounter &repArrBest = reps_can;

        //
        LOGRepsArray(repArrBest, "reps_lcl:");

        // Mark area as used
        //  > CutFixedLength key from datasource
        if (!sldwnd.CutParts(keyBest.symlen, repArrBest)) {
            return verror(1);
        }

        // *Результат итерации*
        // Оптимальный кандидат по длинне + рейтингу компактной записи
        // 1. KeySeq: Добавляем оптимального кандидата + reps > в базу
        {
            keys_fin.add(keyBest);
            if (!reps_fin.append(repArrBest))
                return verror(3);
        }

        gRntStatus.IncrementIteration();
    }

    // Fast Check for algo corruption
    if (sldwnd.getrangelist().size()) {
        return verrmsg(1, "Scan Chunks still avail after key scan / block");
    }

    // Sort mount-points by addr/offs
    if (iparams.dbg.dmpreps) {
        dbgrps.txtnl("Sorting ...");
    }

    reps_fin.sortByOffset();

    if (iparams.dbg.dmpreps) {
        LOGRepsArray(reps_fin, "reps_fin :");
    }

    dbghuff.itxt("\nLocal block keys list ( %d keys )\n", keys_fin.size());
    keys_fin.CalcAllKeysResolution();
    keys_fin.CalcAllKeysType();

    LOGKeysList(eLogGroup_huff, keys_fin, true);

    return vok;
}

// -------------------------------------------------------------
// Scan all depths
// -------------------------------------------------------------

/**
 * @brief Сканирует блок на всех уровнях глубины и выбирает лучший ключ.
 *
 * @details
 * Для уровней MAX_KEY_DEPTH..1 ищет лучший ключ уровня (sldwnd), заносит его
 * в таблицу рейтингов и при улучшении коэффициента запоминает репы уровня
 * как кандидата (reps_can). Результат определяется таблицей рейтингов.
 *
 * @param arrsrc          не используется (источник уже задан в sldwnd)
 * @param flagdbg_cadidcnt true - логировать количество кандидатов по уровням
 * @param iparams          входные параметры (флаги отладки для sldwnd)
 * @return true если кандидат-ключ найден
 */
bool VHPCK81Mgr::ScanAllKeysAllLevels(
    const std::vector<uint8_t> &arrsrc,
    uint8_t llmax,
    bool flagdbg_cadidcnt,
    const sInParams &iparams) {

    // All DEPTHS Table
    keys_rate_table.ResetAllLevels();

    reps_can.clear();

    // Scan chunks and find new key
    for (uint8_t lvocab = llmax; lvocab > 0; lvocab--) {

        cachel1.cleanmarks();
        sldwnd.ClearLevelKeys();

        // Search best key (if avail)
        int idxBestLocal = sldwnd.SearchBestIdxAtLevel(cachel1, lvocab, iparams);

        // не найдено ключей заданной длинны ?
        if (idxBestLocal == -1) {

            keys_rate_table.resetlevel(lvocab);

        } else {

            // Store best key to Level Ratings Table
            const sKey &keybest = sldwnd.getkey(idxBestLocal);
            keys_rate_table.ProcessKey(keybest, lvocab);

            // Более выгодный вариант последовательности найден ? ( текущей длинны )
            const sRate &srate = keys_rate_table.getrate(lvocab);
            if (keys_rate_table.BetterRatioFactor(srate)) {

                // Находим все положения ключа на участках
                SlidingWindow::keyloc key = {.pos = keybest.offset, .len = keybest.symlen};
                reps_lev = sldwnd.CollectRepsInBlock(key, idxBestLocal);

                keys_rate_table.SetBest(srate, keybest, reps_lev);

                // Store repcontent:
                //   Reps seq copied only for best choice
                int lastidx = keys_fin.size();
                reps_can.createfrom(reps_lev, idxBestLocal, lastidx);
            }

            if (flagdbg_cadidcnt) {
                dbg.I2("ScanAllKeysAllLevels() L=%d Candid keys count: %d",
                       lvocab, sldwnd.keyscount());
            }
        }

    }    // Следующий размер ключа (-1)

    LOGRateTable(keys_rate_table);

    return keys_rate_table.isCandidValid();
}
