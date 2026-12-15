#include "pck81mgr.hpp"

#include "lidxgidx/lidxgidx.hpp"

#include "log/logkeyslist/logkeyslist.hpp"
#include "log/logreps/logrepsarray.hpp"

// ============================================================================
// Стадия 1 : Сбор глобальных ключей
// ============================================================================

/**
 * @brief Стадия 1: собирает глобальные ключи и репы по всем блокам части.
 *
 * @details
 * Проходит по блокам scsize: для каждого блока вызывает MultilayerScanMidBlock()
 * и переносит локальные ключи/репы в глобальные базы через
 * VHLidxGidx::TransferLocalGlobalKeysReps(). По завершении рассчитывает
 * resolution и type для всех ключей и пишет в лог итоговый список.
 *
 * @param pck     структура паковки части
 * @param iparams входные параметры (размер блока сканирования и др.)
 * @return vok при успехе; 1 - ошибка сканирования блока;
 *         eErrLocGlbTransfer - ошибка переноса local->global
 */
verr VHPCK81Mgr::CollectGlobalKeys(
    sPck *pck,
    const std::string & cachefolder,
    sInParams & iparams) {

    // Step #1
    //  Find Global keys
    pck->rnt_offs = 0;

    // Starting from first block
    gRntStatus.ResetBlockNumber();

    //
    while (pck->rnt_offs < pck->orig_size) {

        // Prepare source data block
        int bleft = pck->orig_size - pck->rnt_offs;
        int ssize = iparams.scsize;

        pck->rnt_src = pck->orig_src + pck->rnt_offs;
        pck->rnt_size = (ssize > bleft) ? bleft : ssize;

        // 
        std::vector<uint8_t> arrsrc(pck->rnt_src, pck->rnt_src + pck->rnt_size);

        if (vok != MultilayerScanMidBlock(arrsrc, cachefolder, iparams))
            return verror(1);

        // Local IDX to Global IDX Remap
        if (vok != VHLidxGidx::TransferLocalGlobalKeysReps(keys_glb, keys_fin, reps_glb, reps_fin, pck->rnt_offs)) {
            dbg.txtnl("Transfer local to global error");
            return verror(eErrLocGlbTransfer);
        }

        pck->rnt_offs += pck->rnt_size;
        gRntStatus.IncBlockNumber();
    }

    dbgrps.nl();
    dbgrps.txtnl("Global sReps List :");
    LOGRepsArray(reps_glb, "reps_glb :");

    keys_glb.CalcAllKeysResolution();
    keys_glb.CalcAllKeysType();

    dbghuff.itxt("\n >>> Global DB Keys List <<< Total : %d keys\n", keys_glb.size());
    LOGKeysList(eLogGroup_huff, keys_glb, true);

    dbggkeys.itxt("\n >>> Global DB Keys List <<< Total : %d keys\n", keys_glb.size());
    LOGKeysList(eLogGroup_gkeys, keys_glb, true);

    return vok;
}

// -------------------------------------------------------------
// Single syms ( len == 1 )
// -------------------------------------------------------------

/**
 * @brief Собирает последовательность одиночных символов (len == 1).
 *
 * @details
 * Проходит по глобальным репам и для ключей длиной в один байт
 * собирает их байтовые значения.
 *
 * @note Вызывать до RepsDetachAllSingle(): проверки keyidx нет,
 *       при 0xFFFF возможно чтение за границей keys_glb.
 *
 * @return вектор байтов одиночных символов (в порядке reps_glb)
 */
std::vector<uint8_t> VHPCK81Mgr::CollectSingleSyms() {

    std::vector<uint8_t> r;
    for (int i = 0; i < reps_glb.size(); i++) {
        const RepPoint &prc = reps_glb[i];
        const sKey &k = keys_glb[prc.keyidx];
        if (k.symlen == 1) {
            r.push_back(*k.keybin);
        }
    }
    return r;
}

/**
 * @brief Добавляет в глобальную базу ключ одиночного символа-счетчика.
 *
 * @details
 * Ключ добавляется в конец базы; его sortidx назначается по текущему
 * размеру базы, symlen == 1. Используется как ключ-счетчик контейнера.
 */
void VHPCK81Mgr::AddSingleSym() {

    sKey newkey;
    memset(&newkey, 0, sizeof(sKey));
    newkey.symlen = 1;
    newkey.sortidx = keys_glb.size();    // !
    keys_glb.add(newkey);
}

/**
 * @brief Отвязывает репы одиночных символов: их keyidx -> 0xFFFF.
 *
 * @details
 * Собирает список позиций репов, ссылающихся на ключи длиной 1 байт,
 * и заменяет их keyidx на sentinel 0xFFFF (для последующего remap).
 */
void VHPCK81Mgr::RepsDetachAllSingle() {

    std::vector<int> arr;
    for (int i = 0; i < reps_glb.size(); i++) {
        int kidx = reps_glb[i].keyidx;
        if (keys_glb[kidx].symlen == 1) {
            arr.push_back(i);
            reps_glb.changeKeyIdx(i, 0xFFFF);
        }
    }

    dbggkeys.arru16("Detached keys :", arr);
    LOGRepsArray(reps_glb, "Container : detached single reps");
}

/**
 * @brief Возвращает отвязанным репам новый индекс (ключ-счетчик).
 * @param newidx индекс ключа-счетчика в keys_glb
 */
void VHPCK81Mgr::RepsMarkDetachedSingles(int newidx) {

    for (int i = 0; i < reps_glb.size(); i++) {
        if (reps_glb[i].keyidx == 0xFFFF)
            reps_glb.changeKeyIdx(i, newidx);
    }
}

// -------------------------------------------------------------
// Except detached ( 0xFFFF)
// -------------------------------------------------------------

/**
 * @brief Переназначает keyidx репов по sortidx после сортировки базы.
 *
 * @details
 * Для каждого репа, не помеченного sentinel 0xFFFF, находит новый индекс
 * ключа по его sortidx (FindBySortIdx). Репы с 0xFFFF не трогаются.
 *
 * @note При false часть репов уже переназначена (выход на первом
 *       ненайденном sortidx).
 *
 * @return true при успехе, false если индекс ключа не найден
 */
bool VHPCK81Mgr::RepsRemapKeysAfterSort() {

    for (int i = 0; i < reps_glb.size(); i++) {
        int oldidx = reps_glb[i].keyidx;
        if (oldidx != 0xFFFF) {
            int newidx = keys_glb.FindBySortIdx(oldidx);
            if (newidx == -1)
                return false;
            reps_glb.changeKeyIdx(i, newidx);
        }
    }

    return true;
}
