#pragma once

#include <cstdint>

/**
 * @brief Allowed hints from command line.
 *
 * @details User-provided data-type hints parsed from CLI
 *          (`VHPushK2CLIConfig::FillHints`) and consumed by
 *          `VHPack81Inspector`. Stored in `sInParams::sUserHints`.
 */
struct stUserHints
{
    bool userhint_vhcells256 = false;
    bool userhint_zxscr = false;
    bool userhint_xsvf = false;
    bool userhint_bf16arr = false;

    uint16_t rdropsize = 0;
};
