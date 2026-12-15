#include "pack81keysdb.hpp"
#include "pack81ratings.hpp"

#include "dbg/globaldbg.hpp"


#define MEM_OPS_SOFT 0

// /**
//  * 
//  */
// const uint8_t vhmemcompare(uint8_t *p1, uint8_t *p2, uint8_t cnt) {
//     while (cnt--) {
//         if (*(p1++) != *(p2++))
//             return 1;
//     }
//     return 0;
// }


#if MEM_OPS_SOFT == 1
extern const uint8_t vhmemcompare(uint8_t *p1, uint8_t *p2, uint8_t cnt);
#define vhmemcomp(S1, S2, L) vhmemcompare((uint8_t *)(S1), (uint8_t *)(S2), (L))
#else
#define vhmemcomp(S1, S2, L) memcmp((S1), (S2), (L))
#endif



KeysDB::KeysDB() {}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
int KeysDB::FindIdx(const uint8_t *pkey, uint8_t lvocab) const {
    return FindIncremental(pkey, lvocab);
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
int KeysDB::FindBySortIdx(int sortidx) {
    int r = -1;
    for (int i = 0; i < arrkeys.size(); i++)
        if (arrkeys[i].sortidx == sortidx)
            return i;
    return r;
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
int KeysDB::FindMaxRate(int lvocab) const {
    sRate rate;
    float rrate = 0;
    int ridx = -1;
    for (int i = 0; i < size(); i++) {
        bool validcase = (lvocab == -1) ? true : (arrkeys[i].symlen == lvocab);
        if (validcase) {
            const sKey &k = arrkeys[i];
            KeysRatings::CalcRate(k, &rate);
            if (rate.rate > rrate) {
                rrate = rate.rate;
                ridx = i;
            }
        }
    }
    if ((ridx == -1) && (lvocab == -1))
        dbg.txtnl("Failed FindMaxRate() == -1, failed");
    return ridx;
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
const bool KeysDB::isMono(int idx) const {
    return isMono(arrkeys[idx]);
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
const bool KeysDB::isMono(const sKey &k) const {
    bool r = true;
    uint8_t *ptr = (uint8_t *)k.keybin;
    for (int i = 1; i < k.symlen; i++) {
        if (ptr[i] != ptr[i - 1]) {
            r = false;
            i = k.symlen;
        }
    }
    return r;
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
const bool KeysDB::isUpst(int idx, uint8_t *rdf, uint8_t *rdv) const {
    const sKey &k = arrkeys[idx];
    if (k.symlen < 4)
        return false;
    int dd = -1;
    const uint8_t *pbin = k.keybin;
    for (int i = 1; i < k.symlen; i++) {
        int dv = pbin[i] - pbin[i - 1];
        if (dd == -1) {
            dd = dv;
        } else {
            if (dv != dd)
                return false;
        }
    }
    *rdf = pbin[0];
    *rdv = dd;
    return true;
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
void KeysDB::CalcAllKeysResolution() {
    for (int i = 0; i < size(); i++) {
        arrkeys[i].keytype = '?';
        arrkeys[i].maxreso = calcKeyResolution(i);
    }
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
void KeysDB::CalcAllKeysType() {
    for (int i = 0; i < size(); i++) {
        arrkeys[i].keytype = calcKeyType(i);
    }
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
void KeysDB::SortByRate() {

    sRate srate;

    // Enumerate & rate cals
    for (int i = 0; i < size(); i++) {
        sKey &k = arrkeys[i];
        k.sortidx = i;
        KeysRatings::CalcRate(k, &srate);
        k.tmprate = srate.rate;
    }

    // Sort by rate
    bool sort_active = true;
    while (sort_active) {
        sort_active = false;
        for (int i = 1; i < size(); i++) {
            sKey &k1 = arrkeys[i - 1];
            sKey &k2 = arrkeys[i];
            if (k1.tmprate < k2.tmprate) {
                sort_active = true;
                swapkeys(k1, k2);
            }
        }
    }
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
void KeysDB::swapkeys(sKey &k1, sKey &k2) {
    sKey tmpkey;
    size_t sz = sizeof(sKey);
    memcpy(&tmpkey, &k1, sz);
    memcpy(&k1, &k2, sz);
    memcpy(&k2, &tmpkey, sz);
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
void KeysDB::movekey(sKey &dst, const sKey &src) {
    memcpy(&dst, &src, sizeof(sKey));
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
int KeysDB::summ_of_single() {
    int r = 0;
    for (int i = 0; i < size(); i++) {
        if (arrkeys[i].symlen == 1)
            r += arrkeys[i].symcnt;
    }
    return r;
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
void KeysDB::RemoveSingleKeys() {
    bool flagloop = true;
    dbggkeys.txtnl("Removing single keys (L=1)");
    while (flagloop) {
        int idx = FindSingleKey();
        if (idx == -1) {
            flagloop = false;
        } else {
            arrkeys.erase(arrkeys.begin() + idx);
        }
    }
}

// -------------------------------------------------------------
// Find key by direct scan ( for(i ... ))
// -------------------------------------------------------------
int KeysDB::FindIncremental(const uint8_t *pkey, uint8_t lvocab) const {
    for (int i = 0; i < size(); i++) {
        if (lvocab == arrkeys[i].symlen)
            if (!vhmemcomp(arrkeys[i].keybin, pkey, lvocab))
                return i;
    }
    return -1;
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
int KeysDB::FindSingleKey() {
    int r = -1;
    for (int i = 0; i < size(); i++)
        if (arrkeys[i].symlen == 1)
            return i;
    return r;
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
uint8_t KeysDB::calcKeyResolution(int idx) {
    const sKey &k = arrkeys[idx];
    return VHBits::MemBlockMaxReso(k.keybin, k.symlen);
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
enKeyType KeysDB::calcKeyType(int idx) {
    sKey &k = arrkeys[idx];
    if (k.symlen == 1)
        return eKeyTypeSingle;
    if (isMono(idx))
        return eKeyTypeMono;
    uint8_t *pf = &k.upsfrom;
    uint8_t *ps = &k.upsstep;
    if (isUpst(idx, pf, ps))
        return eKeyTypeUp;
    return eKeyTypeMulti;
}
