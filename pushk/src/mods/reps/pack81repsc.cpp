#include "pack81repsc.hpp"


/**
 * 
 */
RepCounter::RepCounter() {
}

/**
 * 
 */
RepCounter &RepCounter::operator=(const RepCounter &src) {
    if (this != &src) {
        arr = src.arr;
    }
    return *this;
}

/**
 * 
 */
RepPoint &RepCounter::operator[](int idx) {
    asrts(idx >= 0 && static_cast<size_t>(idx) < arr.size(), 0, "RepCounter::operator[]");
    return arr[idx];
}

/**
 * 
 */
const RepPoint &RepCounter::operator[](int idx) const {
    asrts(idx >= 0 && static_cast<size_t>(idx) < arr.size(), 0, "const RepCounter::operator[]");
    return arr[idx];
}

/**
 * 
 */
bool RepCounter::insert(const RepPoint &p) {
    arr.push_back(p);
    return true;
}

/**
 * 
 */
bool RepCounter::insert(uint16_t offs, uint16_t idx) {
    RepPoint pnt(offs, idx);
    return insert(pnt);
}

/**
 * 
 */
bool RepCounter::append(const RepCounter &src) {
    arr.reserve(arr.size() + src.size());
    arr.insert(arr.end(), src.arr.begin(), src.arr.end());
    return true;
}

/**
 * @brief Создать список участков, с заменой индекса
 * 
 * @param repsrc оригинальный список
 * @param filteridx конкретный id либо все (-1)
 * @param forceidx переназначить индекс либо оригинальный (-1)
 */
void RepCounter::createfrom(
    const RepCounter &repsrc,
    int filteridx,
    int forceidx) {

    arr.clear();
    // commented due to filter
    // arr.reserve( src.size() );

    for (int i = 0; i < repsrc.size(); i++) {

        // Новый элемент - та же позиция, но idx ключа может переназначатся
        bool act = (filteridx == -1) || (repsrc.arr[i].keyidx == filteridx);
        if (act) {
            uint16_t newoffset = repsrc[i].offs;
            uint16_t newindex = (forceidx == -1) ? repsrc.arr[i].keyidx : forceidx;
            RepPoint pnt(newoffset, newindex);
            arr.push_back(pnt);
        }
    }
}

/**
 * 
 */
void RepCounter::sortByOffset() {
    while (sortByOffsetStep()) {
    }
}

/**
 * 
 */
void RepCounter::changeKeyIdx(int pos, int newidx) {
    arr[pos].keyidx = newidx;
}

/**
 * 
 */
void RepCounter::remove(int idxf, int cnt) {
    arr.erase(arr.begin() + idxf, arr.begin() + idxf + cnt);
}

/**
 * 
 */
bool RepCounter::sortByOffsetStep() {

    bool r = false;

    for (int i = 0; i < (arr.size() - 1); i++) {
        if (arr[i].offs > arr[i + 1].offs) {
            r = true;
            RepPoint pnt(arr[i].offs, arr[i].keyidx);
            arr[i].offs = arr[i + 1].offs;
            arr[i].keyidx = arr[i + 1].keyidx;
            arr[i + 1].offs = pnt.offs;
            arr[i + 1].keyidx = pnt.keyidx;
        }
    }
    return r;
}
