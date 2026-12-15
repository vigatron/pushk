#include "dbg/globaldbg.hpp"
#include "reps/pack81repsc.hpp"

/**
 * 
 */
void LOGRepsArray(
    const RepCounter &keyschain,
    const char *msg) {

    //
    dbgrps.nl();
    dbgrps.txtnl(msg);
    dbgrps.itxt("RepCounter=%d elms\n", keyschain.size());

    for (int i = 0; i < keyschain.size(); i++) {
        bool nl = !(i % 8);
        if (nl)
            dbgrps.nl();
        dbgrps.i2txt("@%-5d*%-3d ", keyschain[i].offs, keyschain[i].keyidx);
    }

    dbgrps.nl();
    dbgrps.flush();
}
