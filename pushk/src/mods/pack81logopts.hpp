#pragma once

#include <stdint.h>

struct sLogOpts {
    uint8_t     ena;
    int         stopAtIteration;
    bool        dmpmem;
    bool        dmpreps;

    //
    
    // Поиск ключей
    int         dbgScanKeysAllDepths_bpkAtIteration;
    bool        dbgScanKeysAllDepths_dmpiteration;      // ! Показывать уровень
    bool        dbgScanKeysAllDepths_bm_newkey;         // ! (us) Замер обнаружения ключа
    bool        dbgScanKeysAllDepths_bm_calccount;      // ! (us) Замер подсчета совпадений

    bool        dbgScanAllKeysAllLevels_KeysCountCandid;

    bool        dmpSeqKeys;
};

