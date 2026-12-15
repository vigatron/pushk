#pragma once

#include <stdint.h>

// Описывает участок        : начальное смещение и длину участка
// Максимальный диапазон    : 64K

class VHRange {

public:
    
    VHRange(uint16_t f, uint16_t l) { _pos = f; _wdt = l; }

    // Write operations
    void        set    (uint16_t f, uint16_t l) { _pos = f; _wdt = l; }
    void        set    (const VHRange & chk)    { set( chk._pos, chk._wdt); }
    void        setw   (uint16_t l)             { _wdt = l; }
    void        move   (uint16_t dx)            { _pos += dx; }
    void        shrink (uint16_t dw)            { _wdt -= dw; }

    // ROnly
    uint16_t    pos    ()               const   { return _pos; }
    uint16_t    w      ()               const   { return _wdt; }
    uint16_t    end    ()               const   { return _pos + _wdt; }

    // ROnly - relative width
    uint16_t    rpos   (uint16_t pos)   const   { return pos - _pos; }
    uint16_t    wrel   (uint16_t pos)   const   { return _wdt - rpos(pos); }
    bool        cover  (uint16_t pos)   const   { return (pos >= _pos) && ( end() > pos ); }

private:

    uint16_t _pos;
    uint16_t _wdt;

};
