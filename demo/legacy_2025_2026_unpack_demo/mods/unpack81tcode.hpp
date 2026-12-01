#pragma once

#include "mods.hpp"

class TCode {

    public:

        TCode() { clear(); }

        void clear() { tcode.clear(); tcode.push_back(0);
            bitpos = 0; symscnt = 0; }
        
        void add(int tt) {
            symscnt += nodeweight[tt&3];
            if(!(bitpos & 3)) { tcode.push_back(0); }
            int pos = tcode.size() - 1;
            switch(bitpos & 3) {
                case 0: tcode[pos] |= tt << 6; break;
                case 1: tcode[pos] |= tt << 4; break;
                case 2: tcode[pos] |= tt << 2; break;
                case 3: tcode[pos] |= tt << 0; break;
                default: break; }
            tcode[0] = (++bitpos) - 1; }

        const std::vector<unsigned char> & arr() { return tcode; }
        uint8_t     sizesyms() const { return symscnt; }
        uint8_t     sizenods() const { return tcode[0] + 1; }
        uint16_t    sizeall () const { return sizesyms() + sizenods(); }
        uint16_t    rootidx () const { return sizeall() - 1; }

        uint8_t tt(int n)   const {
            uint8_t pos = 1 + (n>>2);
            uint8_t shl = (3 - (n % 4)) << 1;
            return (tcode[pos] >> shl) & 3; }

        std::string asstr() { return vector_to_string(tcode); }

    private:

        std::vector<unsigned char>  tcode;
        int bitpos;
        int symscnt;

        const uint8_t nodeweight[4] = { 2, 1, 1, 0 };
        const char * szhex = "0123456789ABCDEF";

        std::string vector_to_string(const std::vector<uint8_t> & arr) { 
            std::string r;
            for(int i=0; i < arr.size(); i++) {
                r.push_back( szhex[ (arr[i]>>4) & 0xF ] );
                r.push_back( szhex[ (arr[i]>>0) & 0xF ] ); } return r; }
};
