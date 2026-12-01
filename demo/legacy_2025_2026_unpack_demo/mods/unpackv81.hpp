#pragma once

#include "mods.hpp"

class VHUnpackv81 {

	public:

		VHUnpackv81() { }
		~VHUnpackv81() { }

		// -----------------------------------------------------------------------------
		verr unpack(
            const std::string &fname, 
            const std::string &fnametbl) {

			if(!std::filesystem::exists(fname)) {
				dbg.txt("Cant open file ");
				dbg.txtnl( fname.c_str() );
				return verrmsg( 1, "Invalid file" ); }

			if( vok != prepare_log_folders())
				return verrmsg( 101, "Cant create logs folder" );

			std::vector<uint8_t> content = readBinaryFile(fname);
			dbg.memblk(content.data(), content.size());

			bptr.set( content.data() );

			// Reading bitstream header
			if( vok != read_hdr())
				return verrmsg(11, "Invalid header");

			// Global keys / per track
			if( vok != read_global_keys())
				return verrmsg(12, "Global keys issue");

			_blkn = 0;

			while(_arrfinal.size() < shdr.fsize) {

				// local part
				uint8_t bit_localreps_cnt = bptr.GBit();
				if( ! bit_localreps_cnt ) {
					return verrmsg(13, "Only x1 repscnt, unsupported ?" ); }

				// return verrmsg(14, "Only x1 local key, unsupported ?" );
				uint8_t bit_localkeys_cnt = bptr.GBit();
				if( ! bit_localkeys_cnt) {
					fill_singlekey_blk();
					continue; }

				if( vok != read_tcode())
					return verrmsg(14, "TCode error");

				autoenumerate( tcode.rootidx());

				if( vok != read_localidxs())
					return verrmsg(15, "Read local indexes error");

				if( vok != read_bstrm())
					return verrmsg(16, "Read bitstream error");
			}

			VHMemBlock memblksrc( _arrfinal.size() );
			std::copy( _arrfinal.begin() , _arrfinal.end() , memblksrc() );

			recover_resolution( memblksrc, fnametbl );

			// memblksrc.SaveToFile( "merged.bin" );

			return vok; }

    private:

        enum enNodeType {
            eNodeF = 0,     // F Fin
            eNodeL = 1,     // L Left
            eNodeR = 2,     // R Right
            eNodeB = 3      // B Both
        };

        struct stobj {
            uint16_t l;     // left
            uint16_t r;     // right
            uint16_t u;     // up
            uint16_t y;     // layer
        };

		// Header : 16 bytes
		struct stPushFileHeader {
			uint8_t		hdr[4];	// 'PUSH'

			uint8_t		mver;
			uint8_t		sver;

			uint8_t		opt1;
			uint8_t		opt2;

			uint32_t	fsize;
			uint32_t	crc;

		} PACKED_STRUCT;


		// --------------------------------------------------------------

		stobj                   ooo[512];

		std::vector<uint8_t>    arrkeys[1024];  // Global keys
		std::vector<uint16_t>   arrlockeys;     // Local refs to keys
		int                     arrkeyscnt;     // Local syms cnt

		stPushFileHeader		shdr;
		VHBptr					bptr;
		TCode					tcode;

		std::vector<uint8_t>	_arrfinal;

		uint8_t _keybin[256];
		int     _blkn;


		// -----------------------------------------------------------------------------
		verr read_hdr() {
			uint8_t * pptr = ( uint8_t * ) & shdr;
			for(int i=0; i< sizeof(stPushFileHeader);i++) *pptr++ = bptr.GByte();
			bool h1 = shdr.hdr[0] == 'P';
			bool h2 = shdr.hdr[1] == 'U';
			bool h3 = shdr.hdr[2] == 'S';
			bool h4 = shdr.hdr[3] == 'H';
			bool h5 = !shdr.mver && !shdr.sver;
			bool r  = h1 && h2 && h3 && h4 && h5;
			if(r) dump_hdr();
			return r ? vok : verror(1); }

		// -----------------------------------------------------------------------------
		uint8_t readresobyte( uint8_t reso ) {
			uint8_t r;
				switch( reso ) {
				case 8: { r = bptr.GByte	();	} break;
				case 7: { r = bptr.G7Bits	();	} break;
				case 6: { r = bptr.G6Bits	();	} break;
				case 5: { r = bptr.G5Bits	();	} break;
				case 4: { r = bptr.GHalf	();	} break;
				case 3: { r = bptr.G3Bits	();	} break;
				case 2: { r = bptr.G2Bits	();	} break;
				case 1: { r = bptr.GBit		();	} break;
				default: { r = 0; } }
			return r; }


		// -----------------------------------------------------------------------------
		verr ReadKey00Single(int idx) {
			uint8_t keylen = 1;
			_keybin[0] = bptr.GByte();
			arrkeys[idx].push_back(_keybin[0]);
			return vok; }

