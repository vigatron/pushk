#pragma once

#include "dbg/pack81dbg.hpp"
#include "pack81defs.hpp"

#include "rpoint.hpp"

// #define MAX_KREP_CNT        ( 8*F1K )
// #ifndef MAX_KREP_CNT
// #define MAX_KREP_CNT 1024
// #endif

// Repetition counter : счетчик повторов
// Содержит позиции и индекс (id) ключа

class RepCounter {

  public:

    //
    explicit RepCounter();

    //
    RepCounter &operator=(const RepCounter &src);

    //
    RepPoint &operator[](int idx);

    //
    const RepPoint &operator[](int idx) const;

    //
    void clear() { arr.clear(); }

    //
    void reserve(std::size_t n) { arr.reserve(n); }

    //
    uint32_t size() const { return arr.size(); }

    //
    bool insert(const RepPoint &p);

    //
    bool insert(uint16_t offs, uint16_t idx);

    //
    bool append(const RepCounter &src);

    //
    void createfrom(const RepCounter &repsrc, int filteridx = -1, int forceidx = -1);

    //
    void sortByOffset();

    //
    void changeKeyIdx(int pos, int newidx);

    //
    void remove(int idxf, int cnt);

  private:

    //
    std::vector<RepPoint> arr;

    //
    bool sortByOffsetStep();
};
