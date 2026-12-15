    bool isGroup(int id){return (id>=GroupSpeed&&id<=GroupP2)||id==GroupRecord||id==GroupTas||id==GroupCheats;}
    void buildMenus(){menus={
      {"File",{{Open,"Open ROM..."},{Bios,"Import SMS BIOS..."},{Card,"Mount card..."},{Expansion,"Mount expansion..."},{EjectCard,"Eject card"},{EjectExpansion,"Eject expansion"},{Quit,"Quit"}}},
      {"Emulation",{{Pause,"Pause / resume"},{Reset,"Reset"},{Save,"Save state"},{Load,"Load state"},{GroupSlot,"Save state slot"},{GroupSpeed,"Speed"}}},
      {"View",{{Window,"Windowed"},{Full,"Fullscreen"},{Stretch,"Fullscreen (stretched)"},{StatusToggle,"Show status bar"},{MeasuredRGB,"Measured VDP RGB"},{Shot,"Screenshot"}}},
      {"Settings",{{Hardware,"Preferences..."},{Input,"Controller configuration..."},{GroupP1,"Port 1"},{GroupP2,"Port 2"},{Mute,"Mute"},{GroupAudio,"PSG / FM channels"}}},
      {"Tools",{{GroupRecord,"Video recording"},{GroupTas,"TAS recording / playback"},{GroupCheats,"Cheats"},{Genie,"Game Genie encoder / decoder..."}}},
      {"Help",{{Shortcuts,"Keyboard shortcuts"},{About,"About CipherSMS"}}}};}
    std::vector<std::pair<int,std::string>> subItems(int id){switch(id){
      case GroupSpeed:return {{Speed100,"100%"},{Speed50,"50%"},{Speed25,"25%"}};
      case GroupSlot:return {{Slot1,"Slot 1"},{Slot2,"Slot 2"},{Slot3,"Slot 3"},{Slot4,"Slot 4"},{Slot5,"Slot 5"}};
      case GroupAudio:return {{Audio1,"PSG tone 1"},{Audio2,"PSG tone 2"},{Audio3,"PSG tone 3"},{AudioNoise,"PSG noise"},{AudioFM,"FM output"},{AcCoupledAudio,"AC-coupled playback (experimental)"}};
      case GroupP1:case GroupP2:{int p=id==GroupP2;int base=DeviceBase+p*5;return {{Port1+p,"Connected"},{base,"Standard controller"},{base+1,"Light Phaser"},{base+2,"Paddle"},{base+3,"Sports Pad (relative)"},{base+4,"Sports Pad (absolute)"}};}
      case GroupRecord:return {{Record,"Start recording"},{StopRec,"Stop recording"},{RecordToast,"Recording notification"},{RecordTimer,"Recording timer"},{CustomAVI,"Choose output folder..."},{DefaultAVI,"Restore default output folder"}};
      case GroupTas:return {{TasStart,"Record inputs"},{TasStop,"Stop recording inputs"},{TasPlay,"Replay recorded inputs"},{TasStopPlay,"Stop playback"},{TasReset,"Reset before recording"}};
      case GroupCheats:return {{Cheats,"Configure cheat codes..."},{EnableCheats,"Enable cheats"},{Genie,"Game Genie encoder / decoder..."}};
      default:return {};}}
