#pragma once

#include "vhmemblk.hpp"

class VHMemGfxBlock : public VHMemBlock {

    public:

        VHMemGfxBlock() { }
		VHMemGfxBlock(int sz) { alloc(sz); }

        // Block transformation : double block bytes on x4-bit halfs
        void clone4h(const VHMemBlock & src) {
            alloc(src.sz() * 2);
			fill(0);
            if(valid()) {
                for(int i=0;i < src.sz();i++) {
                *(_ptr + i*2 + 0) = ( *(src.ptr() + i) >> 4) & 0xF;
                *(_ptr + i*2 + 1) = ( *(src.ptr() + i) >> 0) & 0xF; } } }

        void clone_cell16c(int n, uint8_t * ptrtiles) {
            for(int j=0;j < 8;j++) {
				int offs_line 	= j * 1024;
				int offsf		= offs_line + n*4;
				int offsym		= 32 * n;
				int offst		= (j * 4);
				for(int i=0; i<8; i++) _ptr[offsym + offst+i] = ptrtiles[offsf+i]; } }

        void clone_cell256c(int n, uint8_t * ptrtiles) {
            for(int j=0; j < 8; j++) {
                int offsf	= (j * 2 * 1024) + (n*8);
                int offst	= (j * 8);
                int offsym	= 64 * n;
                for(int i=0; i<8; i++) _ptr[offsym + offst+i] = ptrtiles[offsf+i]; } }

        void derivative() {
            uint8_t t1; uint8_t t2 = _ptr[0];
            for(int i=1;i <_sz; i++) { t1 = t2; t2 = _ptr[i]; _ptr[i] -= t1; } }

        void derivative4b() {
            uint8_t t1;
            uint8_t t2 = hh(_ptr[0]);
            for(int z=1; z < _sz*2; z++) {
                int i  = z/2;
                int ii = z&1;
                t1 = t2;
                t2 = ii ? hl(_ptr[i]) : hh(_ptr[i]);
                uint8_t r = (t2 - t1) & 0xF;
                _ptr[i] &= ii ? 0xF0 : 0x0F;
                _ptr[i] |= r << (ii ? 0 : 4); } }

        // 16 KBytes cells block
        // 256 cells : 2K per line
        // 256 x 8
        void derivativeC256() {
            for(int i=0; i<(256*8);i++) {
                uint8_t t1; uint8_t t2 = _ptr[i];
                for(int j=1; j<8; j++) {
                    // int offs_above   = ((j-1) * 2 * 1024) + i;
                    int offs_current = ((j-0) * 2 * 1024) + i;
                    t1 = t2; t2 = _ptr[offs_current];
                    _ptr[offs_current] = delta8(t1, _ptr[offs_current]); } } }

    private:

        uint8_t delta8(uint8_t v1, uint8_t v2) { return (v1<=v2) ? (v2-v1) : ((256 - v1) + v2); }

};
