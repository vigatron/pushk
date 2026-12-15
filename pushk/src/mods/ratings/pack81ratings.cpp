#include "pack81ratings.hpp"
#include "sldwnd.hpp"

void EXCP_SKEYS(uint8_t errcode) {
    verrmsg(errcode, "!!! SKeys Exception #%d\n");
    std::exit(1);
}


/**
 * 
 */
KeysRatings::KeysRatings() {
    ResetAllLevels();
}

/**
 * 
 */
void KeysRatings::ResetAllLevels() {
    candid_nr = -1;
    candid_bestrate = 0.0f;
    for (int i = 0; i < MAX_SUPPORTED_DEPTH; i++) {
        arrrates[i].rate = 0;
    }
}

/**
 * 
 */
void KeysRatings::ProcessKey(const sKey &key, int level) {

    // Copy key content
    uint8_t *pdest = (uint8_t *)&arrkeys[level];
    memcpy(pdest, &key, sizeof(sKey));

    KeysRatings::CalcRate(key, &arrrates[level]);
}

/**
 * 
 */
const RepCounter &KeysRatings::getrepsarr() const {
    return reps_best;
}

/**
 * 
 */
bool KeysRatings::isCandidValid() const {
    return candid_nr != -1;
}

/**
 * 
 */
int KeysRatings::CandidLevel() const {
    return candid_nr;
}

/**
 * 
 */
float KeysRatings::CandidRate() const {
    return candid_bestrate;
}

/**
 * 
 */
float KeysRatings::LevelRate(int idx) const {
    return arrrates[idx].rate;
}

// TODO: Fix ?
/**
 * 
 */
void KeysRatings::resetlevel(int level) {
    // memset(&reps_best[level], 0, sizeof(sRate));
}

/**
 * 
 */
bool KeysRatings::BetterRatioFactor(const sRate &srate) const {
    return srate.rate > candid_bestrate;
}

/**
 * 
 */
const sKey &KeysRatings::getbest() const {
    return getkey(candid_nr);
}

/**
 * 
 */
const sKey &KeysRatings::getkey(int idx) const {
    return arrkeys[idx];
}

/**
 * 
 */
const sRate &KeysRatings::getrate(int idx) const {
    return arrrates[idx];
}

// Принимаем за основной на данном этапе
void KeysRatings::SetBest(
    const sRate &srate,
    const sKey &skey,
    const RepCounter &reps) {

    candid_nr = skey.symlen;
    candid_bestrate = srate.rate;
    reps_best = reps;
}

/**
 * 
 */
int KeysRatings::CalcMetaBits_Sing(const sKey &skey) {
    return 8;
}

/**
 * 
 */
int KeysRatings::CalcMetaBits_Mono(const sKey &skey) {
    return 6 + 8;
}

/**
 * 
 */
int KeysRatings::CalcMetaBits_Multi(const sKey &skey) {
    return 6 + 3 + skey.maxreso * skey.symlen;
}

/**
 * 
 */
int KeysRatings::CalcMetaBits_Upst(const sKey &skey) {
    return 6 + 8 + 8;
}

/**
 * 
 */
int KeysRatings::CalcMetaBits(const sKey &skey) {
    int r = 2;    // K-Type
    switch (skey.keytype) {
    case eKeyTypeSingle:
        r += CalcMetaBits_Sing(skey);
        break;
    case eKeyTypeMono:
        r += CalcMetaBits_Mono(skey);
        break;
    case eKeyTypeMulti:
        r += CalcMetaBits_Multi(skey);
        break;
    case eKeyTypeUp:
        r += CalcMetaBits_Upst(skey);
        break;
    default: {
        EXCP_SKEYS(1);
    } break;
    }
    return r;
}

/**
 * 
 */
void KeysRatings::CalcRate(const sKey &skey, sRate *r) {
    int metabits = CalcMetaBits(skey);
    r->bitsbefore = skey.symcnt * skey.symlen * 8;
    r->bitsafter = metabits + skey.symcnt;
    r->bytesbefore = VHBits::RoundBytes(r->bitsbefore);
    r->bytesafter = VHBits::RoundBytes(r->bitsafter);
    r->rate = ((float)r->bitsbefore) / r->bitsafter;
}

// const uint32_t      RepsCount   ()          const   { return reps_can.size();       }
// const uint16_t      koffset     (int idx)   const   { return reps_can[idx].offs;    }
