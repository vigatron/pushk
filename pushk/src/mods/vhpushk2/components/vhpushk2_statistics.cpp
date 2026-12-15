#include "vhpushk2_statistics.hpp"

#include "log/logmisc.hpp"
#include "dbg/globaldbg.hpp"

void VHPushK2Statistics::ShowSysInfo()
{
    dbg.itxt("sizeof( sKey          )	%d\n", sizeof(sKey));
    dbg.itxt("sizeof( RepPoint      )	%d\n", sizeof(RepPoint));
    dbg.itxt("sizeof( Chunk         )	%d\n", sizeof(VHRange));
    dbg.itxt("sizeof( Chunks        )	%d\n", sizeof(VHRangesList));
}

void VHPushK2Statistics::ShowFinalStat(size_t origsize, size_t packsize, size_t rdropsize)
{
    dbg.txtnl("Final status: ");
    dbg.i2txt("Size before = %8d bytes ( %9d bits ) \n", origsize, origsize * 8);
    dbg.i2txt("Size  after = %8d bytes ( %9d bits ) \n", packsize, packsize * 8);

    dbg.I1("Summ of R-Drop table size %d bytes", rdropsize);
    dbg.I2("*** Final result : packed %d bytes / original %d bytes", packsize, origsize);

    float rate = 1.0f * packsize / origsize * 100.0f;
    dbg.ftxt("*** Rate         : %.2f%%\n\n", rate);

    dbg.I1("Compressed file size %d bytes", packsize);
    dbg.txtnl("Done.");
}
