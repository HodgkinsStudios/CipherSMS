#include "ciphersms/ciphersms.h"
#include "LiveAudio.hpp"
#include "FramePacer.hpp"
#include "HostFeatures.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <filesystem>
#include <vector>
#include <limits>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#ifdef CIPHERSMS_X11
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include "X11Scaler.hpp"
#endif
using Handle=std::unique_ptr<ciphersms_handle,decltype(&ciphersms_destroy)>;
static void ppm(ciphersms_handle* h,const std::string& path){uint32_t w=0,ht=0;auto p=ciphersms_framebuffer(h,&w,&ht);std::ofstream f(path,std::ios::binary);f<<"P6\n"<<w<<' '<<ht<<"\n255\n";for(size_t i=0;i<size_t(w)*ht;++i){char rgb[]={char(p[i]>>16),char(p[i]>>8),char(p[i])};f.write(rgb,3);}if(!f)throw std::runtime_error("Screenshot write failed");}
// Optional sample-accurate capture; no audio library dependency. Explicitly
// encode little endian samples and patch the RIFF length at successful close.
class WavWriter {
    std::ofstream file;std::uint64_t bytes=0;
    void u16(std::uint16_t x){file.put(char(x&255));file.put(char(x>>8));}
    void u32(std::uint32_t x){u16(std::uint16_t(x));u16(std::uint16_t(x>>16));}
public:
    explicit WavWriter(const std::string& path){
        if(path.empty())return;
        file.open(path,std::ios::binary|std::ios::trunc);
        if(!file)throw std::runtime_error("Cannot open WAV output");
        file.write("RIFF",4);u32(0);file.write("WAVEfmt ",8);u32(16);u16(1);u16(1);u32(44100);u32(88200);u16(2);u16(16);file.write("data",4);u32(0);
    }
    void append(const int16_t* data,size_t count){
        if(!file.is_open())return;
        if(bytes+2ull*count>0xffffffffull-36)throw std::runtime_error("WAV exceeds RIFF size limit");
        for(size_t i=0;i<count;++i)u16(std::uint16_t(data[i]));bytes+=2ull*count;
        if(!file)throw std::runtime_error("WAV sample write failed");
    }
    void finish(){
        if(!file.is_open())return;
        file.seekp(4);u32(std::uint32_t(bytes+36));file.seekp(40);u32(std::uint32_t(bytes));file.close();
        if(!file)throw std::runtime_error("WAV finalization failed");
    }
    ~WavWriter(){try{finish();}catch(...){}}
};
static void drain(ciphersms_handle* h,WavWriter& wav,LiveAudio& live){std::array<int16_t,4096> audio{};size_t n;while((n=ciphersms_read_audio(h,audio.data(),audio.size()))){wav.append(audio.data(),n);live.append(audio.data(),n);}}
static void loadSram(ciphersms_handle* h,const std::string& path){
    if(path.empty()||!std::filesystem::exists(path))return;
    const auto n=ciphersms_sram_size(h);
    if(!std::filesystem::is_regular_file(path)||std::filesystem::file_size(path)!=n)throw std::runtime_error("SRAM file must be exactly 32768 bytes");
    std::vector<uint8_t> b(n);std::ifstream f(path,std::ios::binary);f.read(reinterpret_cast<char*>(b.data()),b.size());
    if(!f||!ciphersms_import_sram(h,b.data(),b.size()))throw std::runtime_error("SRAM load failed");
}
static void saveSram(ciphersms_handle* h,const std::string& path){
    if(path.empty())return;
    std::vector<uint8_t> b(ciphersms_sram_size(h));
    if(ciphersms_copy_sram(h,b.data(),b.size())!=b.size())throw std::runtime_error("SRAM copy failed");
    const auto temp=std::filesystem::path(path+".tmp-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if(std::filesystem::exists(temp))throw std::runtime_error("SRAM temporary file already exists");
    try{
        std::ofstream f(temp,std::ios::binary);f.write(reinterpret_cast<const char*>(b.data()),b.size());f.close();
        if(!f)throw std::runtime_error("SRAM temporary write failed");
        std::filesystem::rename(temp,path);
    }catch(...){std::error_code ec;std::filesystem::remove(temp,ec);throw;}
}
static void validatePaths(const std::string& rom,const std::string& bios,const std::string& card,const std::string& expansion,const std::string& shot,const std::string& wav,const std::string& sram){
    const std::array<std::string,7> paths={rom,bios,card,expansion,shot,wav,sram};
    for(size_t i=4;i<paths.size();++i){if(paths[i].empty())continue;
        for(size_t j=0;j<i;++j){if(paths[j].empty())continue;
            if(std::filesystem::weakly_canonical(paths[i])==std::filesystem::weakly_canonical(paths[j])||
               (std::filesystem::exists(paths[i])&&std::filesystem::exists(paths[j])&&std::filesystem::equivalent(paths[i],paths[j])))
                throw std::runtime_error("Output path aliases another input/output file");
        }
    }
}
#ifdef CIPHERSMS_X11
static int button(KeySym k){switch(k){case XK_Up:return 0;case XK_Down:return 1;case XK_Left:return 2;case XK_Right:return 3;case XK_z:return 4;case XK_x:return 5;case XK_Return:return 6;case XK_r:return 13;case XK_w:return 7;case XK_s:return 8;case XK_a:return 9;case XK_d:return 10;case XK_q:return 11;case XK_e:return 12;default:return -1;}}
static int gui(ciphersms_handle* h,int limit,WavWriter& wav,LiveAudio& live,int gunPort,int analogPort,int analogDevice){
    auto d=XOpenDisplay(nullptr);if(!d)throw std::runtime_error("Cannot open X display; use --headless");int screen=DefaultScreen(d);auto visual=DefaultVisual(d,screen);int depth=DefaultDepth(d,screen);
    if(visual->c_class!=TrueColor){XCloseDisplay(d);throw std::runtime_error("TrueColor X11 visual required");}
    Window win=XCreateSimpleWindow(d,RootWindow(d,screen),0,0,768,576,0,0,0);XStoreName(d,win,"CipherSMS X11 | Z/X buttons | Enter pause | F2 reset | Esc quit");XSelectInput(d,win,ExposureMask|KeyPressMask|KeyReleaseMask|FocusChangeMask|StructureNotifyMask|PointerMotionMask|ButtonPressMask|ButtonReleaseMask|LeaveWindowMask|EnterWindowMask);Atom close=XInternAtom(d,"WM_DELETE_WINDOW",False);XSetWMProtocols(d,win,&close,1);XMapWindow(d,win);GC gc=XCreateGC(d,win,0,nullptr);XImage* image=nullptr;int width=768,height=576;bool running=true;int frames=0;
    const auto paceStart=FramePacer::now();FramePacer pacer(paceStart,ciphersms_get_video_standard(h)==1);X11Scaler scaler;
    auto draw=[&]{uint32_t w=0,ht=0;const auto p=ciphersms_framebuffer(h,&w,&ht);if(width<=0||height<=0)return;const double scale=std::min(double(width)/w,double(height)/ht);const int dw=std::max(1,int(w*scale)),dh=std::max(1,int(ht*scale));if(!image||image->width!=dw||image->height!=dh){if(image)XDestroyImage(image);image=XCreateImage(d,visual,depth,ZPixmap,0,nullptr,dw,dh,32,0);if(!image)throw std::runtime_error("XCreateImage failed");image->data=static_cast<char*>(std::calloc(image->bytes_per_line,dh));if(!image->data)throw std::bad_alloc();XClearWindow(d,win);}scaler.draw(*image,p,w,ht);XPutImage(d,win,gc,image,0,0,(width-dw)/2,(height-dh)/2,dw,dh);XFlush(d);};
    bool trigger=false;int prevX=0,prevY=0;bool havePrev=false;
    auto analogMotion=[&](int x,int y){if(analogPort<0)return; if(analogDevice==CIPHERSMS_PADDLE){ciphersms_set_paddle_position(h,analogPort,unsigned(std::clamp(x,0,std::max(0,width-1))*255ll/std::max(1,width-1)));}else if(havePrev)ciphersms_move_sports_pad(h,analogPort,x-prevX,y-prevY);prevX=x;prevY=y;havePrev=true;};
    auto aim=[&](int x,int y){if(gunPort<0)return;uint32_t w=0,ht=0;ciphersms_framebuffer(h,&w,&ht);if(width<=0||height<=0){ciphersms_set_light_phaser_aim(h,gunPort,-1,-1,trigger);return;}
        const double scale=std::min(double(width)/w,double(height)/ht);const int dw=std::max(1,int(w*scale)),dh=std::max(1,int(ht*scale));
        x-=(width-dw)/2;y-=(height-dh)/2;
        if(x<0||y<0||x>=dw||y>=dh)ciphersms_set_light_phaser_aim(h,gunPort,-1,-1,trigger);
        else ciphersms_set_light_phaser_aim(h,gunPort,int(size_t(x)*w/dw),int(size_t(y)*ht/dh),trigger);
    };
    while(running&&(!limit||frames<limit)){while(XPending(d)){XEvent e;XNextEvent(d,&e);if(e.type==ClientMessage&&Atom(e.xclient.data.l[0])==close)running=false;if(e.type==ConfigureNotify){width=e.xconfigure.width;height=e.xconfigure.height;XClearWindow(d,win);}if(e.type==FocusOut){trigger=false;havePrev=false;ciphersms_clear_inputs(h);}if(analogPort>=0){if(e.type==MotionNotify)analogMotion(e.xmotion.x,e.xmotion.y);else if(e.type==EnterNotify){havePrev=false;analogMotion(e.xcrossing.x,e.xcrossing.y);}else if(e.type==LeaveNotify)havePrev=false;else if(e.type==ButtonPress||e.type==ButtonRelease){int b=e.xbutton.button==Button1?4:e.xbutton.button==Button3?5:-1;if(b>=0)ciphersms_set_button(h,b+7*analogPort,e.type==ButtonPress);}}if(gunPort>=0){if(e.type==MotionNotify)aim(e.xmotion.x,e.xmotion.y);else if(e.type==EnterNotify)aim(e.xcrossing.x,e.xcrossing.y);else if(e.type==LeaveNotify)ciphersms_set_light_phaser_aim(h,gunPort,-1,-1,trigger);else if((e.type==ButtonPress||e.type==ButtonRelease)&&e.xbutton.button==Button1){trigger=e.type==ButtonPress;aim(e.xbutton.x,e.xbutton.y);}}if(e.type==KeyRelease&&XPending(d)){XEvent n;XPeekEvent(d,&n);if(n.type==KeyPress&&n.xkey.time==e.xkey.time&&n.xkey.keycode==e.xkey.keycode){XNextEvent(d,&n);continue;}}if(e.type==KeyPress||e.type==KeyRelease){auto k=XLookupKeysym(&e.xkey,0);bool down=e.type==KeyPress;if(down&&k==XK_Escape)running=false;else if(down&&k==XK_F2){live.discard();ciphersms_reset(h);}else if(down&&k==XK_F3){live.discard();ciphersms_set_paused(h,!ciphersms_get_paused(h));}else if(int b=button(k);b>=0)ciphersms_set_button(h,b,down);}}
        if(!running)break;if(!ciphersms_get_paused(h)){if(!ciphersms_run_frame(h))throw std::runtime_error("Core stopped");++frames;drain(h,wav,live);}draw();std::this_thread::sleep_until(pacer.advance(FramePacer::now(),ciphersms_get_video_standard(h)==1));}
    const auto elapsed=FramePacer::now()-paceStart;
    std::cout<<"paced_iterations="<<pacer.iterations()<<" paced_elapsed_ns="<<elapsed.count()<<" paced_late_work="<<pacer.late()<<" paced_rebases="<<pacer.rebases()<<" paced_max_late_ns="<<pacer.maxLag().count()<<'\n';
    if(image)XDestroyImage(image);XFreeGC(d,gc);XDestroyWindow(d,win);XCloseDisplay(d);return frames;
}
#endif
int main(int argc,char** argv){try{std::string rom,bios,card,expansion,shot,wavPath,sramPath;int mapper=-1,standard=0,model=1,region=0,fm=0,rapid=0,vdpBus=0,rgbOutput=0,frames=0,gunPort=-1,aimX=-1,aimY=-1,analogPort=-1,analogDevice=0,paddlePosition=128,deltaX=0,deltaY=0;bool headless=false,trigger=false,liveAudio=false,noSram=false;for(int i=1;i<argc;++i){std::string a=argv[i];auto arg=[&](){if(++i>=argc)throw std::runtime_error("Missing value: "+a);return std::string(argv[i]);};if(a=="--headless")headless=true;else if(a=="--audio")liveAudio=true;else if(a=="--frames")frames=std::stoi(arg());else if(a=="--bios")bios=arg();else if(a=="--card")card=arg();else if(a=="--expansion")expansion=arg();else if(a=="--screenshot")shot=arg();else if(a=="--wav")wavPath=arg();else if(a=="--sram")sramPath=arg();else if(a=="--no-sram")noSram=true;else if(a=="--light-phaser"){const int port=std::stoi(arg());if(port!=1&&port!=2)throw std::runtime_error("Light Phaser port must be 1 or 2");gunPort=port-1;}else if(a=="--paddle"||a=="--sports-pad"||a=="--sports-absolute"){const int port=std::stoi(arg());if(port!=1&&port!=2)throw std::runtime_error("Analog controller port must be 1 or 2");analogPort=port-1;analogDevice=a=="--paddle"?1:a=="--sports-pad"?2:3;}else if(a=="--paddle-position")paddlePosition=std::stoi(arg());else if(a=="--sports-delta"){deltaX=std::stoi(arg());deltaY=std::stoi(arg());}else if(a=="--aim"){aimX=std::stoi(arg());aimY=std::stoi(arg());}else if(a=="--trigger")trigger=true;else if(a=="--pal")standard=1;else if(a=="--ntsc")standard=0;else if(a=="--rgb-output"){auto m=arg();if(m=="linear")rgbOutput=0;else if(m=="measured")rgbOutput=1;else throw std::runtime_error("Unknown RGB output mode");}else if(a=="--sms1")model=0;else if(a=="--sms2")model=1;else if(a=="--japan")region=1;else if(a=="--export")region=0;else if(a=="--rapid-fire")rapid=std::stoi(arg());else if(a=="--vdp-bus"){auto m=arg();if(m=="immediate")vdpBus=0;else if(m=="experimental")vdpBus=1;else throw std::runtime_error("Unknown VDP bus mode");}else if(a=="--fm"){auto m=arg();if(m=="off")fm=0;else if(m=="japanese")fm=1;else if(m=="markiii")fm=2;else throw std::runtime_error("Unknown FM mode");}else if(a=="--mapper"){auto m=arg();if(m=="auto")mapper=-1;else if(m=="sega")mapper=0;else if(m=="codemasters")mapper=1;else if(m=="korean")mapper=2;else if(m=="msx")mapper=3;else if(m=="nemesis")mapper=4;else if(m=="fourpak")mapper=5;else if(m=="janggun")mapper=6;else if(m=="linear")mapper=7;else throw std::runtime_error("Unknown mapper");}else if(a=="--help"){std::cout<<"CipherSMS_Portable [--headless] [--frames N] [--pal|--ntsc] [--sms1|--sms2] [--rgb-output linear|measured] [--japan|--export] [--fm off|japanese|markiii] [--rapid-fire 0..15] [--vdp-bus immediate|experimental] [--mapper auto|sega|codemasters|korean|msx|nemesis|fourpak|janggun|linear] [--bios FILE] [--card FILE] [--expansion FILE] [--screenshot FILE.ppm] [--audio] [--wav FILE.wav] [--sram FILE.sav|--no-sram] [--light-phaser 1|2] [--aim X Y] [--trigger] [--paddle 1|2|--sports-pad 1|2|--sports-absolute 1|2] [--paddle-position 0..255] [--sports-delta DX DY] [ROM.sms|ROM.zip]\nX11: arrows, Z/X, Enter hardware pause, F2 reset, F3 host pause, Esc exit; mouse aim / left button with Light Phaser; --audio enables optional SDL2 runtime playback; --wav captures exact PCM. Bare output filenames use the user data directory. ROM SRAM defaults to Saves/; --no-sram disables persistence.\n";return 0;}else if(!a.empty()&&a[0]!='-'&&rom.empty())rom=a;else throw std::runtime_error("Unknown argument: "+a);}
    if(frames<0||(rom.empty()&&bios.empty()&&card.empty()&&expansion.empty()))throw std::runtime_error("Supply a ROM, BIOS or optional media and nonnegative frame limit; see --help");if(noSram&&!sramPath.empty())throw std::runtime_error("--sram and --no-sram are mutually exclusive");
    const auto root=smsui::dataRoot();
    const bool automaticSram=!noSram&&sramPath.empty()&&!rom.empty();
    if(automaticSram){const auto id=smsui::identity(rom);if(id.empty())throw std::runtime_error("Cannot read ROM for SRAM identity");sramPath=(root/"Saves"/(id+".sav")).string();}
    else sramPath=smsui::namedOutput(root,"Saves",sramPath).string();
    shot=smsui::namedOutput(root,"Screenshots",shot).string();wavPath=smsui::namedOutput(root,"Audio",wavPath).string();
    validatePaths(rom,bios,card,expansion,shot,wavPath,sramPath);
    for(const auto& path:{shot,wavPath,sramPath})if(!path.empty())smsui::ensureDirectory(std::filesystem::path(path).parent_path());if(gunPort<0&&(aimX!=-1||aimY!=-1||trigger))throw std::runtime_error("--aim/--trigger requires --light-phaser");Handle h(ciphersms_create(),ciphersms_destroy);if(!h)throw std::bad_alloc();char err[512]{};ciphersms_set_video_standard(h.get(),standard);ciphersms_set_vdp_model(h.get(),model);ciphersms_set_rgb_output(h.get(),rgbOutput);ciphersms_set_region(h.get(),region);ciphersms_set_vdp_bus_mode(h.get(),vdpBus);if(!ciphersms_set_fm_mode(h.get(),fm))throw std::runtime_error("FM configuration failed");ciphersms_set_mapper(h.get(),mapper);if(!bios.empty()&&!ciphersms_load_bios(h.get(),bios.c_str(),err,sizeof err))throw std::runtime_error(err);if(!rom.empty()&&!ciphersms_load_rom(h.get(),rom.c_str(),err,sizeof err))throw std::runtime_error(err);if(!card.empty()&&!ciphersms_load_media(h.get(),0,card.c_str(),err,sizeof err))throw std::runtime_error(err);if(!expansion.empty()&&!ciphersms_load_media(h.get(),1,expansion.c_str(),err,sizeof err))throw std::runtime_error(err);if(automaticSram&&!std::filesystem::exists(sramPath)){
        const auto legacy=root/"saves"/(std::filesystem::path(rom).filename().string()+".sav");
        validatePaths(rom,bios,card,expansion,shot,wavPath,legacy.string());
        loadSram(h.get(),legacy.string());
    }else loadSram(h.get(),sramPath);if(gunPort>=0){ciphersms_set_light_phaser(h.get(),gunPort,1);if(!ciphersms_set_light_phaser_aim(h.get(),gunPort,aimX,aimY,trigger))throw std::runtime_error("Invalid Light Phaser aim");}if(analogPort>=0){if(analogPort==gunPort)throw std::runtime_error("Two devices selected for same port");if(!ciphersms_set_analog_device(h.get(),analogPort,analogDevice))throw std::runtime_error("Invalid analog controller");if(analogDevice==1){if(paddlePosition<0||paddlePosition>255||!ciphersms_set_paddle_position(h.get(),analogPort,unsigned(paddlePosition)))throw std::runtime_error("Invalid paddle position");}else if(!ciphersms_move_sports_pad(h.get(),analogPort,deltaX,deltaY))throw std::runtime_error("Invalid Sports Pad input");}if(rapid<0||!ciphersms_set_rapid_fire(h.get(),unsigned(rapid)))throw std::runtime_error("Rapid-fire mask requires --japan and 0..15");if(headless&&liveAudio)throw std::runtime_error("--audio requires X11 mode; use --wav for headless capture");LiveAudio live(liveAudio);WavWriter wav(wavPath);int completed=0;if(headless){if(!frames)frames=1200;for(;completed<frames;++completed){if(!ciphersms_run_frame(h.get()))throw std::runtime_error("Core stopped");drain(h.get(),wav,live);}}else{
#ifdef CIPHERSMS_X11
    completed=gui(h.get(),frames,wav,live,gunPort,analogPort,analogDevice);
#else
    throw std::runtime_error("X11 not built; use --headless");
#endif
    }wav.finish();saveSram(h.get(),sramPath);if(!shot.empty())ppm(h.get(),shot);ciphersms_cpu_state cpu{};ciphersms_get_cpu_state(h.get(),&cpu);std::cout<<"frames="<<completed<<" mapper="<<ciphersms_get_mapper(h.get())<<" standard="<<ciphersms_get_video_standard(h.get())<<" vdp="<<ciphersms_get_vdp_model(h.get())<<" region="<<ciphersms_get_region(h.get())<<" fm="<<ciphersms_get_fm_mode(h.get())<<" vdp_bus="<<ciphersms_get_vdp_bus_mode(h.get())<<" overruns="<<ciphersms_get_vdp_bus_overruns(h.get())<<" shutter="<<ciphersms_get_segascope_eye(h.get())<<" live_samples="<<live.submittedSamples()<<" live_discarded_bytes="<<live.discardedBytes()<<" fault="<<int(cpu.faulted)<<"\n";return cpu.faulted||(frames&&completed!=frames)?1:0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
