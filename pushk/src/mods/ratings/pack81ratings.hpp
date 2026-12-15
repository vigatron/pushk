#pragma once

#include "pack81defs.hpp"
#include "pack81rangeslist.hpp"
#include "reps/pack81repsc.hpp"
#include "vhplatform.hpp"

#include <array>

struct sRate {
    uint32_t bitsbefore;
    uint32_t bitsafter;
    uint16_t bytesbefore;
    uint16_t bytesafter;
    float rate;
};

void EXCP_SKEYS(uint8_t code);

//
class KeysRatings {

  public:
    //
    explicit KeysRatings();

    //
    void ResetAllLevels();

    //
    void resetlevel(int level);

    //
    void ProcessKey(const sKey &key, int level);

    //
    const RepCounter &getrepsarr() const;

    //
    bool isCandidValid() const;

    //
    int CandidLevel() const;

    //
    float CandidRate() const;

    //
    float LevelRate(int idx) const;

    //
    const sKey &getbest() const;

    //
    const sKey &getkey(int idx) const;

    //
    const sRate &getrate(int idx) const;

    //
    bool BetterRatioFactor(const sRate &srate) const;

    //
    void SetBest(const sRate &srate, const sKey &skey, const RepCounter &reps);

    // -----------------------------------------------------------------------------------
    // 6 is reso(64)
    // -----------------------------------------------------------------------------------
    
    //
    static int CalcMetaBits_Sing(const sKey &skey);

    //
    static int CalcMetaBits_Mono(const sKey &skey);

    //
    static int CalcMetaBits_Multi(const sKey &skey);

    // startval, stepbyte
    static int CalcMetaBits_Upst(const sKey &skey);

    //
    static int CalcMetaBits(const sKey &skey);

    //
    static void CalcRate(const sKey &skey, sRate *r);

    //
    static constexpr int MAX_SUPPORTED_DEPTH = 256;

  private:

    // Список ключей уровней [MAX_SUPPORTED_DEPTH]
    std::array<sKey, MAX_SUPPORTED_DEPTH + 1> arrkeys;

    // Рейтинг ключей
    std::array<sRate, MAX_SUPPORTED_DEPTH + 1> arrrates;

    //
    int candid_nr;

    //
    float candid_bestrate;

    //
    RepCounter reps_best;
};
