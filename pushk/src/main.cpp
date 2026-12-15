#include "mods/vhpushk2/vhpushk2.hpp"

#include "dbg/globaldbg.hpp"

/**
 * 
 */
int main(int argc, char **argv) {

    // Main App object
    VHPushK2 app;

    // Pass CLI to app & exec
    verr r = app.run(argc, argv);
    
    if( r != vok) {
        dbg.txtnl("*** Error: Pack process failed !");
        return r;
    } 

    dbg.txtnl("Compression process completed successfully");

    return 0;
}
