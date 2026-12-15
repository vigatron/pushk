#pragma once

#include "pack81dbg.hpp"

#include "pack81rangeslist.hpp"
#include "reps/pack81repsc.hpp"
#include "keys/pack81keysdb.hpp"

enum enLogGroup {
    eLogGroup_Def   = 1 << 0, // Console
    eLogGroup_gkeys = 1 << 1,
    eLogGroup_lkeys = 1 << 2,
    eLogGroup_huff  = 1 << 3
};

void    LOGinit            ();

void    DBGChunk           (const VHRange & chk, DBG * pdbg);
void    DBGChunksDump      (const VHRangesList & chunks);

void    DBGCut             (uint16_t cutat , uint16_t wdth);
void    DBGCutMsg          (const char * pmsg);

