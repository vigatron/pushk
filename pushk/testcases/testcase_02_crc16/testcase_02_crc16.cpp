#include "vhplatform.hpp"
#include "vhtimerstamp.hpp"
#include "vhmetablock_crc16.hpp"
#include "globaldbg.hpp"

#include <vector>
#include <cstdint>
#include <cstdio>

uint16_t tbl_crc[MAX_KEY_DEPTH+1][16*F1K];

int main() {

    std::vector<uint8_t> memblk(16*F1K);

    VHTimerStamp tsgtamp;
    VHTimerStamp tstamp;

    tsgtamp.start();
    for(int d = 64; d>4; d--) {
        tstamp.start();
        int lastn = (int)memblk.size() - d;
        for(int i = 0; i <= lastn; i++) { tbl_crc[d][i] = VHMetaBlockCRC16::calculate( memblk.data() + i, d ); }
        tstamp.stop();
        dbg.i2txt("CRC16:%d msecs %'ld\n", d, (long)tstamp.result_ms() ); }
    tsgtamp.stop();

    long tstamp_sec = (long)(tsgtamp.result_ms() / 1000);
    dbg.i2txt("Full CRC16 table mins:secs %d:%d \n", tstamp_sec / 60, tstamp_sec % 60 );

    return 0;
}