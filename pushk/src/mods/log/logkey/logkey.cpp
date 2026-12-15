#include "logkey.hpp"
#include "dbg/dbgclasses.hpp"
#include "dbg/globaldbg.hpp"

// -------------------------------------------------------------
//
// -------------------------------------------------------------
void LOGKey(uint8_t *ptr, uint8_t lvocab) {
    dbg.txt("[");
    dbg.mem(ptr, lvocab);
    dbg.txt("]");
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
void LOGKey(const sKey *pkey) {
    LOGKey((uint8_t *)pkey->keybin, pkey->symlen);
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
void LOGKeyRate(sRate *r) {
    DBG *pdbg = &dbglkeys;
    pdbg->i2txt("Bbef=%5d Baft=%5d ", r->bytesbefore, r->bytesafter);
    pdbg->ftxt("RATE=%6.2f\n", r->rate);
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
void LOGKey(uint16_t grps, const sKey &k, int idx, float rate) {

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

        plog->itxt(" %5d > ", idx);
        plog->itxt(" L%2d  ", k.symlen);
        plog->memlim(k.keybin, k.symlen, 8, 3);
        plog->itxt(" \t cnt=%3d", k.symcnt);
        plog->ftxt("  rate=%.2f", rate);
        plog->nl();
        plog->flush();
    }
}

/**
 * 
 */
void MULTILOGKey(const sKey &key) {
    dbg.mem(key.keybin, key.symlen);
    dbg.txtnl(" <--");

    dbgsrc.mem(key.keybin, key.symlen);
    dbgsrc.txtnl(" <--");

    dbgcut.mem(key.keybin, key.symlen);
    dbgcut.txtnl(" <--");
}
