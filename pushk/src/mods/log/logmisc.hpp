#pragma once

#include <cstdint>

#include "keys/pack81skey.hpp"
#include "rangeslist/pack81rangeslist.hpp"
#include "ratings/pack81ratings.hpp"

#include "structs/structinparams.hpp"

// -------------------------------------------------------------
// Logger related
// -------------------------------------------------------------

// void LOGFinalStat(uint32_t orig_size_bits, uint32_t pack_size_bits);

void LOGBlockNIterN(size_t blockNumber, size_t iteration);
