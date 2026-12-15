#include "lidxgidx.hpp"

/**
 * @brief Расширяет глобальную таблицу ключей локальной и строит таблицу переиндексации.
 *
 * @details
 * Для каждого локального ключа ищется совпадение в глобальной базе
 * (KeysDB::FindIdx по содержимому keybin и длине symlen). При отсутствии
 * совпадения ключ копируется в конец глобальной базы, при наличии — глобальный
 * счётчик symcnt увеличивается на локальный. Дубликаты не создаются.
 *
 * @param globalkeys глобальная база ключей (модифицируется: add / symcnt)
 * @param localkeys  локальная база ключей блока (только чтение)
 * @return reidx_table размером localkeys.size(): result[i] = глобальный индекс локального ключа i
 */
reidx_table VHLidxGidx::MergeLocalAndGlobalTables(KeysDB &globalkeys, const KeysDB &localkeys) {

    // Re-IDX Table: Local to Global
    reidx_table tbl_ltog(localkeys.size(), -1);

    // Global Keys DB append : localkeys to globalkeys
    for (int i = 0; i < localkeys.size(); i++) {

        const sKey &k = localkeys[i];

        int idxg = globalkeys.FindIdx(k.keybin, k.symlen);

        // Create global key or Update cnt value if exist
        if (idxg == -1) {

            idxg = globalkeys.size();
            globalkeys.add(k);

        } else {
            globalkeys[idxg].symcnt += k.symcnt;
        }
        tbl_ltog[i] = idxg;
    }

    return tbl_ltog;
}

/**
 * @brief Дополняет глобальный список репов локальными репами блока.
 *
 * @details
 * Для каждой точки повтора из localreps: смещение ребазится в координаты
 * части (offs + srcoffset), локальный индекс ключа заменяется глобальным
 * по таблице tbl, точка добавляется в конец globalreps. Локальный индекс
 * вне границ tbl — ошибка eErrIdxOutOfRange.
 *
 * @param globalreps глобальный список репов (модифицируется: append)
 * @param localreps  локальные репы блока (только чтение)
 * @param tbl        таблица local->global из MergeLocalAndGlobalTables()
 * @param srcoffset  смещение блока в исходных данных части
 * @return vok при успехе, иначе eErrIdxOutOfRange
 */
verr VHLidxGidx::ExtendGlobalReps(
    RepCounter &globalreps,
    const RepCounter &localreps,
    const reidx_table &tbl,
    uint32_t srcoffset) {

    // * Global Reps DB append *
    // with replacement `local_key_idx` > `global_key_idx`
    for (int i = 0; i < localreps.size(); i++) {

        // Replace key
        int lidx = localreps[i].keyidx;

        // Defensive: local key index must be present in reidx table
        if (lidx < 0 || static_cast<size_t>(lidx) >= tbl.size())
            return verror(eErrIdxOutOfRange);

        int loffs = localreps[i].offs + srcoffset;
        int gidx = tbl[lidx];
        globalreps.insert(loffs, gidx);
    }

    return vok;
}

/**
 * @brief Переносит локальные ключи и репы блока в глобальные базы.
 *
 * @details
 * Композитная операция: слияние локальной таблицы ключей в глобальную
 * с построением таблицы переиндексации local->global
 * (MergeLocalAndGlobalTables), затем перенос репов блока в глобальный
 * список по этой таблице (ExtendGlobalReps).
 *
 * @param globalkeys глобальная база ключей (модифицируется: add / symcnt)
 * @param localkeys  локальная база ключей блока (только чтение)
 * @param globalreps глобальный список репов (модифицируется: append)
 * @param localreps  локальные репы блока (только чтение)
 * @param srcoffset  смещение блока в исходных данных части
 * @return vok при успехе, иначе eErrIdxOutOfRange
 */
verr VHLidxGidx::TransferLocalGlobalKeysReps(
    KeysDB &globalkeys,
    const KeysDB &localkeys,
    RepCounter &globalreps,
    const RepCounter &localreps,
    uint32_t srcoffset) {

    // Global Keys DB append : localkeys to globalkeys, re-IDX table local->global
    reidx_table tbl_ltog = MergeLocalAndGlobalTables(globalkeys, localkeys);

    // Global Reps DB append with replacement local_key_idx > global_key_idx
    return ExtendGlobalReps(globalreps, localreps, tbl_ltog, srcoffset);
}
