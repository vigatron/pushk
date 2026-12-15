#include "dbgclasses.hpp"

#include "globaldbg.hpp"

//
void LOGinit() {

}

//
void DBGChunk(const VHRange & chk, DBG * pdbg) {
    pdbg->i3txt( "[pos=%5d len=%5d : epos=%5d]",
        chk.pos(), chk.w(), chk.end());
}

//
void DBGChunksDump  (const VHRangesList & chunks) {
    DBG * pdbg = & dbgcut;
    for(int i=0; i < chunks.size() ; i++) {
        pdbg->itxt(" %2d>",i);
        DBGChunk(chunks[i], pdbg);
        pdbg->nl();
    }
    pdbg->nl();
}

//
void DBGCut(uint16_t cutat , uint16_t wdth) {
    dbgcut.i2txt("Cut @ [%d:%d]\n", cutat, wdth);
}

//
void DBGCutMsg(const char * pmsg) {
    dbgcut.txtnl(pmsg);
}

