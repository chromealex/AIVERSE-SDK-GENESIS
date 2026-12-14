#include "engine/platform/Plugins.h"
#include <fstream>
#include <iostream>
#include <sstream>

// Call any GENESIS method through the game bridge and print its JSON reply:
//   specimens0 '<request>' --<method>   (default method: generate; "@file" reads the request)
// Unknown methods fail with the plugin's own error.
int main(int argc, char** argv) {
    if (argc!=2 && argc!=3) return 2;
    std::string method="generate";
    if (argc==3) {
        const std::string flag=argv[2];
        if (flag.size()<3 || flag.compare(0,2,"--")!=0) return 2;
        method=flag.substr(2);
    }
    namespace plugins=aiverse::plugins;
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    // "@path" reads the request from a file; rig requests exceed command-line limits.
    std::string args=argv[1];
    if (!args.empty() && args[0]=='@') {
        std::ifstream file(args.substr(1),std::ios::binary);
        if (!file) {std::cerr << "Cannot read " << args.substr(1) << '\n'; return 2;}
        std::ostringstream text;
        text << file.rdbuf();
        args=text.str();
    }
    int status=2;
    plugins::call("genesis",method,args,[&](const plugins::Result& r) {
        if (r.ok) {std::cout << r.data << '\n'; status=0;}
        else {std::cerr << r.error << '\n'; status=1;}
    });
    plugins::pump();
    return status;
}
