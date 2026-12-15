#include "logkeyslist.hpp"
#include "dbg/dbgclasses.hpp"
#include "dbg/globaldbg.hpp"

#include "logkey.hpp"

// -------------------------------------------------------------
//
// -------------------------------------------------------------
void LOGKeysDumpIndex(
    DBG *pdbg,
    const KeysDB &keyslist,
    int idx,
    bool stat,
    bool sortidx) {

    char strtt[] = "sm*U";
    const sKey &k = keyslist[idx];
    const uint8_t *keybin = k.keybin;
    uint8_t keyll = k.symlen;
    uint16_t cnt = k.symcnt;
    uint8_t keyr = k.maxreso;
    uint8_t keyt = k.keytype;

    pdbg->itxt("SEQ #%.3d  ", idx);
    if (sortidx)
        pdbg->itxt("SIDX #%.3d  ", k.sortidx);
    pdbg->i3txt(" L=%-2d R=%d T=[%c]      ", keyll, keyr, strtt[keyt & 3]);
    pdbg->memlim(keybin, keyll, 12, 5);
    pdbg->itxt("  CNT=%5d ", cnt);

    if (stat) {
        sRate rate;
        KeysRatings::CalcRate(k, &rate);
        pdbg->txt(" | STAT | ");
        LOGKeyRate(&rate);
    }

    pdbg->nl();
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
void LOGKeysList(uint16_t grps, const KeysDB &keyslist, bool stat, bool sortidx) {

    while (grps) {

        DBG *plog;

        if (!grps)
            break;
        else if (grps & eLogGroup_Def) {
            grps &= ~eLogGroup_Def;
            plog = &dbg;
        } else if (grps & eLogGroup_gkeys) {
            grps &= ~eLogGroup_gkeys;
            plog = &dbggkeys;
        } else if (grps & eLogGroup_lkeys) {
            grps &= ~eLogGroup_lkeys;
            plog = &dbglkeys;
        } else if (grps & eLogGroup_huff) {
            grps &= ~eLogGroup_huff;
            plog = &dbghuff;
        } else {
            dbg.I1("DBG Unhandled PFX %X\n", grps);
            grps = eLogGroup_Def;
        }

        plog->nl();
        for (int i = 0; i < keyslist.size(); i++) {
            LOGKeysDumpIndex(plog, keyslist, i, stat, sortidx);
        }
        plog->nl();
        plog->flush();
    }
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
// void LOGKeysMaxFreqs(const KeysDB & keyslist) {
//     dbg.txtnl("Max freq keys dump");
//     for (uint8_t lvocab = MAX_KEY_DEPTH; lvocab > 0; lvocab--) {
//         int maxidx = keyslist.FindMaxRate(lvocab);
//         if( maxidx != -1) LOGKeysDumpIndex(&dbg, keyslist, maxidx, true);
//     }
// }

// void LOGKeysDumpIndex(
//     DBG * pdbg,
//     const KeysDB & keyslist,
//     int idx,
//     bool stat=false,
//     bool sortidx = false);