		// -----------------------------------------------------------------------------
		verr ReadKey01Mono(int idx) {
			uint8_t keylen = bptr.G6Bits() + 1;
			_keybin[0] = bptr.GByte();
			for( int n = 0 ; n < keylen ; n++ ) 
				arrkeys[idx].push_back( _keybin[0]);
			return vok; }

		// -----------------------------------------------------------------------------
		verr ReadKey10Multi(int idx) {
			uint8_t reso = bptr.G3Bits() + 1;
			uint8_t keylen = bptr.G6Bits() + 1;
			for( int n = 0 ; n < keylen ; n++ )
				arrkeys[idx].push_back( readresobyte(reso) );
			return vok; }

		// -----------------------------------------------------------------------------
		verr ReadKey11Upstair(int idx) {
			uint8_t keylen = bptr.G6Bits() + 1;
			uint8_t upfrom = bptr.GByte();
			uint8_t upstep = bptr.GByte();
			for( int n=0 ; n < keylen ; n++ )
				arrkeys[idx].push_back( upfrom + n * upstep );
			return vok; }


		// -----------------------------------------------------------------------------
		verr read_global_keys() {

			uint8_t keylen;
			uint8_t ktype;

			arrkeyscnt = bptr.GWord() + 1;

			dbg.itxt("Keys count : %d\n", arrkeyscnt);

			for( int i=0; i < arrkeyscnt; i++ ) {

				// -------------------------------------------------------------
				// 00 - single byte
				// 01 - multibyte mono
				// 10 - multibyte
				// 11 - upstairs
				// -------------------------------------------------------------

				ktype = bptr.G2Bits();

				switch(ktype) {

					case 0: { ReadKey00Single	(i);	} break;
					case 1: { ReadKey01Mono		(i);	} break;
					case 2: { ReadKey10Multi	(i);	} break;
					case 3: { ReadKey11Upstair	(i);	} break;
					default: { return false; } }
			}

			dump_keys();

			return vok; }

		// --------------------------------------------------------------
		verr read_tcode() {
			tcode.clear();
			uint8_t tcode_l = bptr.GByte() + 1;
			for(int i=0;i < tcode_l;i++) {
				int tt = bptr.G2Bits(); tcode.add(tt); }
			dump_tcode(); dump_tcode_svg(tcode.asstr(), _blkn++);
			return vok; }

		// --------------------------------------------------------------
		verr read_localidxs() {
			arrlockeys.clear();
			int cntsyms = tcode.sizesyms();
			dbg.txt("LIDX #");
			for(int i=0; i<cntsyms;i++) {
				uint8_t idx = bptr.GByte(); arrlockeys.push_back(idx);
				dbg.itxt("%2d", idx);
				bool last = i == cntsyms - 1;
				if(!last) dbg.txt(","); }
			dbg.nl();
			return vok; }

		// --------------------------------------------------------------
		verr read_bstrm() {

			uint16_t cntreps = bptr.GWord();
			dbg.itxt("Local block cntreps = %2d\n", cntreps );

			std::vector<uint8_t> r;
			bool dbg = false;

			for( int i=0 ; i < cntreps ; i++) {

				int hidx = tcode.rootidx();
				while(hidx >= tcode.sizesyms()) {
					uint8_t bitv = bptr.GBit();
					hidx = !bitv ? ooo[hidx].l : ooo[hidx].r;
					if(dbg) printf("%d", bitv); }
				
				int gidx = arrlockeys[hidx];
				if(dbg) printf(" > hidx = %d  gidx = %d \n", hidx, gidx);
				std::vector arrk = arrkeys[gidx];
				r.insert( r.end(), arrk.begin(), arrk.end() );
			}

			_arrfinal.insert( _arrfinal.end(), r.begin(), r.end() );

			return vok; }

		// --------------------------------------------------------------
		verr fill_singlekey_blk() {
			uint8_t repscnt = bptr.GByte();
			uint8_t keyidx  = bptr.GByte();
			std::vector arrk = arrkeys[keyidx];
			std::vector<uint8_t> r;
			for( int i = 0; i < repscnt ; i++ ) { r.insert( r.end(), arrk.begin(), arrk.end() ); }
			_arrfinal.insert( _arrfinal.end(), r.begin(), r.end() );
			return vok; }

		// --------------------------------------------------------------
        std::vector<uint8_t> readBinaryFile(const std::string& path) {
            // 1. Get file size efficiently
            auto fileSize = std::filesystem::file_size(path);

            // 2. Open file in binary mode
            std::ifstream file(path, std::ios::binary);
            
            // 3. Prepare vector (automatically zero-initializes)
            std::vector<uint8_t> buffer(fileSize);

            // 4. Read into the vector's underlying data pointer
            if (file.read( (char *)buffer.data(), fileSize)) {
                return buffer; }
            
            return {}; }

