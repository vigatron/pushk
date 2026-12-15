#pragma once

#include "pack81defs.hpp"
#include "ratings/pack81ratings.hpp"

//
class KeysDB {

  public:
    // -----------------------------------------------------------------------------------
    explicit KeysDB();

    sKey &operator[](int idx) { return arrkeys[idx]; }
    const sKey &operator[](int idx) const { return arrkeys[idx]; }
    const uint32_t size() const { return arrkeys.size(); }
    const uint16_t kfreq(int idx) const { return arrkeys[idx].symlen * arrkeys[idx].symcnt; }
    void clear() {
        arrkeys.clear();
        arrkeys.reserve(F1K * 2);
    }

    void add(const sKey &k) { arrkeys.push_back(k); }

    void add(
        const std::vector<uint8_t> &arrsrc,
        uint16_t offs,
        uint16_t len,
        uint16_t cntmatches) {
        sKey knew;
        memset(&knew, 0, sizeof(sKey));
        memcpy(knew.keybin, arrsrc.data() + offs, len);

        knew.offset = offs;
        knew.symlen = len;
        knew.symcnt = cntmatches;
        add(knew);
    }

    int FindIdx(const uint8_t *pkey, uint8_t lvocab) const;
    int FindBySortIdx(int sortidx);
    int FindMaxRate(int lvocab) const;

    // -----------------------------------------------------------------------------------

    const bool isMono(const sKey &k) const;
    const bool isMono(int idx) const;
    const bool isUpst(int idx, uint8_t *rdf, uint8_t *rdv) const;

    void CalcAllKeysResolution();
    void CalcAllKeysType();
    void SortByRate();
    void swapkeys(sKey &k1, sKey &k2);
    void movekey(sKey &dst, const sKey &src);
    int summ_of_single();
    void RemoveSingleKeys();

  private:
    std::vector<sKey> arrkeys;

    int FindIncremental(const uint8_t *pkey, uint8_t lvocab) const;
    int FindSingleKey();
    uint8_t calcKeyResolution(int idx);
    enKeyType calcKeyType(int idx);
};

// #define MAX_KEYS_CNT (32 * F1K)
// #define MAX_FINKEYS_CNT (1 * F1K)
// #define MAX_FINREPS_CNT (4 * F1K)


// #include "crc/pack81keypos.hpp"

// void reverse_keys_order() { }

// -----------------------------------------------------------------------------------
// void CopyKey (int idx, const uint8_t * ptr, uint8_t l) { memcpy( pkeys[idx].keybin, ptr, l); }

// -----------------------------------------------------------------------------------
// void CopyKeyFull (int idx, const uint8_t * ptr, uint8_t l, uint16_t cnt, uint16_t pos) {
// 	sKey * pkey = & pkeys[idx];
// 	pkey->symlen = l; pkey->symcnt = cnt; pkey->offset = pos;
// 	CopyKey(idx, ptr, l); }

// -----------------------------------------------------------------------------------
// void AddToCntField(int idx, int addcntval) { pkeys[idx].symcnt += addcntval; }

// -----------------------------------------------------------------------------------
// bool Add(const uint8_t *ptr, uint8_t lvocab, uint16_t cnt, uint16_t pos) {
// 	bool r = true;
// 	// dbg.i3txt("KeysDB::Add(@%d:L=%d) cnt=%d  ", pos, lvocab, cnt);
// 	// dbg.mem(ptr, lvocab);
// 	// dbg.nl();
// 	if(elmscnt < MAX_KEYS_CNT) { CopyKeyFull(elmscnt++, ptr, lvocab, cnt, pos); }
// 	else { dbg.txtnl("ERROR: KeysDB::Add() capacity reached!"); exit(100); r = false; }

// 	return r; }

// -----------------------------------------------------------------------------------
// Fix IT : Correct add element by struct copy
// -----------------------------------------------------------------------------------
// bool Add(sKey * pkey) {
// 	int curidx  = elmscnt;
// 	int sortidx = pkey->sortidx;
// 	bool r = Add(pkey->keybin, pkey->symlen, pkey->symcnt, pkey->offset );
// 	if( r ) { (pkeys + curidx)->sortidx = sortidx; }
// 	return r; }
