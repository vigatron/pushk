#pragma once

#include "pack81defs.hpp"
#include "dbg/pack81dbg.hpp"

class Container {

	public:

		Container() : active(false) , avail(false) { cntpos = 0; }

		bool inuse()	{ return active; }
		void activate()	{ active = true; }

		void setarr( const std::vector<uint8_t> arrbin ) { arrcontainer = arrbin; }
		void setlen( const std::vector<uint8_t> arrlen ) { arrrcnt = arrlen; }

		void savebin()	{ saveblk( arrcontainer,	"v81logs/container_dat.bin" ); }
		void savelen()	{ saveblk( arrrcnt,			"v81logs/container_cnt.bin" ); }

		int			getcntpos()			{ return cntpos; }
		void		setcntpos(int v)	{ cntpos = v; }
		uint8_t		getcntval()			{ return arrrcnt[cntpos++]; }

		void 		setAvailFlag( bool v )	{ avail = v; }
		bool 		allowed()				{ return avail; }

	private:

		bool 					avail;
		bool					active;

		std::vector<uint8_t>	arrcontainer;
		std::vector<uint8_t>	arrrcnt;

		int						cntpos;

		void saveblk( const std::vector<uint8_t> arr , std::string fname ) {
			std::ofstream out(fname, std::ios::out | std::ios::binary);
			out.write(reinterpret_cast<const char*>(arr.data()), arr.size());
			out.close(); }

};
