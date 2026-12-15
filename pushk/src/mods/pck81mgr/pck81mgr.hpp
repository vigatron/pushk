#pragma once

#include "pack81defs.hpp"

#include "pack81repsc.hpp"
#include "pack81keysdb.hpp"

#include "pack81huff.hpp"
#include "pack81rangeslist.hpp"
#include "pack81ratings.hpp"
#include "vhtimerstamp.hpp"

#include "vhmetablock_cache.hpp"

#include "sldwnd.hpp"

#include "dbgclasses.hpp"
#include "dbg/globaldbg.hpp"

#include "vhplatform.hpp"
#include "vhlibbitptr.hpp"
#include "container/container.hpp"

#include "runtimestatus.hpp"

// -----------------------------------------------------------------------------
// VHPCK81Mgr : фасад-оркестратор паковки.
//
// Реализация разделена на подмодули (.cpp по стадиям):
//   pck81mgr.cpp              - конструктор / сброс состояния
//   pck81mgr_globalkeys.cpp   - сбор глобальной базы ключей и remap индексов
//   pck81mgr_midscan.cpp      - многослойное сканирование блока
//                               (перенос локальных ключей/репов в глобальные
//                               выполняет VHLidxGidx::TransferLocalGlobalKeysReps)
//   pck81mgr_container.cpp    - контейнер одиночных символов (len == 1)
//   pck81mgr_localpack.cpp    - паковка блоков локальными средствами (Huffman)
//
// Документация: ai/rules/classes/VHPCK81Mgr.md
// -----------------------------------------------------------------------------

class VHPCK81Mgr {

  public:
    //
    enum enErrPck81 {
        eErrKeys = 1,
        eErrHuff,
        eErrPart1Scan,       // зарезервирован, не используется
        eErrPart2Pack,       // зарезервирован, не используется
        eErrLocGlbTransfer
    };

    //
    explicit VHPCK81Mgr();

    /**
     * @brief Сбрасывает локальные (после-блочные) коллекции ключей и репов.
     */
    void Reset();

    /**
     * @brief Доступ к глобальной базе ключей (только для чтения).
     * @return константная ссылка на глобальную KeysDB
     */
    const KeysDB &GetGlobalKeys() const { return keys_glb; }

    // ---------------------------------------------------------------
    // Стадия 1 : Сбор глобальных ключей
    // ---------------------------------------------------------------

    /**
     * @brief Стадия 1: собирает глобальные ключи и репы по всем блокам части.
     * @details Проходит по блокам scsize: для каждого блока вызывает
     *          MultilayerScanMidBlock() и переносит локальные ключи/репы в
     *          keys_glb / reps_glb через VHLidxGidx::TransferLocalGlobalKeysReps().
     *          По завершении рассчитывает resolution и type для всех ключей.
     * @param pck     структура паковки части
     * @param iparams входные параметры
     * @return vok при успехе, иначе код ошибки
     */
    verr CollectGlobalKeys(
        sPck *pck,
        const std::string & cachefolder,
        sInParams & iparams);

    // ---------------------------------------------------------------
    // Стадия 2 : Контейнер одиночных символов
    // ---------------------------------------------------------------

    /**
     * @brief Разрешает/запрещает использование контейнера одиночных символов.
     * @param flag_value true - контейнер разрешен
     */
    void SetContainerEnableFlag(bool flag_value);

    /**
     * @brief Стадия 2: подготовка контейнера (если разрешен и не активен).
     * @param spck    не используется
     * @param iparams не используется
     */
    void ProcessContainerRelated(sPck *spck, sInParams & iparams);

    // ---------------------------------------------------------------
    // Стадия 3 : Паковка блоков глобальными ключами (Huffman)
    // ---------------------------------------------------------------

    /**
     * @brief Стадия 3: паковка блоков части глобальными ключами.
     * @details Если контейнер активен - вызывает ContainerGroupByCountRepsSyms();
     *          при текущей заглушке это приводит к ошибке 102 (группировка
     *          не реализована). Проходит по блокам bsize, собирает локальные
     *          RepCounter и вызывает Pack81Huff::PackHuffm() для каждого блока.
     * @param pck     структура паковки части
     * @param iparams входные параметры
     * @param bitptr  выходной битовый поток
     * @return vok при успехе, иначе код ошибки
     */
    verr PackLocalUsingGKeys(
        sPck *pck,
        const std::string & logfolder,
        sInParams & iparams,
        VHBitPtr &bitptr);

  private:

    //
    SlidingWindow sldwnd;

    // -------------------------------------------
    // Runtime iteration local objects
    // -------------------------------------------

    // Список точек повторов ключей лучшего варианта
    RepCounter reps_can;

    //
    RepCounter reps_lev;

