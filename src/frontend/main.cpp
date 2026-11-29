#include "ciphersms/ciphersms.h"
#include <memory>
#include <stdexcept>
#include <gtk/gtk.h>
#include <gdk/gdkkeysyms.h>
#include <SDL.h>
#include <algorithm>
#include <cstdint>
#include <vector>
#include <array>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>

namespace fs=std::filesystem;


namespace {
constexpr int Actions=7;
const char* const names[Actions]={"Up","Down","Left","Right","Button 1","Button 2","Pause / Start"};
const char* const iniNames[Actions]={"up","down","left","right","button1","button2","pause"};

struct Binding { guint key; int gamepad; };
using Bindings=std::array<Binding,Actions>;

Bindings defaults() {
    return {{{GDK_KEY_Up,SDL_CONTROLLER_BUTTON_DPAD_UP},
             {GDK_KEY_Down,SDL_CONTROLLER_BUTTON_DPAD_DOWN},
             {GDK_KEY_Left,SDL_CONTROLLER_BUTTON_DPAD_LEFT},
             {GDK_KEY_Right,SDL_CONTROLLER_BUTTON_DPAD_RIGHT},
             {GDK_KEY_z,SDL_CONTROLLER_BUTTON_A},
             {GDK_KEY_x,SDL_CONTROLLER_BUTTON_B},
             {GDK_KEY_p,SDL_CONTROLLER_BUTTON_START}}};
}

fs::path configFile() {
    return fs::path(g_get_user_config_dir())/"HodgkinsStudios"/"CipherSMS"/"input.ini";
}
fs::path biosFile() {
    return fs::path(g_get_user_data_dir())/"HodgkinsStudios"/"CipherSMS"/"BIOS"/"sms_bios.bin";
}

std::string keyName(guint key) {
    const gchar* v=gdk_keyval_name(key);
    return v?v:"Unknown";
}
std::string gamepadName(int button) {
    if (button<0 || button>=SDL_CONTROLLER_BUTTON_MAX) return "Unknown";
    const char* s=SDL_GameControllerGetStringForButton(static_cast<SDL_GameControllerButton>(button));
    return s?s:"Unknown";
}

Bindings loadBindings() {
    auto b=defaults();
    GKeyFile* ini=g_key_file_new();
    auto file=configFile().string();
    if (g_key_file_load_from_file(ini,file.c_str(),G_KEY_FILE_NONE,nullptr)) {
        for (int i=0;i<Actions;++i) {
            std::string k=std::string(iniNames[i])+"_key";
            std::string p=std::string(iniNames[i])+"_pad";
            if (g_key_file_has_key(ini,"bindings",k.c_str(),nullptr)) {
                gint v=g_key_file_get_integer(ini,"bindings",k.c_str(),nullptr);
                if (v>0 && v<=0x10ffff) b[i].key=static_cast<guint>(v);
            }
            if (g_key_file_has_key(ini,"bindings",p.c_str(),nullptr)) {
                gint v=g_key_file_get_integer(ini,"bindings",p.c_str(),nullptr);
                if (v>=0 && v<SDL_CONTROLLER_BUTTON_MAX) b[i].gamepad=v;
            }
        }
    }
    g_key_file_unref(ini);
    return b;
}

bool saveBindings(const Bindings& b,std::string& error) {
    GKeyFile* ini=g_key_file_new();
    for (int i=0;i<Actions;++i) {
        const std::string k=std::string(iniNames[i])+"_key";
        const std::string p=std::string(iniNames[i])+"_pad";
        g_key_file_set_integer(ini,"bindings",k.c_str(),static_cast<gint>(b[i].key));
        g_key_file_set_integer(ini,"bindings",p.c_str(),b[i].gamepad);
    }
    gsize length=0;
    gchar* content=g_key_file_to_data(ini,&length,nullptr);
    bool ok=false;
    try {
        fs::create_directories(configFile().parent_path());
        GError* gerror=nullptr;
        auto file=configFile().string();
        ok=g_file_set_contents(file.c_str(),content,static_cast<gssize>(length),&gerror);
        if (gerror) { error=gerror->message;g_error_free(gerror); }
    } catch (const std::exception& ex) { error=ex.what(); }
    g_free(content);
    g_key_file_unref(ini);
    return ok;
}

class App {
public:
    void start() {
        if(!machine_) throw std::runtime_error("Could not allocate CipherSMS core");
        if(ciphersms_abi_version()!=CIPHERSMS_ABI_VERSION) throw std::runtime_error("Core ABI mismatch");
        active_=loadBindings();
        if (SDL_Init(SDL_INIT_GAMECONTROLLER|SDL_INIT_JOYSTICK|SDL_INIT_EVENTS|SDL_INIT_AUDIO)!=0) {
            // Keyboard functionality remains usable when SDL initialization fails.
            g_warning("SDL gamepad unavailable: %s",SDL_GetError());
        } else {
            sdlReady_=true;
            SDL_GameControllerEventState(SDL_ENABLE);
            updateController();
        }
        if(sdlReady_){
            SDL_AudioSpec requested{};
            requested.freq=44100;requested.format=AUDIO_S16SYS;requested.channels=1;requested.samples=1024;
            audioDevice_=SDL_OpenAudioDevice(nullptr,0,&requested,nullptr,0);
            if(audioDevice_)SDL_PauseAudioDevice(audioDevice_,0);
            else g_warning("Audio unavailable: %s",SDL_GetError());
        }
        window_=gtk_window_new(GTK_WINDOW_TOPLEVEL);
        gtk_window_set_title(GTK_WINDOW(window_),"CipherSMS v0.2 — Sega Master System");
        gtk_window_set_default_size(GTK_WINDOW(window_),880,680);
        gtk_window_set_position(GTK_WINDOW(window_),GTK_WIN_POS_CENTER);
        g_signal_connect(window_,"destroy",G_CALLBACK(gtk_main_quit),nullptr);
        g_signal_connect(window_,"key-press-event",G_CALLBACK(keyPressed),this);
        g_signal_connect(window_,"key-release-event",G_CALLBACK(keyReleased),this);

        GtkWidget* vertical=gtk_box_new(GTK_ORIENTATION_VERTICAL,0);
        gtk_container_add(GTK_CONTAINER(window_),vertical);
        GtkWidget* menuBar=gtk_menu_bar_new();
        gtk_box_pack_start(GTK_BOX(vertical),menuBar,FALSE,FALSE,0);
        GtkWidget* fileRoot=gtk_menu_item_new_with_label("File");
        GtkWidget* configRoot=gtk_menu_item_new_with_label("Config");
        gtk_menu_shell_append(GTK_MENU_SHELL(menuBar),fileRoot);
        gtk_menu_shell_append(GTK_MENU_SHELL(menuBar),configRoot);
        GtkWidget* fileMenu=gtk_menu_new();
        GtkWidget* configMenu=gtk_menu_new();
        gtk_menu_item_set_submenu(GTK_MENU_ITEM(fileRoot),fileMenu);
        gtk_menu_item_set_submenu(GTK_MENU_ITEM(configRoot),configMenu);
        addMenu(fileMenu,"Load Sega Master System ROM",romSelected);
        addMenu(fileMenu,"Load SMS BIOS",biosSelected);
        addMenu(fileMenu,"Reset",resetSelected);
        addMenu(fileMenu,"Exit",exitSelected);
        addMenu(configMenu,"Input",inputSelected);
        GtkWidget* fmRoot=gtk_menu_item_new_with_label("FM audio hardware (resets system)");
        GtkWidget* fmMenu=gtk_menu_new();
        gtk_menu_item_set_submenu(GTK_MENU_ITEM(fmRoot),fmMenu);
        gtk_menu_shell_append(GTK_MENU_SHELL(configMenu),fmRoot);
        addMenu(fmMenu,"Off (PSG only)",fmOffSelected);
        addMenu(fmMenu,"Japanese Master System YM2413",fmJapaneseSelected);
        addMenu(fmMenu,"Mark III FM Sound Unit",fmMarkIIISelected);

        GtkWidget* screen=gtk_drawing_area_new();
        screen_=screen;
        gtk_widget_set_hexpand(screen,TRUE);
        gtk_widget_set_vexpand(screen,TRUE);
        gtk_box_pack_start(GTK_BOX(vertical),screen,TRUE,TRUE,0);
        g_signal_connect(screen,"draw",G_CALLBACK(drawVideo),this);
        gtk_widget_show_all(window_);
        g_timeout_add(16,tick,this);
    }
    ~App() {
        saveCurrentSram();
        if (controller_) SDL_GameControllerClose(controller_);
        if(audioDevice_)SDL_CloseAudioDevice(audioDevice_);
        if (sdlReady_) SDL_Quit();
    }
private:
    struct CoreDeleter{void operator()(ciphersms_handle* p)const{ciphersms_destroy(p);}};
    std::unique_ptr<ciphersms_handle,CoreDeleter> machine_{ciphersms_create()};
    GtkWidget* window_=nullptr;
    GtkWidget* inputDialog_=nullptr;
    SDL_GameController* controller_=nullptr;
    SDL_AudioDeviceID audioDevice_=0;
    fs::path loadedRom_;
    GtkWidget* screen_=nullptr;
    gint64 lastFrameUs_=0;
    std::array<std::int16_t,2048> audioScratch_{};
    bool sdlReady_=false;
    Bindings active_=defaults();
    Bindings working_=defaults();
    std::array<GtkWidget*,Actions> keyButtons_{};
    std::array<GtkWidget*,Actions> padButtons_{};
    int captureAction_=-1;
    bool captureGamepad_=false;

