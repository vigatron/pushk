#pragma once

#include <cstdint>
#include <vector>

#include "pack81keysdb.hpp"
#include "pack81repsc.hpp"

using reidx_table = std::vector<int>;

// Ошибки VHLidxGidx
enum enErrLidxGidx {
    eErrIdxOutOfRange = 1    // локальный keyidx вне границ reidx-таблицы
};

class VHLidxGidx {
  public:
    /**
     * @brief Сливает локальную таблицу ключей в глобальную (дедуп + накопление symcnt).
     *
     * @param globalkeys глобальная база ключей (модифицируется)
     * @param localkeys  локальная база ключей блока (только чтение)
     * @return таблица local->global: result[i] = глобальный индекс локального ключа i
     */
    static reidx_table MergeLocalAndGlobalTables(
        KeysDB &globalkeys,
        const KeysDB &localkeys);

    /**
     * @brief Дополняет глобальный список репов локальными репами блока.
     *
     * @details
     * Для каждой точки повтора из localreps: смещение ребазится в координаты
     * части (offs + srcoffset), локальный индекс ключа заменяется глобальным
     * по таблице tbl, точка добавляется в конец globalreps.
     *
     * @param globalreps глобальный список репов (модифицируется: append)
     * @param localreps  локальные репы блока (только чтение)
     * @param tbl        таблица local->global из MergeLocalAndGlobalTables()
     * @param srcoffset  смещение блока в исходных данных части
     * @return vok при успехе, иначе eErrIdxOutOfRange
     */
    static verr ExtendGlobalReps(
        RepCounter &globalreps,
        const RepCounter &localreps,
        const reidx_table &tbl,
        uint32_t srcoffset);

    /**
     * @brief Переносит локальные ключи и репы блока в глобальные базы.
     *
     * @details
     * Композитная операция стадии 2: сначала сливает локальную таблицу ключей
     * в глобальную и строит таблицу переиндексации local->global
     * (MergeLocalAndGlobalTables), затем дополняет глобальный список репов
     * локальными репами блока с ребазингом смещения и заменой индекса ключа
     * (ExtendGlobalReps).
     *
     * @param globalkeys глобальная база ключей (модифицируется: add / symcnt)
     * @param localkeys  локальная база ключей блока (только чтение)
     * @param globalreps глобальный список репов (модифицируется: append)
     * @param localreps  локальные репы блока (только чтение)
     * @param srcoffset  смещение блока в исходных данных части
     * @return vok при успехе, иначе eErrIdxOutOfRange
     */
    static verr TransferLocalGlobalKeysReps(
        KeysDB &globalkeys,
        const KeysDB &localkeys,
        RepCounter &globalreps,
        const RepCounter &localreps,
        uint32_t srcoffset);
};
