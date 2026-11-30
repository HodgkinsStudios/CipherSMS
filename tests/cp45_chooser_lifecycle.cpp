#include "NativeChooser.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <thread>
using namespace smsui;
int main(int argc,char** argv){
    if(argc>1&&std::string(argv[1])=="--native-chooser-helper"){
        std::string action=argv[2];
        if(action=="bad")_exit(7);
        if(action=="malformed"){::write(chooserReplyFd,"S",1);_exit(0);}
        if(action=="cancel"){writeChooserReply(chooserReplyFd,{NativeChoice::Cancelled,{}});_exit(0);}
        if(action=="unavailable"){writeChooserReply(chooserReplyFd,{});_exit(0);}
        assert(writeChooserReply(chooserReplyFd,{NativeChoice::Selected,argv[3]}));
        // Close the pipe BEFORE exiting to require an actual waitpid barrier.
        close(chooserReplyFd);std::this_thread::sleep_for(std::chrono::milliseconds(80));_exit(0);
    }
    NativeChooser chooser;std::filesystem::path path="/tmp/ROM name\nwith 'quotes'.sms";
    for(int i=0;i<5;++i){
        auto start=std::chrono::steady_clock::now();auto selected=chooser.choose("select",path,false,{"*.sms"});
        assert(selected.result==NativeChoice::Selected&&selected.path==path);
        assert(std::chrono::steady_clock::now()-start>=std::chrono::milliseconds(70));
        assert(chooser.choose("cancel",path,false).result==NativeChoice::Cancelled);
    }
    assert(chooser.choose("bad",path,false).result==NativeChoice::Unavailable);
    assert(chooser.choose("malformed",path,false).result==NativeChoice::Unavailable);
    assert(chooser.choose("unavailable",path,false).result==NativeChoice::Unavailable);
    assert(decodeChooserReply(std::string("Sfoo\0bar",8),true).result==NativeChoice::Unavailable);
    assert(decodeChooserReply("S/foo",false).result==NativeChoice::Unavailable);
    int status;assert(waitpid(-1,&status,WNOHANG)==-1&&errno==ECHILD);
    std::cout<<"Chooser IPC, exact paths, cancellation, abnormal exit, exit barrier and child reaping passed\n";
}
