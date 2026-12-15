#include "logmisc.hpp"
#include "logblock.hpp"

#include "dbg/globaldbg.hpp"


#define MAX_DBG_OBJC    5
DBG * arrobjdbg[MAX_DBG_OBJC] = { & dbg, & dbgsrc , & dbgrps, & dbgcut, & dbglkeys };

/** */
DBG * dbg_by_idx(int i) {
    if( i >= MAX_DBG_OBJC ) return & dbg;
    return arrobjdbg[i];  }

/**  */
void LOGBlockNIterN(size_t blockNumber, size_t iteration ) {

    for( int i=0; i < MAX_DBG_OBJC ; i++) {
        DBG * dd = dbg_by_idx(i);
        dd->sep();
        dd->i2txt("Block #%d Iteration #%d ", blockNumber, iteration);
        dd->nl();
        if(!iteration) dd->sep(); else dd->nl();
    }
}
