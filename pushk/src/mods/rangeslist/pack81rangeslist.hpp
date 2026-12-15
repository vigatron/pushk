#pragma once

#include "pack81range.hpp"
#include <vector>

class VHRangesList {

public:

    explicit VHRangesList ();
    ~VHRangesList();

    void            setinitial      (uint16_t wdth);
    const VHRange & operator[]      (int idx) const;

    bool            insert          (uint16_t f, uint16_t l);

    void            clear           ();
    std::size_t     size            () const;
    bool            empty           () const;

    bool            CutArea         (uint16_t offs, uint16_t wdth, int idx);

    int             FindByOffset    (uint16_t offs) const;
    int             FindByRange     (uint16_t offs, uint8_t ll) const;

private:

    std::vector<VHRange> arr;

    void cutLeft        (uint16_t cutat, uint16_t wdth, int idx);
    void cutRight       (uint16_t cutat, uint16_t wdth, int idx);
    void cutMid         (uint16_t cutat, uint16_t wdth, int idx);

};
