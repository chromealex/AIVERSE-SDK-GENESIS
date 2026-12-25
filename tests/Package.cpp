#include "tools/aiversebuild/Plugins.h"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
    if (argc!=4) return 2;
    namespace fs=std::filesystem;
    using namespace aiverse::build;
    fs::path project=argv[2], out=argv[3];
    for (const char* os : {"linux","windows","android","ios","web","macos"}) {
        auto none=loadPlugins(argv[1],project,"{}",os,"");
        if (!none.names.empty()) return 3;
        auto file=writePluginsCMake(none,out/os/"empty");
        std::ifstream in(file);
        std::string cmake((std::istreambuf_iterator<char>(in)),{});
        if (!in || cmake.find("genesis")!=std::string::npos) return 4;
        auto selected=loadPlugins(argv[1],project,R"({"plugins":{"genesis":{}}})",os,"");
        if (selected.names!=std::vector<std::string>{"genesis"}) return 5;
        auto stage=out/os;
        file=writePluginsCMake(selected,stage);
        writePluginNotices(selected,stage);
        std::ifstream packaged(file);
        std::string list((std::istreambuf_iterator<char>(packaged)),{});
        // Every source of the plugin must be staged byte-for-byte, and every
        // translation unit must reach the generated build list.
        std::size_t count=0;
        for (const auto& entry : fs::recursive_directory_iterator(project/"plugins/genesis/src")) {
            if (!entry.is_regular_file()) continue;
            ++count;
            auto rel=fs::relative(entry.path(),project);
            if (!fs::is_regular_file(stage/rel) || fs::file_size(stage/rel)!=fs::file_size(project/rel)) return 6;
            if (rel.extension()==".cpp" && list.find(rel.generic_string())==std::string::npos) return 7;
        }
        if (count==0) return 8;
        std::cout << os << " selection and isolation OK\n";
    }
}
