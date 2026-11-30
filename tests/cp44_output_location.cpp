#include "NativeChooser.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <unistd.h>
int main(){
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("ciphersms-output-"+std::to_string(getpid()));
    fs::create_directories(dir/"Videos");fs::create_directories(dir/"Custom with spaces");
    fs::create_directory_symlink(dir/"Videos",dir/"Alias");
    using smsui::normalizedOutput;
    assert(normalizedOutput({},dir/"Videos").empty());
    assert(normalizedOutput(dir/"Videos",dir/"Videos").empty());
    assert(normalizedOutput(dir/"Videos/../Videos/",dir/"Videos").empty());
    assert(normalizedOutput(dir/"Alias",dir/"Videos").empty());
    assert(normalizedOutput(dir/"Custom with spaces",dir/"Videos")==fs::canonical(dir/"Custom with spaces"));
    fs::remove_all(dir);std::cout<<"5 output-location cases passed\n";
}