        // --------------------------------------------------------------
        void LL(int idx, int parent, int curlay) {
            ooo[parent].l    = idx;
            ooo[idx].y       = curlay;
            ooo[idx].u       = parent;
            printf("LLeft #%2d L%d <- %d \n", idx, curlay, parent ); }

        void LR(int idx, int parent, int curlay) {
            ooo[parent].r    = idx;
            ooo[idx].y       = curlay;
            ooo[idx].u       = parent;
            printf("LRigh #%2d L%d <- %d \n", idx, curlay, parent ); }

        int _autocnt;
        int _autotcdidx;
    
        // -----------------------------------------------------------------------------
        int autoenumerate(int tid, int lay = 0) {

            if(tid == tcode.rootidx()) { _autocnt = 0; _autotcdidx = 0; }

            // int tcodeidx    = _autotcdidx;
            int tt          = tcode.tt(_autotcdidx);
            int r           = tid;
            int layn        = lay + 1;

            ooo[tid].y = 0;

            // printf("AUTOENUM Enter >   #%2d LAY=%2d [%d:%d] )\n", tid, lay, tid, tt);
            // int lidx = ooo[tid].l; int ridx = ooo[tid].r;

            switch(tt) {
                case eNodeL: {
                    LL(r-1,  tid, layn); LR(_autocnt++, tid, layn);
                    _autotcdidx++; r = autoenumerate(r-1, layn); } break;
                case eNodeR: {
                    LL(_autocnt++, tid, layn); LR(r-1,  tid, layn);
                    _autotcdidx++; r = autoenumerate(r-1, layn); } break;
                case eNodeB: {
                    LL(r-1, tid, layn); _autotcdidx++; r = autoenumerate(r-1, layn);
                    LR(r-1, tid, layn); _autotcdidx++; r = autoenumerate(r-1, layn); } break;
                default: { 
                    LL(_autocnt++, tid, layn); LR(_autocnt++, tid, layn); } break; }
            
            // printf("AUTOENUM Exit  <   #%2d LAY=%2d [%d:%d] )\n", tid, lay, tid, tt);
            return r; }

		// --------------------------------------------------------------
		verr prepare_log_folders( ) {

			std::string cmdmkdir = "mkdir -p unpacklogs";
			if(system(cmdmkdir.c_str())) {
				dbg.txtnl("Can't create logs folder");
				return verrmsg(2, "Cant create log folder" ); }

			std::string cmdrmlogs = "rm -rf unpacklogs/*.*";
			if(system(cmdrmlogs.c_str())) {
				return verrmsg(3, "Can't delete log files" ); }

			return vok; }

		// --------------------------------------------------------------
		verr recover_resolution( VHMemBlock & memblksrc, const std::string & fnametbl ) {

			VHMemBlock memblkreso;
			if ( !memblkreso.LoadFromFile( fnametbl.c_str() ) )
				return verrmsg( 102, "reso table issue" );

			Reso reso;
			reso.Recover( memblkreso );
			reso.Apply( memblksrc );

			VHMemBlock unrecombo( memblksrc.sz() );
			for( int i = 0; i < 256; i++ ) {
				for( int ll = 0; ll < 8; ll++) {
					int srcoffs = i * 64 + ll * 8;
					int dstoffs = i * 8  + ll * 1024 * 2;
					memcpy( unrecombo() + dstoffs, memblksrc() + srcoffs, 8 ); } }

			unrecombo.SaveToFile("final.bin");

			return vok; }

		// --------------------------------------------------------------
		void dump_hdr()         { dbg.itxt("Orig file size : %d\n", shdr.fsize); }

		// --------------------------------------------------------------
		void dump_keys()        { for(int i=0; i<arrkeyscnt; i++) if(arrkeys[i].size()) dump_key(i); }

		// --------------------------------------------------------------
		void dump_tcode() {
			std::string strtcode = tcode.asstr();
			dbg.txt("TCode : ");
			dbg.txtnl( strtcode.c_str() ); }

		// --------------------------------------------------------------
		bool dump_tcode_svg(std::string strtcode, int blkn ) {
			std::string cmdgensvg	= "cd unpacklogs && " + std::string("pack81treesvg");
			std::string logfile		= "svglog_" + std::to_string(blkn) + ".txt";
			cmdgensvg += " -t " + strtcode;
			cmdgensvg += " -blkn " + std::to_string(blkn);
			cmdgensvg += " > " + logfile;
			return !system(cmdgensvg.c_str()) ? true : false; }

		// --------------------------------------------------------------
		void dump_key(int i) {
			dbg.itxt("Key #%2d    ", i);
			for(int n=0;n<arrkeys[i].size();n++) dbg.itxt("%.2X ", arrkeys[i][n]);
			dbg.nl(); }
};
