#include <cassert>
#include <ostream>
#include <string>
#include <iostream>
#include "pack81rangeslist.hpp"


void safeassert(const std::string & msg, bool expr) {

    if(!expr) {
        std::cout << "safeassert() FAILED on " << msg << std::endl;
        exit(1);
    }
}

void status( const VHRangesList & r ) {

    std::cout << std::endl;
    std::cout << "--- Status ---" << std::endl;
    std::cout << "Elements count: " << r.size() << std::endl;

    for(int i=0; i<r.size();i++) {
        std::cout << "#" << i << " [" << r[i].pos() << "," << r[i].w() << "]" << std::endl;
    }

    std::cout << std::endl;

}

int main() {

    VHRangesList r;

    status(r);
    safeassert("Initial", r.empty());

    r.insert(0, 1024);
    status(r);

    r.CutArea(64, 32, 0);
    status(r);

    r.CutArea(0, 64, 0);
    status(r);

    r.CutArea(98, 926, 0);
    status(r);

    r.CutArea(96, 2, 0);
    status(r);

    safeassert("Final", r.empty());

    return 0;
}