    using Callback=void (*)(GtkMenuItem*,gpointer);
    void addMenu(GtkWidget* menu,const char* label,Callback callback) {
        GtkWidget* item=gtk_menu_item_new_with_label(label);
        g_signal_connect(item,"activate",G_CALLBACK(callback),this);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu),item);
    }
    static gboolean drawVideo(GtkWidget* widget,cairo_t* cr,gpointer context) {
        auto& app=*static_cast<App*>(context);
        cairo_set_source_rgb(cr,0,0,0);
        cairo_paint(cr);
        uint32_t width=0,height=0;
        const uint32_t* pixels=ciphersms_framebuffer(app.machine_.get(),&width,&height);
        if(!pixels||!width||!height)return FALSE;
        const int w=gtk_widget_get_allocated_width(widget);
        const int h=gtk_widget_get_allocated_height(widget);
        const double scale=std::min(double(w)/width,double(h)/height);
        if(scale<=0)return FALSE;
        const double left=(w-width*scale)*0.5,top=(h-height*scale)*0.5;
        auto* image=cairo_image_surface_create_for_data(
             reinterpret_cast<unsigned char*>(const_cast<uint32_t*>(pixels)),
             CAIRO_FORMAT_ARGB32,int(width),int(height),int(width*4));
        if(cairo_surface_status(image)==CAIRO_STATUS_SUCCESS){
            cairo_save(cr);
            cairo_translate(cr,left,top);
            cairo_scale(cr,scale,scale);
            cairo_set_source_surface(cr,image,0,0);
            cairo_pattern_set_filter(cairo_get_source(cr),CAIRO_FILTER_NEAREST);
            cairo_rectangle(cr,0,0,width,height);
            cairo_fill(cr);
            cairo_restore(cr);
        }
        cairo_surface_destroy(image);
        return FALSE;
    }
    void errorDialog(const std::string& message) {
        GtkWidget* d=gtk_message_dialog_new(GTK_WINDOW(window_),GTK_DIALOG_MODAL,
              GTK_MESSAGE_ERROR,GTK_BUTTONS_CLOSE,"%s",message.c_str());
        gtk_dialog_run(GTK_DIALOG(d));
        gtk_widget_destroy(d);
    }
    static fs::path chooseFile(GtkWindow* parent,const char* title,bool rom) {
        GtkFileChooserNative* native=gtk_file_chooser_native_new(title,parent,
                GTK_FILE_CHOOSER_ACTION_OPEN,"Open","Cancel");
        if (rom) {
            GtkFileFilter* images=gtk_file_filter_new();
            gtk_file_filter_set_name(images,"Master System ROMs (*.sms, *.bin, *.rom, *.zip)");
            for (const char* ext:{"*.sms","*.SMS","*.bin","*.BIN","*.rom","*.ROM","*.zip","*.ZIP"})
                gtk_file_filter_add_pattern(images,ext);
            gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(native),images);
            GtkFileFilter* all=gtk_file_filter_new();
            gtk_file_filter_set_name(all,"All files");
            gtk_file_filter_add_pattern(all,"*");
            gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(native),all);
        }
        fs::path file;
        if (gtk_native_dialog_run(GTK_NATIVE_DIALOG(native))==GTK_RESPONSE_ACCEPT) {
            gchar* name=gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(native));
            if (name) { file=fs::u8path(name);g_free(name); }
        }
        g_object_unref(native);
        return file;
    }
    static fs::path sramFileFor(const fs::path& rom){
        // Storage is tied to ROM filename, not the original directory.
        std::string filename=rom.filename().string();
        for(char& c:filename)if(c=='/' || c=='\\' || c==':' || c=='?' || c=='*')c='_';
        return fs::path(g_get_user_data_dir())/"HodgkinsStudios"/"CipherSMS"/"saves"/(filename+".sav");
    }
    void saveCurrentSram(){
        if(loadedRom_.empty())return;
        try{
            std::vector<std::uint8_t> bytes(ciphersms_sram_size(machine_.get()));
            if(bytes.empty() || ciphersms_copy_sram(machine_.get(),bytes.data(),bytes.size())!=bytes.size())return;
            const auto dest=sramFileFor(loadedRom_);
            fs::create_directories(dest.parent_path());
            auto tmp=dest;tmp+=".tmp";
            {std::ofstream out(tmp,std::ios::binary|std::ios::trunc);
             if(!out)throw std::runtime_error("Unable to open SRAM save file");
             out.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
             if(!out)throw std::runtime_error("Unable to write SRAM save file");}
            fs::rename(tmp,dest);
        }catch(const std::exception& ex){g_warning("SRAM save failed: %s",ex.what());}
    }
    void loadCurrentSram(){
        if(loadedRom_.empty())return;
        try{
            const auto file=sramFileFor(loadedRom_);
            if(!fs::exists(file))return;
            const auto sz=ciphersms_sram_size(machine_.get());
            if(fs::file_size(file)!=sz){g_warning("Ignoring wrong-size SRAM file");return;}
            std::vector<std::uint8_t> bytes(sz);
            std::ifstream in(file,std::ios::binary);
            if(!in.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(sz)))throw std::runtime_error("Incomplete SRAM read");
            if(!ciphersms_import_sram(machine_.get(),bytes.data(),bytes.size()))throw std::runtime_error("Core rejected SRAM");
        }catch(const std::exception& ex){g_warning("SRAM restore failed: %s",ex.what());}
    }
    static void romSelected(GtkMenuItem*,gpointer data) {
        auto& a=*static_cast<App*>(data);
        auto file=chooseFile(GTK_WINDOW(a.window_),"Load Sega Master System ROM",true);
        if (file.empty()) return;
        char error[512]{};
        a.saveCurrentSram();
        if (!ciphersms_load_rom(a.machine_.get(),file.string().c_str(),error,sizeof(error))) a.errorDialog(std::string("Could not load ROM: ")+error);
        else {
            a.loadedRom_=file;
            a.loadCurrentSram();
            if(a.audioDevice_)SDL_ClearQueuedAudio(a.audioDevice_);
            const std::string title="CipherSMS v0.2 — "+file.filename().string();
            gtk_window_set_title(GTK_WINDOW(a.window_),title.c_str());
        }
    }
    static void biosSelected(GtkMenuItem*,gpointer data) {
        auto& a=*static_cast<App*>(data);
        auto file=chooseFile(GTK_WINDOW(a.window_),"Load SMS BIOS",false);
        if (file.empty()) return;
        try {
            char error[512]{};
            auto validate=std::unique_ptr<ciphersms_handle,CoreDeleter>(ciphersms_create());
            if (!validate || !ciphersms_load_bios(validate.get(),file.string().c_str(),error,sizeof(error))) { a.errorDialog(std::string("Invalid BIOS file: ")+error);return; }
            const auto target=biosFile();
            fs::create_directories(target.parent_path());
            if (!fs::exists(target) || !fs::equivalent(file,target)) {
                auto temporary=target;
                temporary += ".tmp";
                fs::copy_file(file,temporary,fs::copy_options::overwrite_existing);
                fs::rename(temporary,target);
            }
            if (!ciphersms_load_bios(a.machine_.get(),target.string().c_str(),error,sizeof(error))) a.errorDialog(std::string("Could not load copied BIOS: ")+error);
        } catch (const std::exception& ex) { a.errorDialog(std::string("BIOS import failed: ")+ex.what()); }
    }
    static void changeFmMode(gpointer data,int mode){
        auto& a=*static_cast<App*>(data);a.saveCurrentSram();
        if(!ciphersms_set_fm_mode(a.machine_.get(),mode)){a.errorDialog("Could not configure FM audio");return;}
        if(a.audioDevice_)SDL_ClearQueuedAudio(a.audioDevice_);
        if(a.screen_)gtk_widget_queue_draw(a.screen_);
    }
    static void fmOffSelected(GtkMenuItem*,gpointer data){changeFmMode(data,0);}
    static void fmJapaneseSelected(GtkMenuItem*,gpointer data){changeFmMode(data,1);}
    static void fmMarkIIISelected(GtkMenuItem*,gpointer data){changeFmMode(data,2);}
    static void resetSelected(GtkMenuItem*,gpointer data) {
        auto& a=*static_cast<App*>(data);
        ciphersms_reset(a.machine_.get());
        if(a.audioDevice_)SDL_ClearQueuedAudio(a.audioDevice_);
        if(a.screen_)gtk_widget_queue_draw(a.screen_);
    }
    static void exitSelected(GtkMenuItem*,gpointer data) {
        gtk_widget_destroy(static_cast<App*>(data)->window_);
    }
    static void inputSelected(GtkMenuItem*,gpointer data) {
        static_cast<App*>(data)->showInputDialog();
    }
    void updateButtons() {
        for (int i=0;i<Actions;++i) {
            if (keyButtons_[i]) {
                std::string t=keyName(working_[i].key);
                if (captureAction_==i && !captureGamepad_) t="Press a key…";
                gtk_button_set_label(GTK_BUTTON(keyButtons_[i]),t.c_str());
            }
            if (padButtons_[i]) {
                std::string t=gamepadName(working_[i].gamepad);
                if (captureAction_==i && captureGamepad_) t="Press gamepad button…";
                gtk_button_set_label(GTK_BUTTON(padButtons_[i]),t.c_str());
            }
        }
    }
    static void bindingClicked(GtkButton* button,gpointer data) {
        auto& a=*static_cast<App*>(data);
        a.captureAction_=GPOINTER_TO_INT(g_object_get_data(G_OBJECT(button),"action-index"));
        a.captureGamepad_=GPOINTER_TO_INT(g_object_get_data(G_OBJECT(button),"is-pad"))!=0;
        a.updateButtons();
    }
    static gboolean captureKey(GtkWidget*,GdkEventKey* event,gpointer data) {
        auto& a=*static_cast<App*>(data);
        if (a.captureAction_<0 || a.captureGamepad_) return FALSE;
        if (event->keyval==GDK_KEY_Escape) {
            a.captureAction_=-1;a.updateButtons();return TRUE;
        }
        // Key values are GDK symbolic codes, not hardware scan codes.
        a.working_[a.captureAction_].key=gdk_keyval_to_lower(event->keyval);
        a.captureAction_=-1;
        a.updateButtons();
        return TRUE;
    }
    void showInputDialog() {
        if (inputDialog_) return;
        ciphersms_set_paused(machine_.get(),1);
        working_=active_;
        captureAction_=-1;
        inputDialog_=gtk_dialog_new_with_buttons("Input — CipherSMS",GTK_WINDOW(window_),
                 GTK_DIALOG_MODAL,"Reset",1,"Save",2,"Return",GTK_RESPONSE_CLOSE,nullptr);
        gtk_window_set_default_size(GTK_WINDOW(inputDialog_),610,440);
        g_signal_connect(inputDialog_,"key-press-event",G_CALLBACK(captureKey),this);
        GtkWidget* area=gtk_dialog_get_content_area(GTK_DIALOG(inputDialog_));
        gtk_container_set_border_width(GTK_CONTAINER(area),16);
        GtkWidget* label=gtk_label_new("Select a binding, then press the keyboard key or gamepad button. Escape cancels capture.");
        gtk_label_set_line_wrap(GTK_LABEL(label),TRUE);
        gtk_box_pack_start(GTK_BOX(area),label,FALSE,FALSE,8);
        GtkWidget* grid=gtk_grid_new();
        gtk_grid_set_row_spacing(GTK_GRID(grid),8);
        gtk_grid_set_column_spacing(GTK_GRID(grid),14);
        gtk_box_pack_start(GTK_BOX(area),grid,TRUE,TRUE,8);
        gtk_grid_attach(GTK_GRID(grid),gtk_label_new("Action"),0,0,1,1);
        gtk_grid_attach(GTK_GRID(grid),gtk_label_new("Keyboard"),1,0,1,1);
        gtk_grid_attach(GTK_GRID(grid),gtk_label_new("Gamepad"),2,0,1,1);
        for (int i=0;i<Actions;++i) {
            auto* t=gtk_label_new(names[i]);
            gtk_widget_set_halign(t,GTK_ALIGN_START);
            gtk_grid_attach(GTK_GRID(grid),t,0,i+1,1,1);
            keyButtons_[i]=gtk_button_new();
            padButtons_[i]=gtk_button_new();
            gtk_widget_set_size_request(keyButtons_[i],145,-1);
            gtk_widget_set_size_request(padButtons_[i],145,-1);
            g_object_set_data(G_OBJECT(keyButtons_[i]),"action-index",GINT_TO_POINTER(i));
            g_object_set_data(G_OBJECT(keyButtons_[i]),"is-pad",GINT_TO_POINTER(0));
            g_object_set_data(G_OBJECT(padButtons_[i]),"action-index",GINT_TO_POINTER(i));
            g_object_set_data(G_OBJECT(padButtons_[i]),"is-pad",GINT_TO_POINTER(1));
            g_signal_connect(keyButtons_[i],"clicked",G_CALLBACK(bindingClicked),this);
            g_signal_connect(padButtons_[i],"clicked",G_CALLBACK(bindingClicked),this);
            gtk_grid_attach(GTK_GRID(grid),keyButtons_[i],1,i+1,1,1);
            gtk_grid_attach(GTK_GRID(grid),padButtons_[i],2,i+1,1,1);
        }
        updateButtons();
        gtk_widget_show_all(inputDialog_);
        while (true) {
            const gint response=gtk_dialog_run(GTK_DIALOG(inputDialog_));
            captureAction_=-1;
            if (response==1) {
                working_=defaults();
                updateButtons();
            } else if (response==2) {
                active_=working_;
                std::string error;
                if (!saveBindings(active_,error)) errorDialog("Could not save bindings: "+error);
                updateButtons();
            } else {
                active_=working_; // Return applies changes but does not save.
                break;
            }
        }
        gtk_widget_destroy(inputDialog_);
        inputDialog_=nullptr;
        keyButtons_.fill(nullptr);padButtons_.fill(nullptr);
        ciphersms_set_paused(machine_.get(),0);
    }
    void updateController() {
        if (!sdlReady_) return;
        if (controller_ && SDL_GameControllerGetAttached(controller_)) return;
        ciphersms_clear_inputs(machine_.get()); // never carry held buttons across device changes
        if (controller_) { SDL_GameControllerClose(controller_);controller_=nullptr; }
        for (int i=0;i<SDL_NumJoysticks();++i) {
            if (SDL_IsGameController(i) && (controller_=SDL_GameControllerOpen(i))) break;
        }
    }
    static gboolean tick(gpointer userdata) {
        auto& a=*static_cast<App*>(userdata);
        if (a.sdlReady_) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type==SDL_CONTROLLERDEVICEADDED || event.type==SDL_CONTROLLERDEVICEREMOVED)
                    a.updateController();
                if (event.type==SDL_CONTROLLERBUTTONDOWN || event.type==SDL_CONTROLLERBUTTONUP) {
                    if (!a.controller_ ||
                        event.cbutton.which!=SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(a.controller_))) continue;
                    if (a.inputDialog_ && a.captureAction_>=0 && a.captureGamepad_ &&
                            event.type==SDL_CONTROLLERBUTTONDOWN && event.cbutton.button<SDL_CONTROLLER_BUTTON_MAX) {
                        a.working_[a.captureAction_].gamepad=event.cbutton.button;
                        a.captureAction_=-1;
                        a.updateButtons();
                    } else if (!a.inputDialog_) {
                        a.setInputFromGamepad(event.cbutton.button,event.type==SDL_CONTROLLERBUTTONDOWN);
                    }
                }
            }
        }
        // Fixed-rate host presentation. Never spin unlimited catch-up on a slow laptop.
        const gint64 now=g_get_monotonic_time();
        const gint64 frameUs=ciphersms_get_video_standard(a.machine_.get())==CIPHERSMS_PAL?20120:16688;
        if(a.lastFrameUs_==0)a.lastFrameUs_=now-frameUs;
        int frames=0;
        while(now-a.lastFrameUs_>=frameUs && frames<2){
            a.lastFrameUs_+=frameUs;
            ++frames;
            if(ciphersms_get_paused(a.machine_.get()) || !ciphersms_supports_playback(a.machine_.get()))continue;
            if(ciphersms_run_frame(a.machine_.get()))gtk_widget_queue_draw(a.screen_);
            // Audio is generated by the core. Queue only bounded latency.
            while(ciphersms_audio_available(a.machine_.get())){
                const auto samples=ciphersms_read_audio(a.machine_.get(),a.audioScratch_.data(),a.audioScratch_.size());
                if(!samples)break;
                if(a.audioDevice_ && SDL_GetQueuedAudioSize(a.audioDevice_)<16384){
                    SDL_QueueAudio(a.audioDevice_,a.audioScratch_.data(),Uint32(samples*sizeof(std::int16_t)));
                }
            }
        }
        if(frames==2 && now-a.lastFrameUs_>50000)a.lastFrameUs_=now;
        return G_SOURCE_CONTINUE;
    }
    void setAction(int action,bool pressed) {
        ciphersms_set_button(machine_.get(),action,pressed);
    }
    void setInputFromGamepad(int key,bool pressed) {
        for (int i=0;i<Actions;++i) if (active_[i].gamepad==key) setAction(i,pressed);
    }
    void setInputFromKeyboard(guint key,bool pressed) {
        if (controller_ || inputDialog_) return; // live auto switch to connected controller
        guint lower=gdk_keyval_to_lower(key);
        for (int i=0;i<Actions;++i) if (active_[i].key==lower) setAction(i,pressed);
    }
    static gboolean keyPressed(GtkWidget*,GdkEventKey* event,gpointer data) {
        static_cast<App*>(data)->setInputFromKeyboard(event->keyval,true);
        return FALSE;
    }
    static gboolean keyReleased(GtkWidget*,GdkEventKey* event,gpointer data) {
        static_cast<App*>(data)->setInputFromKeyboard(event->keyval,false);
        return FALSE;
    }
public:
    void restoreBios() {
        if (!fs::exists(biosFile())) return;
        char error[512]{};
        if (!ciphersms_load_bios(machine_.get(),biosFile().string().c_str(),error,sizeof(error))) g_warning("Persisted BIOS failed to load: %s",error);
    }
};
} // namespace

int main(int argc,char** argv) {
    gtk_init(&argc,&argv);
    App app;
    app.restoreBios();
    app.start();
    gtk_main();
    return 0;
}
