#include "vhpack81track.hpp"

/** */
VHPack81Track::VHPack81Track()
{
}

/** */
const std::vector<uint8_t> &VHPack81Track::GetContent() const
{
    return arrContent;
}

/** */
void VHPack81Track::SetContent(const std::vector<uint8_t> & arr)
{
    arrContent = arr;
}
