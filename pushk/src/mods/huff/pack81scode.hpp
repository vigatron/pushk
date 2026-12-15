#pragma once

#include "pack81defs.hpp"

#include <vector>

class Pack81SCode {

  public:
    Pack81SCode() { clear(); }
    void clear() {
        scode.clear();
        scode.push_back(0);
        half = 0;
    }

    void add(int tt) {
        if (!half) {
            scode.push_back(tt << 4);
        } else {
            scode[scode.size() - 1] |= tt;
        }
        half++;
        scode[0] = (scode.size() - 2) * 2 + half - 1;
        half &= 1;
    }

    const std::vector<unsigned char> &arr() { return scode; }

    std::string asstr() { return vector_to_string(scode); }

  private:

    uint8_t half = 0;
    std::vector<unsigned char> scode;

    std::string vector_to_string(const std::vector<uint8_t> &arr) {
        std::string r;
        for (int i = 0; i < arr.size(); i++) {
            r.push_back(szhex4(arr[i] >> 4));
            r.push_back(szhex4(arr[i] >> 0));
        }
        return r;
    }

    /**
     * 
     */
    uint8_t szhex4(uint8_t v) {
        uint8_t x = v & 0xF;
        if(x < 10) return '0' + x;
        return 'A' + (x-10);
    }

};
