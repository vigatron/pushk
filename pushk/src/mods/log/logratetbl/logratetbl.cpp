#include "logratetbl.hpp"
#include "logkey.hpp"
#include "dbg/dbgclasses.hpp"
#include "dbg/globaldbg.hpp"

std::string_view strdbg_empty       = "empty";
std::string_view strdbg_candid_tbl  = "Candids table: ";

// -------------------------------------------------------------
// 
// -------------------------------------------------------------

void LOGRateTable(const KeysRatings & ratetbl ) {

    // Пустая таблица ?
    if(ratetbl.CandidLevel() == -1) {
        std::string str = strdbg_candid_tbl.data() + std::string(" ") + strdbg_empty.data();
        dbglkeys.txtnl(str);
        return;
    }

    dbglkeys.txtnl(strdbg_candid_tbl.data());

    for(int level = KeysRatings::MAX_SUPPORTED_DEPTH ; level > 0; level--) {
        float rate = ratetbl.LevelRate(level);
        if(rate>0) {
            const sKey & key = ratetbl.getkey(level);
            ::LOGKey(eLogGroup_lkeys, key, level, rate);
        }
    }

    // /* reps_can.dump(); */
    dbglkeys.itxt("Best level  #%d | ",  ratetbl.CandidLevel() );
    dbglkeys.ftxt("Best rate   #%.2f\n", ratetbl.CandidRate());
    dbglkeys.flush();

}

// void    LOGCandids (
//     int candid_nr,
//     float candid_bestrate,
//     const sRate * rate_can,
//     const sKey  * keys_can);

// void LOGCandids(
//     int candid_nr,
//     float candid_bestrate,
//     const sRate * rate_can,
//     const sKey  * keys_can ) { }

// LOGCandids(candid_nr, candid_bestrate, rate_can, keys_can);
