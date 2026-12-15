#pragma once

#include "pack81defs.hpp"
#include "vhmemblk.hpp"
#include "pack81repsc.hpp"

#include <vector>

// ----------------------------------

class RLE {

    public:

        struct strle {
            uint16_t offs;  // Starting offset
            uint16_t size;  // block length
            uint8_t  t;     // Type : 0- Standard 1 - RLE
            uint8_t  sym;   // Sym value for RLE type
        };

        enum enblkt { eblkstd = 0, eblkrle = 1};

        RLE() { }

        // Detect data blocks and RLE blocks
        verr Process( const VHMemBlock & memblk, int MIN_RLE_WIDTH ) {
			uint8_t *	ptr = memblk.ptr();
			uint16_t	sz	= memblk.sz();
			int			rep = 1;
			int			pos = 0;

			for(int i=1; i < sz; i++) {
				bool fsame = ptr[i] == ptr[i-1];
				bool flast = i == sz-1;
				if(fsame) { rep++; if(pos == -1) { pos = i - 1; } }

				bool fedge = !fsame || flast;
				if(fedge) {
					bool fena = rep >= MIN_RLE_WIDTH;
					if(fena) { insert(pos, rep, eblkrle, ptr[i-1]); }
					rep = 1; pos = -1; } }

			fillstd(sz);
			unite();
			dmp(arrstd);
			dmp(arrrle);
			dmpstat();
			return vok; }

		std::vector<strle>	getstd		()	{ return arrstd; }
		std::vector<strle>	getrle		()	{ return arrrle; }
		int					size_std	()	{ return calcbytes(arrstd); }

    private:

        std::vector<strle> arrstd;
        std::vector<strle> arrrle;
        std::vector<strle> arruni;

        // Insert record, sym valid for RLE block (not important for std block)
        void insert(uint16_t offs, uint16_t size, uint8_t t, uint8_t sym=0) {
            strle s = {.offs=offs, .size=size, .t=t, .sym=sym };
            if( t== eblkstd) arrstd.push_back(s); else arrrle.push_back(s); }

        int calcbytes(std::vector<strle> arr) {
            int r = 0; for(const strle & s : arr) { r += s.size; } return r;}
        
        // Fill data blocks
        void fillstd(uint16_t sz) {

            if(!arrrle.size()) return;

            if(arrrle[0].offs) { insert(0, arrrle[0].offs, eblkstd); }

            for(int i=1; i < arrrle.size(); i++ ) {
                int posprev = arrrle[i-1].offs + arrrle[i-1].size;
                int poscur  = arrrle[i].offs;
                int dx      = poscur - posprev;
                if(dx) insert(posprev, dx, eblkstd); }

            int lpos = arrrle.back().offs + arrrle.back().size;
            int rest = sz - lpos - 1;
            if(rest > 0) { insert(lpos, rest, eblkstd); }
        }

        void sort() { if(arruni.size()>1) while(sortstep()) ; }

        void swap(int i) {
            uint16_t tmpoffs = arruni[i].offs; arruni[i].offs = arruni[i+1].offs;  arruni[i+1].offs = tmpoffs;
            uint16_t tmpsize = arruni[i].size; arruni[i].size = arruni[i+1].size;  arruni[i+1].size = tmpsize;
            uint16_t tmpt    = arruni[i].t;    arruni[i].t    = arruni[i+1].t;     arruni[i+1].t    = tmpt;
            uint16_t tmpsym  = arruni[i].sym;  arruni[i].sym  = arruni[i+1].sym;   arruni[i+1].sym  = tmpsym;
        }

        bool sortstep() {
            bool r = false;
            for(int i=0;i<arruni.size()-1;i++) {
                if( arruni[i].offs > arruni[i+1].offs ) { r = true; swap(i); } } return r; }

        void unite() {
            arruni.insert(arruni.begin(), arrstd.begin(), arrstd.end());
            arruni.insert(arruni.begin(), arrrle.begin(), arrrle.end());
            sort(); }

		void dmp(std::vector<strle> arr) {
			DBG * pdbg = & dbg; // dbgrle
			int cnt=0;
			for(const strle & s : arr) { 
				pdbg->itxt("#%.5d ", cnt++);
				pdbg->i3txt("[@%5d / %5X  %4d] ", s.offs, s.offs, s.size);
				bool fstd = s.t == eblkstd;
				pdbg->txt( fstd ? "S" : "R");
				if(!fstd) { pdbg->itxt(" %.2X", s.sym); }
				pdbg->nl(); } pdbg->nl(); }

		void dmpstat() {
			DBG * pdbg = & dbg;
			int cntstd = arrstd.size();
			int cntrle = arrrle.size();
			int btsstd = calcbytes(arrstd);
			int btsrle = calcbytes(arrrle);

			pdbg->nl();
			pdbg->i2txt("STD blocks=%d bytes=%d\n", cntstd, btsstd );
			pdbg->i2txt("RLE blocks=%d bytes=%d\n", cntrle, btsrle );
			pdbg->i2txt("Total=%d blocks, %d bytes\n",
				arrstd.size() + arrrle.size(), btsstd + btsrle);
		}
};
