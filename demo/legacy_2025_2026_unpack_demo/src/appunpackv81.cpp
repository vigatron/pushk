#include "mods.hpp"

using namespace std;
namespace fs = std::filesystem;

DBG             dbg;
VHUnpackv81     unpck;

verr verrmsg(int x, std::string strerr) {
    std::cout << "\nERROR : " << strerr << std::endl;
    return x; }

int main(int argc, char **argv) {

    if(argc != 3) {
        dbg.txtnl( "File name missed : unpackv81 <arg> <rdroptbl>" );
        return 1; }

    string fname = argv[1];
    string fnametbl = argv[2];
	verr ret = unpck.unpack(fname, fnametbl);
    if( ret == vok ) dbg.txtnl("Done"); else dbg.txtnl("Failed!");

    return ret ? 0 : 1; }

