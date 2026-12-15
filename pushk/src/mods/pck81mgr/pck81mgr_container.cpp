#include "pck81mgr.hpp"

#include "log/logkeyslist/logkeyslist.hpp"
#include "log/logreps/logrepsarray.hpp"

// ============================================================================
// Стадия 2 : Контейнер одиночных символов (len == 1)
// ============================================================================

/**
 * @brief Готовит контейнер одиночных символов и remap репов.
 *
 * @details
 * Сборка контейнера: одиночные символы переносятся в контейнер, репы на них
 * отвязываются (keyidx = 0xFFFF), одиночные ключи удаляются из базы,
 * база сортируется, репы переназначаются по sortidx (результат
 * RepsRemapKeysAfterSort() не проверяется), затем в конец базы добавляется
 * ключ-счетчик и отвязанные репы привязываются к нему.
 *
 * @note Вызывается только при разрешенном и неактивном контейнере
 *       (см. ProcessContainerRelated()).
 */
void VHPCK81Mgr::PrepareContainer() {

    container.activate();

    // Single syms container
    std::vector<uint8_t> arr = CollectSingleSyms();
    container.setarr(arr);
    container.savebin();

    //
    RepsDetachAllSingle();

    dbggkeys.itxt("SYMS ( LEN=1 ) Count total : %d keys\n", keys_glb.summ_of_single());
    keys_glb.RemoveSingleKeys();

    SortGKeys();
    dbggkeys.itxt("\n Sorted global DB Keys List , Total %d keys :\n", keys_glb.size());
    LOGKeysList(eLogGroup_gkeys, keys_glb, true, true);

    RepsRemapKeysAfterSort();
    LOGRepsArray(reps_glb, "Container, after sort all reps :");

    AddSingleSym();
    LOGKeysList(eLogGroup_gkeys, keys_glb, true, true);

    int new_single_idx = keys_glb.size() - 1;
    RepsMarkDetachedSingles(new_single_idx);
    LOGRepsArray(reps_glb, "Container, remapped single reps :");
}

/**
 * @brief Пересчитывает статистику одиночных символов для текущего блока.
 *
 * @details
 * Проходит репы блока (от repidx), для одиночных символов накапливает
 * количество вхождений и суммарную длину (из счетчиков контейнера),
 * затем обновляет symcnt последнего ключа базы (ключ-счетчик).
 *
 * @note Счетчики контейнера (arrrcnt) сейчас не заполняются:
 *       PrepareContainer() не вызывает setlen()/savelen().
 *
 * @param pck    структура паковки блока
 * @param repidx стартовый индекс репа блока в reps_glb
 * @return всегда vok (функция ошибок не возвращает)
 */
verr VHPCK81Mgr::ContainerRecalcSymsCount(sPck *pck, int repidx) {

    int offs = pck->rnt_offs;
    int offs_blke = offs + pck->rnt_size;

    // Save len position
    int cntpos = container.getcntpos();
    int ncnt = 0;    // Calls count
    int scnt = 0;    // Summ

    while (offs < offs_blke) {
        const RepPoint &rep = reps_glb[repidx++];
        const sKey &k = keys_glb[rep.keyidx];
        bool issym = k.symlen == 1;

        if (issym) {
            int tmp = container.getcntval();
            ncnt++;
            scnt += tmp;
            offs += tmp;
        } else {
            offs += k.symlen;
        }
    }

    // restore len position
    container.setcntpos(cntpos);

    // Update syms summ node
    int lastidx = keys_glb.size() - 1;
    keys_glb[lastidx].symcnt = scnt;
    dbggkeys.I3("Container : Single syms calls=%d summ=%d lastidx = %d", ncnt, scnt, lastidx);

    return vok;
}

// -------------------------------------------------------------
// Container Related : Collect areas of repeated syms ( len == 1)
// TODO: реализация (алгоритм - ai/rules/classes/VHPCK81Mgr.md)
// -------------------------------------------------------------

/**
 * @brief Собирает серии повторов одиночных символов (заглушка).
 *
 * @details
 * Не реализовано; в текущем коде не вызывается. Планируемый алгоритм сбора
 * серий (сегменты одиночных символов, счетчик серий ограничен 255) описан
 * в ai/rules/classes/VHPCK81Mgr.md.
 *
 * @return всегда 104 (unimplemented)
 */
verr VHPCK81Mgr::ContainerUniteCollectDubs() {
    return verrmsg(104, "ContainerUniteCollectDubs() unimplemented");
}

/**
 * @brief Группирует репы одиночных символов по счетчикам (заглушка).
 *
 * @details
 * Не реализовано; объединение серий в репы-счетчики контейнера описано
 * в ai/rules/classes/VHPCK81Mgr.md.
 *
 * @return всегда 105 (unimplemented)
 */
verr VHPCK81Mgr::ContainerGroupByCountRepsSyms() {
    return verrmsg(105, "ContainerGroupByCountRepsSyms() unimplemented");
}

// -------------------------------------------------------------

/**
 * @brief Разрешает/запрещает использование контейнера одиночных символов.
 * @param flag_value true - контейнер разрешен
 */
void VHPCK81Mgr::SetContainerEnableFlag(bool flag_value) {
    container.setAvailFlag(flag_value);
}

/**
 * @brief Стадия 2: подготовка контейнера (если разрешен и не активен).
 * @param spck    не используется
 * @param iparams не используется
 */
void VHPCK81Mgr::ProcessContainerRelated(sPck *spck, sInParams & iparams) {

    if (container.allowed()) {
        if (!container.inuse()) {
            PrepareContainer();
        }
    }
}
