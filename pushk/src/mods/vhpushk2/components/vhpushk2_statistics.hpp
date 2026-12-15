#pragma once

#include <cstddef>

class VHPushK2Statistics
{
public:
    void ShowSysInfo();
    void ShowFinalStat(size_t origsize, size_t packsize, size_t rdropsize);
};
