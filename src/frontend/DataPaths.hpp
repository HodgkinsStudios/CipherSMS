#pragma once
#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <pwd.h>
#include <unistd.h>
namespace smsui {
namespace fs=std::filesystem;
// Absolute XDG_DATA_HOME is an explicit override. Never fall back to cwd.
inline fs::path dataRoot(){
    const char* xdg=std::getenv("XDG_DATA_HOME");
    if(xdg&&*xdg&&fs::path(xdg).is_absolute())
        return (fs::path(xdg)/"HodgkinsStudios/CipherSMS").lexically_normal();
    const char* home=std::getenv("HOME");
    fs::path base;
    if(home&&*home&&fs::path(home).is_absolute())base=home;
    else if(const auto* pw=getpwuid(getuid());pw&&pw->pw_dir&&fs::path(pw->pw_dir).is_absolute())base=pw->pw_dir;
    if(base.empty())throw std::runtime_error("Cannot resolve CipherSMS user data directory (no absolute home directory)");
    return (base/".local/share/HodgkinsStudios/CipherSMS").lexically_normal();
}
inline void ensureDirectory(const fs::path& path){if(!path.empty())fs::create_directories(path);}
inline void ensureDataDirectories(const fs::path& root){
    for(auto name:{"config","BIOS","Saves","SaveState","Screenshots","Videos","TAS","Cheats","Audio"})ensureDirectory(root/name);
}
// Bare output names use app folders; explicit parent paths retain caller intent.
inline fs::path namedOutput(const fs::path& root,const char* category,const fs::path& path){
    if(path.empty()||path.has_parent_path()||path=="."||path=="..")return path;
    return root/category/path;
}
}
