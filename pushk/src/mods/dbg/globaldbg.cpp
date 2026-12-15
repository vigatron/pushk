#include "globaldbg.hpp"
#include "pack81range.hpp"
#include "pack81rangeslist.hpp"
#include "reps/pack81repsc.hpp"

DBG dbg;
DBG dbgsrc;
DBG dbgcut;
DBG dbggkeys;
DBG dbglkeys;
DBG dbgrle;
DBG dbgrso;
DBG dbgrps;
DBG dbgtcode;
DBG dbghuff;

// Returns only base filename
std::string get_filename(const std::string& full_path) {
    std::filesystem::path p(full_path);
    return p.filename().string(); }

std::string logfile( std::string path, std::string ifile, std::string tfile) {
	return path + "/" + get_filename(ifile) + "_" + tfile; }

// -----------------------------------------------------------------------------------
// Setup debug log files
// -----------------------------------------------------------------------------------
verr SetupLogger( const sInParams & iparams , std::string outpath ) {

    std::string cmdmkdir = "mkdir -p " + outpath;
    if(system(cmdmkdir.c_str())) { dbg.txtnl("Can't create logs folder"); return 1; }

    // Global log objects
	std::string ifname( iparams.getShortFileName() );

    dbgsrc		.setfname( logfile( outpath, ifname, "log_cells.txt" ) );
    dbgcut		.setfname( logfile( outpath, ifname, "log_cuts.txt"  ) );
	dbggkeys	.setfname( logfile( outpath, ifname, "log_gkeys.txt" ) );
    dbglkeys	.setfname( logfile( outpath, ifname, "log_keys.txt"  ) );
    dbgrle		.setfname( logfile( outpath, ifname, "log_rle.txt"   ) );
	dbgrso		.setfname( logfile( outpath, ifname, "log_reso.txt"  ) );
    dbgrps		.setfname( logfile( outpath, ifname, "log_repsp.txt" ) );
    dbgtcode	.setfname( logfile( outpath, ifname, "log_tcode.txt" ) );
    dbghuff		.setfname( logfile( outpath, ifname, "log_huffm.txt" ) );

	return vok; }

