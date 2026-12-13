#include "NativeChooser.hpp"
#include "DataPaths.hpp"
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
    using namespace smsui;
    const auto home=dir/"Home";
    const auto root=home/".local/share/HodgkinsStudios/CipherSMS";
    setenv("HOME",home.c_str(),1);unsetenv("XDG_DATA_HOME");assert(dataRoot()==root);
    setenv("XDG_DATA_HOME","relative-xdg",1);assert(dataRoot()==root);
    setenv("XDG_DATA_HOME","",1);assert(dataRoot()==root);
    const auto xdg=dir/"XDG";setenv("XDG_DATA_HOME",xdg.c_str(),1);
    assert(dataRoot()==xdg/"HodgkinsStudios/CipherSMS");
    unsetenv("HOME");unsetenv("XDG_DATA_HOME");assert(dataRoot().is_absolute());
    setenv("HOME","relative-home",1);assert(dataRoot().is_absolute());
    ensureDataDirectories(root);
    for(auto name:{"config","BIOS","Saves","SaveState","Screenshots","Videos","TAS","Cheats","Audio"})assert(fs::is_directory(root/name));
    assert(namedOutput(root,"Audio","a.wav")==root/"Audio/a.wav");
    assert(namedOutput(root,"Audio","./a.wav")==fs::path("./a.wav"));
    assert(namedOutput(root,"Audio",dir/"a.wav")==dir/"a.wav");
    assert(namedOutput(root,"Audio",{}).empty());
    fs::remove_all(dir);std::cout<<"Output location, absolute root, default categories and explicit override cases passed\n";
}