    // Cache L1 related
    BlockMetaCache cachel1;

    // Candids : All layers best choice
    KeysRatings keys_rate_table;

    // ------------------------------------------------------
    // MidBlock : keys list after all depths scan
    // ------------------------------------------------------
    KeysDB keys_fin;

    //
    RepCounter reps_fin;

    // All keys, Global DB
    KeysDB keys_glb;

    //
    RepCounter reps_glb;

    //
    RuntimeStatus gRntStatus;

    // Huffman packer
    Pack81Huff pck81;

    // -------------------------------------------------------------
    // Стадия 1 : Global keys (pck81mgr_globalkeys.cpp)
    // -------------------------------------------------------------

    /**
     * @brief Сортирует глобальную базу ключей по рейтингу.
     */
    void SortGKeys() { keys_glb.SortByRate(); }

    /**
     * @brief Собирает последовательность одиночных символов (len == 1).
     * @return вектор байтов одиночных символов (в порядке reps_glb)
     */
    std::vector<uint8_t> CollectSingleSyms();

    /**
     * @brief Добавляет в глобальную базу ключ одиночного символа-счетчика.
     */
    void AddSingleSym();

    /**
     * @brief Отвязывает репы одиночных символов: их keyidx -> 0xFFFF.
     */
    void RepsDetachAllSingle();

    /**
     * @brief Возвращает отвязанным репам новый индекс (ключ-счетчик).
     * @param newidx индекс ключа-счетчика в keys_glb
     */
    void RepsMarkDetachedSingles(int newidx);

    /**
     * @brief Переназначает keyidx репов по sortidx после сортировки.
     * @return true при успехе, false если индекс не найден
     */
    bool RepsRemapKeysAfterSort();

    // -------------------------------------------------------------
    // Стадия 2 : Midblock scan (pck81mgr_midscan.cpp)
    // -------------------------------------------------------------

    /**
     * @brief Многослойное сканирование одного блока (поиск локальных ключей).
     * @details Сбрасывает локальные коллекции блока (Reset()), готовит/загружает
     *          CRC-L1 кэш метаблока и вызывает FindAllKeysInMidBlock().
     * @param pck         структура паковки блока
     * @param cachefolder каталог кэша метаблока (создается при отсутствии)
     * @param params      входные параметры
     * @return vok при успехе, иначе код ошибки
     */
    verr MultilayerScanMidBlock(
        const std::vector<uint8_t> & arrsrc,
        const std::string & cachefolder,
        sInParams & params);

    /**
     * @brief Итеративный поиск и вырезание ключей в блоке.
     * @param arrsrc  исходный блок данных
     * @param iparams входные параметры (в т.ч. dbg.stopAtIteration)
     * @return vok при успехе, иначе код ошибки
     */
    verr FindAllKeysInMidBlock(const std::vector<uint8_t> & arrsrc, sInParams & iparams);

    /**
     * @brief Сканирует блок на всех уровнях глубины и выбирает лучший ключ.
     * @param arrsrc          не используется (источник уже задан в sldwnd)
     * @param flagdbg_cadidcnt true - логировать количество кандидатов по уровням
     * @param iparams          входные параметры (флаги отладки для sldwnd)
     * @return true если кандидат-ключ найден
     */
    bool ScanAllKeysAllLevels(
        const std::vector<uint8_t> &arrsrc,
        uint8_t llmax,
        bool flagdbg_cadidcnt,
        const sInParams &iparams);

    // -------------------------------------------------------------
    // Стадия 2 : Container related (pck81mgr_container.cpp)
    // -------------------------------------------------------------

    //
    Container container;

    /**
     * @brief Готовит контейнер одиночных символов и remap репов.
     * @details Вызывается только при разрешенном и неактивном контейнере
     *          (см. ProcessContainerRelated()).
     */
    void PrepareContainer();

    /**
     * @brief Пересчитывает статистику одиночных символов для текущего блока.
     * @details Требует счетчиков контейнера (arrrcnt), которые сейчас
     *          не формируются: PrepareContainer() не вызывает setlen()/savelen().
     * @param pck    структура паковки блока
     * @param repidx стартовый индекс репа блока в reps_glb
     * @return всегда vok (функция ошибок не возвращает)
     */
    verr ContainerRecalcSymsCount(sPck *pck, int repidx);

    /**
     * @brief Собирает серии повторов одиночных символов (заглушка).
     * @details Не реализовано; в текущем коде не вызывается.
     * @return всегда 104 (unimplemented)
     */
    verr ContainerUniteCollectDubs();

    /**
     * @brief Группирует репы одиночных символов по счетчикам (заглушка).
     * @details Не реализовано.
     * @return всегда 105 (unimplemented)
     */
    verr ContainerGroupByCountRepsSyms();
};
