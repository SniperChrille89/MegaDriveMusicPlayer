#include "hardware/sonic1_sound_entry.h"
#include "hardware/rom_engine_selector.h"
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commdlg.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <commctrl.h>
#include <array>
#include <atomic>
#include <thread>
#include <mutex>
#include <vector>
#include <string>
#include <fstream>
#include <filesystem>
#include <iterator>
#include <cstring>
#include <memory>
#include <future>
#include <chrono>
#include <algorithm>
#include <map>
#include <cmath>
#ifdef MDA_ROM_AUDIO_ENABLED
#include "hardware/rom_audio.h"
#include "hardware/stem_export.h"
#include "hardware/fade_transition.h"
#endif
#include "engine.h"
#include "hardware/rom_catalog.h"
#include "hardware/sfx_dispatch.h"
#include "hardware/rom_refill.h"
#include "hardware/sonic_driver_image.h"
#include "hardware/stereo_mono.h"
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "comctl32.lib")

struct Song {std::wstring path, title; bool fromRom=false; uint8_t musicId=0;};
static HWND windowHandle{}, listHandle{}, sfxListHandle{}, statusHandle{}, profileHandle{}, nowPlayingHandle{};
static std::vector<mda::SfxEntry> sfxEntries;
static std::atomic<int> requestedSfx{-1};
static mda::RomCatalog openedCatalog;
static std::vector<mda::RomTrack> romTracks;
static bool romListMode=false;
static bool romScanOnly=false; // ROM catalog is available, but this sound driver cannot run yet
static std::atomic<bool> romModeActive{false};
// ROM/source changes require an audio-thread reset, not the normal musical Stop fade.
static std::atomic<uint64_t> sourceResetRequest{0}, sourceResetDone{0};
static std::shared_ptr<const std::vector<uint8_t>> openedRom;
static std::mutex romMutex;
// The audio worker owns ROM execution, but Windows messages render on the UI
// thread. Preserve the actual backend error instead of reporting "Z80" for Sonic 1.
static std::mutex romAudioFailureMutex;
static std::wstring romAudioFailure;
static void recordRomAudioFailure(const std::string& reason) {
    std::lock_guard<std::mutex> lock(romAudioFailureMutex);
    romAudioFailure=std::wstring(reason.begin(),reason.end());
}
static std::wstring getRomAudioFailure() {
    std::lock_guard<std::mutex> lock(romAudioFailureMutex);
    return romAudioFailure;
}

static std::wstring romTitle;
static std::array<HWND,8> sliderHandles{}, percentHandles{};
static std::array<std::atomic<int>,7> channelPercent{{100,100,100,100,100,100,100}};
static HBRUSH uiBackgroundBrush{}, uiPanelBrush{};
static constexpr COLORREF UiBackground=RGB(32,34,37);
static constexpr COLORREF UiPanel=RGB(41,43,47);
static constexpr COLORREF UiText=RGB(205,205,207);
static constexpr COLORREF UiMuted=RGB(159,161,165);
static constexpr COLORREF UiAccent=RGB(239,169,46);
static HFONT uiFont{}, uiHeaderFont{};
static std::array<std::atomic<int>,4> volumePercent{{75,120,110,100}}; // PSG, FM, DAC, Master: user-tested defaults
static std::vector<Song> songs;
static std::mutex songsMutex;
static std::atomic<int> requested{-1}, current{-1};
static std::atomic<bool> running{true}, pauseRequested{false}, pauseState{false};
static std::atomic<bool> nextRequested{false}, prevRequested{false}, stopRequested{false};
static std::atomic<bool> romFadeUiActive{false}; // Expose pending native fade to Play button
static std::atomic<bool> romSfxIdle{false}; // Stop silences music but keeps the original driver alive for SFX
static std::atomic<uint64_t> sonic2SilenceSamples{0}; // real-time playback underrun diagnostics
static std::atomic<uint64_t> sonic2GeneratedFrames{0};
static std::atomic<uint64_t> sonic2PendingBefore{0};
static std::atomic<uint64_t> sonic2PendingAfter{0};
static std::atomic<uint64_t> sonic2AudioPositionSamples{0};
static std::atomic<uint64_t> sonic2UptimeMilliseconds{0};
static std::atomic<int> sonic2ActiveRegion{0};
static std::atomic<int> sonic2TempoTimeout{0}, sonic2CurrentTempo{0}, sonic2PalFlag{0};
static std::atomic<bool> combinedYamaha{false}, analogLowpass{false};
static std::atomic<bool> monoPlayback{false}; // false = original stereo; true = L+R/2 in both outputs
static std::atomic<int> analogStrength{45};
static HWND lowpassSlider{}, lowpassLabel{};
static std::atomic<int> selectedRegion{60}; // 60Hz default preserves earlier playback for NTSC rips
static std::atomic<int> pendingRomRegion{0}; // UI->audio worker, never touch stream from UI
static std::atomic<int> selectedTimingProfile{0}; // preserve VGM timestamps by default
static std::atomic<int> currentFileRate{60};
static std::atomic<bool> currentFileRateDeclared{false};
static std::thread audioThread;
static const int CTRL_OPEN=101,CTRL_PLAY=102,CTRL_PREV=103,CTRL_NEXT=104,CTRL_STOP=106,CTRL_LIST=105,CTRL_PSG=201,CTRL_FM=202,CTRL_DAC=203,CTRL_MASTER=204,CTRL_PAL=301,CTRL_NTSC=302,CTRL_PROFILE=303,CTRL_COMBINED=304,CTRL_LOWPASS=305,CTRL_FILTER_STRENGTH=306,CTRL_OPEN_ROM=307,CTRL_ROM_LIST=308,CTRL_EXPORT_STEMS=309,CTRL_MONO=310,CTRL_FM1=401,CTRL_FM2=402,CTRL_FM3=403,CTRL_FM4=404,CTRL_FM5=405,CTRL_DAC_TRIM=406,CTRL_PSG_TRIM=407,CTRL_MASTER_TRIM=408,CTRL_SFX_LIST=409;
static const UINT WM_STATUS=WM_APP+10;
static const UINT WM_EXPORT_DONE=WM_APP+45;
static const UINT WM_EXPORT_PROGRESS=WM_APP+46;
static std::wstring appDirectory();
static std::wstring widenAscii(const std::string&);
static void showStatus(const std::wstring&);
static std::atomic<bool> exportBusy{false};
#ifdef MDA_ROM_AUDIO_ENABLED
static std::wstring safeExportFolder(std::wstring name){
    // Trim the diagnostic [$xx] suffix from the human-readable song title.
    const auto at=name.rfind(L" [$");
    if(at!=std::wstring::npos)name.resize(at);
    for(auto& c:name)if(c==L'<'||c==L'>'||c==L':'||c==L'"'||c==L'/'||
                       c==L'\\'||c==L'|'||c==L'?'||c==L'*')c=L'_';
    while(!name.empty() && (name.back()==L' '||name.back()==L'.'))name.pop_back();
    return name.empty()?L"Sonic 3K Track":name;
}
static LRESULT CALLBACK exportDialogProc(HWND,UINT,WPARAM,LPARAM);
static bool resetAudioForSourceChange();
static int exportTrackSelection(){
    // The list selection can be cleared by keyboard navigation or during playback.
    // Export the explicitly selected song if possible; otherwise use the playing song.
    int index=(int)SendMessageW(listHandle,LB_GETCURSEL,0,0);
    if(index<0 || index>=(int)romTracks.size())index=current.load();
    return (index>=0 && index<(int)romTracks.size())?index:-1;
}
static int exportDialogTrack=-1;
static void openStemExportDialog(){
    if(!romListMode){
        MessageBoxW(windowHandle,L"Open a Sonic 3K ROM first.",L"Export channel WAVs",MB_OK|MB_ICONINFORMATION);
        return;
    }
    if(romScanOnly){
        MessageBoxW(windowHandle,L"This ROM is loaded for analysis only. Its original Z80 sound driver is not supported yet; WAV export is unavailable.",
                    L"ROM scan-only mode",MB_OK|MB_ICONINFORMATION);
        return;
    }
    if(exportBusy.load()){
        MessageBoxW(windowHandle,L"An export is already running.",L"Export channel WAVs",MB_OK|MB_ICONINFORMATION);
        return;
    }
    const int selected=exportTrackSelection();
    if(selected<0){
        MessageBoxW(windowHandle,L"Select a song from the ROM track list before exporting.",
                    L"Export channel WAVs",MB_OK|MB_ICONWARNING);
        return;
    }
    HINSTANCE h=(HINSTANCE)GetWindowLongPtrW(windowHandle,GWLP_HINSTANCE);
    static bool registered=false;
    if(!registered){
        WNDCLASSW wc{};wc.lpfnWndProc=exportDialogProc;wc.hInstance=h;
        wc.lpszClassName=L"MDAChannelExportDialog";
        wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
        wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        if(!RegisterClassW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS){
            MessageBoxW(windowHandle,L"Could not register the WAV export window.",
                        L"Export channel WAVs",MB_OK|MB_ICONERROR);
            return;
        }
        registered=true;
    }
    exportDialogTrack=selected;
    HWND dialog=CreateWindowExW(WS_EX_DLGMODALFRAME,L"MDAChannelExportDialog",
       L"Export 7 Channel WAVs",WS_CAPTION|WS_SYSMENU|WS_VISIBLE,
       CW_USEDEFAULT,CW_USEDEFAULT,395,265,windowHandle,nullptr,h,nullptr);
    if(!dialog){
        MessageBoxW(windowHandle,L"Could not create the WAV export window.",
                    L"Export channel WAVs",MB_OK|MB_ICONERROR);
        exportDialogTrack=-1;
        return;
    }
    ShowWindow(dialog,SW_SHOW);
    SetForegroundWindow(dialog);
}
static LRESULT CALLBACK exportDialogProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    constexpr int minuteId=5101,secondId=5102,exportId=5103;
    constexpr int fadeNoneId=5104,fade3Id=5105,fade5Id=5106;
    if(msg==WM_CREATE){
        CreateWindowW(L"STATIC",L"Length (minutes / seconds):",WS_CHILD|WS_VISIBLE,
          18,17,280,20,hwnd,nullptr,nullptr,nullptr);
        CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"3",WS_CHILD|WS_VISIBLE|ES_NUMBER|ES_AUTOHSCROLL,
          18,43,65,27,hwnd,(HMENU)(INT_PTR)minuteId,nullptr,nullptr);
        CreateWindowW(L"STATIC",L":",WS_CHILD|WS_VISIBLE,89,48,10,20,hwnd,nullptr,nullptr,nullptr);
        CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"00",WS_CHILD|WS_VISIBLE|ES_NUMBER|ES_AUTOHSCROLL,
          104,43,65,27,hwnd,(HMENU)(INT_PTR)secondId,nullptr,nullptr);
        CreateWindowW(L"STATIC",L"Final fade-out (included in total length):",
          WS_CHILD|WS_VISIBLE,18,81,352,20,hwnd,nullptr,nullptr,nullptr);
        CreateWindowW(L"BUTTON",L"None",WS_CHILD|WS_VISIBLE|WS_GROUP|BS_AUTORADIOBUTTON,
          18,104,110,22,hwnd,(HMENU)(INT_PTR)fadeNoneId,nullptr,nullptr);
        CreateWindowW(L"BUTTON",L"3 seconds",WS_CHILD|WS_VISIBLE|BS_AUTORADIOBUTTON,
          134,104,114,22,hwnd,(HMENU)(INT_PTR)fade3Id,nullptr,nullptr);
        CreateWindowW(L"BUTTON",L"5 seconds",WS_CHILD|WS_VISIBLE|BS_AUTORADIOBUTTON,
          250,104,114,22,hwnd,(HMENU)(INT_PTR)fade5Id,nullptr,nullptr);
        SendMessageW(GetDlgItem(hwnd,fade5Id),BM_SETCHECK,BST_CHECKED,0);
        CreateWindowW(L"STATIC",L"Stereo PCM, 44,100 Hz, 16 bit. Seven synchronized stems.",
          WS_CHILD|WS_VISIBLE,18,143,356,24,hwnd,nullptr,nullptr,nullptr);
        CreateWindowW(L"BUTTON",L"Export",WS_CHILD|WS_VISIBLE|BS_DEFPUSHBUTTON,
          18,181,150,29,hwnd,(HMENU)(INT_PTR)exportId,nullptr,nullptr);
        CreateWindowW(L"BUTTON",L"Cancel",WS_CHILD|WS_VISIBLE,
          184,181,150,29,hwnd,(HMENU)(INT_PTR)IDCANCEL,nullptr,nullptr);
        return 0;
    }
    if(msg==WM_COMMAND){
        const int id=LOWORD(wp);
        if(id==IDCANCEL){exportDialogTrack=-1;DestroyWindow(hwnd);return 0;}
        if(id==exportId){
            wchar_t mins[20]{},secs[20]{};
            GetWindowTextW(GetDlgItem(hwnd,minuteId),mins,20);
            GetWindowTextW(GetDlgItem(hwnd,secondId),secs,20);
            const int m=_wtoi(mins),ss=_wtoi(secs);
            if(m<0||m>60||ss<0||ss>=60||m*60+ss<=0||m*60+ss>3600){
                MessageBoxW(hwnd,L"Choose a duration from 0:01 to 60:00.",L"Invalid duration",MB_OK|MB_ICONWARNING);
                return 0;
            }
            const unsigned fade=SendMessageW(GetDlgItem(hwnd,fadeNoneId),BM_GETCHECK,0,0)==BST_CHECKED?0u:
                (SendMessageW(GetDlgItem(hwnd,fade3Id),BM_GETCHECK,0,0)==BST_CHECKED?3u:5u);
            if(unsigned(m*60+ss)<fade){
                MessageBoxW(hwnd,L"Total duration must be at least as long as the chosen fade-out.",
                            L"Invalid fade-out duration",MB_OK|MB_ICONWARNING);
                return 0;
            }
            if(exportBusy.exchange(true))return 0;
            const int idx=exportDialogTrack;
            std::shared_ptr<const std::vector<uint8_t>> rom;
            {std::lock_guard<std::mutex> lock(romMutex);rom=openedRom;}
            if(!rom || idx<0 || idx>=(int)romTracks.size()){
                exportBusy=false;
                MessageBoxW(hwnd,L"Export cannot start: ROM or selected song unavailable.",
                            L"Export channel WAVs",MB_OK|MB_ICONWARNING);
                return 0;
            }
            mda::StemExportSettings opt;
            opt.rom=*rom;opt.musicId=romTracks[idx].command;
            opt.region=selectedRegion.load();opt.durationSeconds=unsigned(m*60+ss);
            opt.fadeOutSeconds=fade;
            // Musashi uses one global 68000 context. The export session must
            // never coexist with a live Sonic 1 session on the audio thread.
            // Leave selected ROM/catalog intact, releasing only playback.
            const bool sonic1Export=(openedCatalog.family==mda::SonicRomFamily::Sonic1);
            if(sonic1Export && !resetAudioForSourceChange()){
                exportBusy=false;
                MessageBoxW(hwnd,L"Could not release active Sonic 1 playback for offline export.",
                            L"Export",MB_OK|MB_ICONWARNING);
                return 0;
            }
            std::wstring title=safeExportFolder(widenAscii(romTracks[idx].label));
            opt.destination=std::filesystem::path(appDirectory())/title;
            for(int i=0;i<4;i++)opt.gains[i]=volumePercent[i].load();
            exportDialogTrack=-1;
            DestroyWindow(hwnd);
            showStatus(L"Exporting 7 synchronized WAV stems ("+std::to_wstring(opt.durationSeconds/60)+L":"+(opt.durationSeconds%60<10?L"0":L"")+std::to_wstring(opt.durationSeconds%60)+L", fade "+std::to_wstring(opt.fadeOutSeconds)+L"s)...");
            const HWND recipient=windowHandle;
            std::thread([opt=std::move(opt),recipient]() mutable {
                const auto r=mda::exportSonic3KStems(opt,[recipient,last=101u](unsigned percent) mutable {
                    if(percent%5==0 && percent!=last){last=percent;PostMessageW(recipient,WM_EXPORT_PROGRESS,percent,0);}
                });
                const std::wstring msg=r.ok?(L"Export completed: "+opt.destination.wstring()):
                     (L"Export failed: "+std::wstring(r.error.begin(),r.error.end()));
                auto text=new std::wstring(msg);
                if(!PostMessageW(recipient,WM_EXPORT_DONE,r.ok?1:0,(LPARAM)text))delete text;
                exportBusy=false;
            }).detach();
            return 0;
        }
    }
    if(msg==WM_CLOSE){exportDialogTrack=-1;DestroyWindow(hwnd);return 0;}
    return DefWindowProcW(hwnd,msg,wp,lp);
}
#endif

// Timeline intentionally removed. ROM playback continues without a seek bar.
static std::atomic<uint64_t> playPosition{0}, playDuration{0}, playLoopStart{UINT64_MAX};
static std::atomic<uint64_t> seekRequested{UINT64_MAX};
static std::atomic<bool> seekBusy{false};
static uint32_t readLe32(const std::vector<uint8_t>& b,size_t off) {
  if(off+4>b.size())return 0;
  return uint32_t(b[off])|(uint32_t(b[off+1])<<8)|(uint32_t(b[off+2])<<16)|(uint32_t(b[off+3])<<24);
}
// VGM's loop offset points to a COMMAND, not a timestamp. Sum preceding waits.
// A ROM-generated trace has no loop offset and is deliberately reported as unknown.
static uint64_t vgmLoopSample(const std::vector<uint8_t>& b) {
  if(b.size()<0x40 || std::memcmp(b.data(),"Vgm ",4)!=0)return UINT64_MAX;
  const uint32_t off=readLe32(b,0x1c);
  if(!off)return UINT64_MAX;
  const uint64_t end=uint64_t(0x1c)+off;
  size_t p=readLe32(b,8)>=0x150?(readLe32(b,0x34)?size_t(0x34)+readLe32(b,0x34):0x40):0x40;
  if(end>=b.size() || end<p)return UINT64_MAX;
  uint64_t samples=0;
  while(p<end){
    const uint8_t op=b[p++];
    if(op==0x61){if(p+2>b.size())break;samples+=b[p]|(uint16_t(b[p+1])<<8);p+=2;}
    else if(op==0x62)samples+=735;
    else if(op==0x63)samples+=882;
    else if(op>=0x70&&op<=0x7f)samples+=(op&15)+1;
    else if(op>=0x80&&op<=0x8f)samples+=(op&15);
    else if(op==0x50 || op==0x4f || (op>=0x30&&op<=0x3f))p+=1;
    else if((op>=0x51&&op<=0x5f)||(op>=0xa0&&op<=0xbf))p+=2;
    else if(op>=0xc0&&op<=0xdf)p+=3;
    else if(op==0x67){if(p+6>b.size() || b[p]!=0x66)break;p+=2;const auto len=readLe32(b,p);p+=4+len;}
    else if(op==0xe0)p+=4;
    else if(op==0x66)break;
    else break;
    if(p>b.size())break;
  }
  return p==end?samples:UINT64_MAX;
}
static std::wstring clockText(uint64_t sample){
  const uint64_t sec=sample/MegaDriveEngine::Rate;
  wchar_t buf[48]{};swprintf_s(buf,L"%02llu:%02llu",(unsigned long long)(sec/60),(unsigned long long)(sec%60));
  return buf;
}
static std::wstring appDirectory(){
  wchar_t buf[MAX_PATH]{}; GetModuleFileNameW(nullptr,buf,MAX_PATH);
  std::wstring out(buf); auto pos=out.find_last_of(L"\\/");return pos==std::wstring::npos?L".":out.substr(0,pos);
}
static std::wstring quote(const std::wstring& s){return L"\""+s+L"\"";}
static bool decompressVGZ(const std::wstring& filename,std::wstring& out){
  wchar_t tempDir[MAX_PATH]{},tempName[MAX_PATH]{};
  if(!GetTempPathW(MAX_PATH,tempDir) || !GetTempFileNameW(tempDir,L"vgm",0,tempName))return false;
  out=tempName;
  const auto script=appDirectory()+L"\\unvgz.ps1";
  std::wstring command=L"powershell.exe -NoProfile -ExecutionPolicy Bypass -File "+quote(script)+L" "+quote(filename)+L" "+quote(out);
  STARTUPINFOW si{};si.cb=sizeof si;PROCESS_INFORMATION pi{};
  if(!CreateProcessW(nullptr,command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi)){DeleteFileW(out.c_str());return false;}
  WaitForSingleObject(pi.hProcess,INFINITE);DWORD exitCode=1;GetExitCodeProcess(pi.hProcess,&exitCode);
  CloseHandle(pi.hProcess);CloseHandle(pi.hThread);
  if(exitCode){DeleteFileW(out.c_str());return false;}return true;
}
static bool readFile(const std::wstring& filename,std::vector<uint8_t>& bytes){
  std::wstring p=filename,tmp;
  if(p.size()>=4 && _wcsicmp(p.c_str()+p.size()-4,L".vgz")==0){if(!decompressVGZ(p,tmp))return false;p=tmp;}
  std::ifstream file(std::filesystem::path(p),std::ios::binary);if(!file){if(!tmp.empty())DeleteFileW(tmp.c_str());return false;}
  bytes.assign(std::istreambuf_iterator<char>(file),{});
  if(!tmp.empty())DeleteFileW(tmp.c_str());return !bytes.empty();
}
static void showStatus(const std::wstring& str){SetWindowTextW(statusHandle,str.c_str());}
static void requestSong(int i){ if(exportBusy.load())return; if(i>=0 && !(romListMode && romScanOnly)){requested=i;pauseRequested=false;PostMessageW(windowHandle,WM_STATUS,0,0);} }
// Only the audio worker owns waveOut, the active Z80 session and the synthesizer.
// A source replacement is therefore acknowledged by that worker before the UI
// changes its shared ROM, song array and catalog. The normal Stop fade remains
// untouched for ordinary song changes.
static bool resetAudioForSourceChange(){
    const uint64_t ticket=sourceResetRequest.fetch_add(1)+1;
    for(int tries=0; tries<1000 && running.load(); ++tries){
        if(sourceResetDone.load(std::memory_order_acquire)>=ticket)return true;
        Sleep(5);
    }
    MessageBoxW(windowHandle,L"Audio engine did not finish resetting. The previous ROM has been kept.",
                L"ROM change",MB_OK|MB_ICONWARNING);
    return false;
}
static void openSong(){
  wchar_t filename[32768]{};
  OPENFILENAMEW ofn{};ofn.lStructSize=sizeof ofn;ofn.hwndOwner=windowHandle;
  ofn.lpstrFilter=L"VGM / VGZ files\0*.vgm;*.vgz\0All files\0*.*\0\0";
  ofn.lpstrFile=filename;ofn.nMaxFile=32768;
  ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_HIDEREADONLY;
  if(!GetOpenFileNameW(&ofn))return;
  if(romListMode){
    if(!resetAudioForSourceChange())return;
    romListMode=false;romScanOnly=false;romModeActive=false;romTracks.clear();sfxEntries.clear();requestedSfx=-1;
    if(sfxListHandle)SendMessageW(sfxListHandle,LB_RESETCONTENT,0,0);
    SendMessageW(listHandle,LB_RESETCONTENT,0,0);
    {std::lock_guard<std::mutex> lock(songsMutex);songs.clear();}
    current=-1;
  }
  std::wstring path(filename);auto p=path.find_last_of(L"\\/");
  std::wstring title=p==std::wstring::npos?path:path.substr(p+1);
  int idx;
  {std::lock_guard<std::mutex> lock(songsMutex);idx=(int)songs.size();songs.push_back({path,title});}
  SendMessageW(listHandle,LB_ADDSTRING,0,(LPARAM)title.c_str());
  SendMessageW(listHandle,LB_SETCURSEL,idx,0);
  requestSong(idx);
}
static std::wstring widenAscii(const std::string& text){
    return std::wstring(text.begin(),text.end());
}
static void openRom(){
    wchar_t filename[32768]{};
    OPENFILENAMEW ofn{};ofn.lStructSize=sizeof ofn;ofn.hwndOwner=windowHandle;
    ofn.lpstrFilter=L"Mega Drive ROM (*.bin;*.md)\0*.bin;*.md\0All files\0*.*\0\0";
    ofn.lpstrFile=filename;ofn.nMaxFile=32768;
    ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_HIDEREADONLY;
    if(!GetOpenFileNameW(&ofn))return;
    std::ifstream file(std::filesystem::path(filename),std::ios::binary);
    std::vector<uint8_t> bytes;
    if(file)bytes.assign(std::istreambuf_iterator<char>(file),{});
    auto inspected=mda::inspectRom(bytes);
    if(!inspected.valid){
        std::wstring err=L"ROM could not be recognized: "+widenAscii(inspected.error);
        MessageBoxW(windowHandle,err.c_str(),L"Invalid ROM",MB_OK|MB_ICONWARNING);return;
    }
    // Sonic 3 standalone has a different, uncompressed Z80 bootstrap. The
    // driver image is verified before offering live playback. Unknown
    // revisions remain available in read-only scan mode.
    bool scanOnly=false;
    std::wstring scanReason;
    if(inspected.family==mda::SonicRomFamily::Sonic3){
        const auto image=mda::findSonic3StandaloneZ80Bootstrap(bytes);
        if(!image.found){
            scanOnly=true;
            scanReason=L"Sonic 3 Z80 bootstrap unsupported: "+widenAscii(image.message);
        }
        if(!inspected.discoveredFromRom){
            scanOnly=true;
            scanReason+=L"\nStage music table not verified: "+widenAscii(inspected.discoveryMessage);
        }
#ifndef MDA_ROM_AUDIO_ENABLED
        scanOnly=true;
        scanReason+=L"\nROM audio backend disabled in this build.";
#endif
    }else if(inspected.family==mda::SonicRomFamily::Sonic2){
        const auto image=mda::findSonic2Z80Bootstrap(bytes);
        if(!image.found){
            scanOnly=true;
            scanReason=L"Sonic 2 Saxman bootstrap not recognized: "+widenAscii(image.message);
        }
#ifndef MDA_ROM_AUDIO_ENABLED
        scanOnly=true;
        scanReason+=L"\nROM audio backend disabled in this build.";
#endif
    }else if(inspected.family==mda::SonicRomFamily::Sonic1){
#if !defined(MDA_SONIC1_AUDIO_ENABLED)
        scanOnly=true;
        scanReason=L"Sonic 1 requires the original Motorola 68000 sound backend (not compiled in this build).";
#else
        const auto entry=mda::locateSonic1SoundEntry(bytes);
        if(!entry.found){
            scanOnly=true;
            scanReason=L"Sonic 1 sound routine not recognized: "+widenAscii(entry.explanation);
        }
#endif
        scanReason+=L"\nMusic table analysis: "+widenAscii(inspected.discoveryMessage);
    }else if(inspected.family==mda::SonicRomFamily::Unknown){
        scanOnly=true;
        scanReason=L"This ROM's original sound driver is not implemented yet.";
        scanReason+=L"\nDetected profile: "+widenAscii(inspected.profile);
    }
    if(scanOnly && inspected.tracks.empty()){
        // A recognized ROM should still be importable even when its song
        // table can't be validated: show the ROM metadata, not fake tracks.
        scanReason+=L"\nNo verified music commands were discovered.";
    }
    // Hard-reset the old ROM session and waveOut queue before changing its
    // catalog. A source change must not invoke the original musical fade.
    if(!resetAudioForSourceChange())return;
    requested=-1;
    recordRomAudioFailure("");
    pauseRequested=false;
    romListMode=true;
    romScanOnly=scanOnly;
    romModeActive=!scanOnly;
    {std::lock_guard<std::mutex> lock(romMutex);openedRom=std::make_shared<const std::vector<uint8_t>>(std::move(bytes));}
    openedCatalog=std::move(inspected);
    romTracks=openedCatalog.tracks;
    sfxEntries=mda::candidateSoundEffects(openedCatalog.family);
    requestedSfx=-1;
    if(sfxListHandle){
        SendMessageW(sfxListHandle,LB_RESETCONTENT,0,0);
        for(const auto& item:sfxEntries){
            const std::wstring name=widenAscii(item.label);
            SendMessageW(sfxListHandle,LB_ADDSTRING,0,(LPARAM)name.c_str());
        }
    }
    romTitle=widenAscii(openedCatalog.overseasTitle);
    {
        std::lock_guard<std::mutex> lock(songsMutex);
        songs.clear();
    }
    current=-1;
    SendMessageW(listHandle,LB_RESETCONTENT,0,0);
    for(const auto& track:romTracks){
        const std::wstring label=widenAscii(track.label);
        {std::lock_guard<std::mutex> lock(songsMutex);songs.push_back({L"",label,true,track.command});}
        SendMessageW(listHandle,LB_ADDSTRING,0,(LPARAM)label.c_str());
    }
    if(!romTracks.empty())SendMessageW(listHandle,LB_SETCURSEL,0,0);
    if(scanOnly){
        showStatus(L"ROM scan only: "+romTitle+L" | "+std::to_wstring(romTracks.size())+
                   L" discovered IDs | Playback unavailable");
        MessageBoxW(windowHandle,
                    (L"ROM opened successfully for analysis.\n\n"+scanReason+
                     L"\n\nDiscovered music IDs: "+std::to_wstring(romTracks.size())+
                     L"\nThese are not guaranteed playable tracks."+
                     L"\n\nROM HEADER (diagnostics):"+
                     L"\nDomestic title: "+widenAscii(openedCatalog.domesticTitle)+
                     L"\nOverseas title: "+widenAscii(openedCatalog.overseasTitle)+
                     L"\nProduct code: "+widenAscii(openedCatalog.productCode)+
                     L"\nRegion: "+widenAscii(openedCatalog.region)+
                     L"\nProfile: "+widenAscii(openedCatalog.profile)+
                     L"\nScanner: "+widenAscii(openedCatalog.discoveryMessage)).c_str(),
                    L"ROM scan-only mode",MB_OK|MB_ICONINFORMATION);
        return;
    }
#ifdef MDA_ROM_AUDIO_ENABLED
    showStatus(L"ROM: "+romTitle+L" | "+widenAscii(openedCatalog.profile)+L" | Select song to play");
#else
    showStatus(L"ROM: "+romTitle+L" | ROM audio disabled in this build");
#endif
    SetWindowTextW(GetDlgItem(windowHandle,CTRL_OPEN_ROM),L"Open ROM");
}
static void showRomPending(){
    const int i=(int)SendMessageW(listHandle,LB_GETCURSEL,0,0);
    if(i<0 || i >= (int)romTracks.size())return;
    std::wstring msg=L"Selected "+widenAscii(romTracks[i].label)+
        L" from "+romTitle+L".\n\n"
        L"This is a catalog entry, NOT playable ROM audio yet. "
        L"The original Sonic 3K Z80 driver still needs bootstrapping, "
        L"music command dispatch, IRQ timing and PCM output wiring.\n\n"
        L"You can still open VGM/VGZ files with the existing player.";
    MessageBoxW(windowHandle,msg.c_str(),L"ROM music playback – not yet implemented",MB_OK|MB_ICONINFORMATION);
}
static void audioWorker(){
  WAVEFORMATEX fmt{};fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=2;fmt.nSamplesPerSec=MegaDriveEngine::Rate;
  fmt.wBitsPerSample=16;fmt.nBlockAlign=4;fmt.nAvgBytesPerSec=fmt.nSamplesPerSec*4;
  HANDLE event=CreateEventW(nullptr,FALSE,FALSE,nullptr);HWAVEOUT wo{};
  MMRESULT ret=waveOutOpen(&wo,WAVE_MAPPER,&fmt,(DWORD_PTR)event,0,CALLBACK_EVENT);
  if(ret!=MMSYSERR_NOERROR){PostMessageW(windowHandle,WM_STATUS,2,0);CloseHandle(event);return;}
  constexpr int kBuffers=4,kFrames=512; // ~46 ms total waveOut queue at 44.1 kHz
  struct Buffer{WAVEHDR header{};int16_t data[kFrames*2]{};};
  Buffer buffers[kBuffers]{};
  for(auto& b:buffers){b.header.lpData=(LPSTR)b.data;b.header.dwBufferLength=sizeof b.data;
    waveOutPrepareHeader(wo,&b.header,sizeof(WAVEHDR));b.header.dwFlags|=WHDR_DONE;}
  MegaDriveEngine engine;bool loaded=false;int pending=-1;
  // Valid in both Z80-enabled and portable/68k-only Windows builds.
  bool activeRomStream=false;
#ifdef MDA_ROM_AUDIO_ENABLED
  std::future<mda::RomAudioResult> romJob;
  bool romJobRunning=false;
  int startupSfx=-1; // Preserve first SFX while a silent ROM driver boots.
  int deferredSfx=-1; // Preserve SFX requested while Stop is fading.
  std::shared_ptr<mda::RomMusicStream> romStream;
  std::future<mda::RomAudioChunk> extendJob;
  bool extending=false;
  uint64_t streamTotalSamples=0;
  uint64_t streamEpoch=0,extendEpoch=0;
  // Z80 runs in single video frames. Maintain ~60 ms of future ROM data,
  // not whole seconds. Windows keeps only ~46 ms of queued PCM.
  constexpr uint64_t AheadThreshold=MegaDriveEngine::Rate*3/50;
  constexpr unsigned InitialFrames=4;
  constexpr unsigned RefillFrames=1;
  // Sonic 2's original driver generates a much denser DAC/FM command stream
  // than the Sonic 3 driver. Its 1-frame async refills could routinely
  // arrive after waveOut ran out of traced samples. Silence padding then
  // slows the *musical* timeline relative to the real wall clock.
  // Shorten queued Sonic 2 audio from ~450 to ~160 ms for lower SFX click latency.
  // Retain a multi-frame refill (5 frames) to mitigate Z80 worker underruns.
  // Keep the existing, proven S3K/S3 pipeline unchanged.
  constexpr uint64_t Sonic2AheadThreshold=MegaDriveEngine::Rate*16/100;
  constexpr unsigned Sonic2InitialFrames=12;
  constexpr unsigned Sonic2RefillFrames=5;
  bool sonic2Session=false;
  uint64_t lastSonic2DiagTime=0;
  uint64_t sonic2StartTime=0;
  bool romFadePending=false,romFadeComplete=false;
  uint64_t romFadeEnd=0;

  int romJobIndex=-1;
  int romJobRegion=50;
#endif
  // Checkpoints preserve the complete YM/PSG/PCM state and make seeking
  // back to already-played segments fast without approximating chip envelopes.
  std::map<uint64_t,MegaDriveEngine> checkpoints;
  std::vector<uint8_t> loadedVgm;
  uint64_t lastCheckpoint=0;
  int outputCount=0;
  while(running){
    const uint64_t resetTicket=sourceResetRequest.load(std::memory_order_acquire);
    if(resetTicket!=sourceResetDone.load(std::memory_order_relaxed)){
      // Drop previously queued PCM immediately: playing another ROM must
      // never leak notes or carry over synth state from the previous game.
      waveOutReset(wo);
      for(auto& b:buffers)b.header.dwFlags|=WHDR_DONE;
      engine=MegaDriveEngine{};
      loaded=false;pending=-1;current=-1;
      requested=-1;nextRequested=false;prevRequested=false;
      stopRequested=false;pauseRequested=false;pauseState=false;
      romFadeUiActive=false;romSfxIdle=false;
      loadedVgm.clear();checkpoints.clear();lastCheckpoint=0;
      playDuration=0;playPosition=0;playLoopStart=UINT64_MAX;
#ifdef MDA_ROM_AUDIO_ENABLED
      // Finish the old asynchronous render jobs before releasing the Z80
      // session; they retain a shared_ptr until their work completes.
      if(romJobRunning){romJob.wait();romJob.get();romJobRunning=false;}
      if(extending){extendJob.wait();extendJob.get();extending=false;}
      romStream.reset();requestedSfx=-1;startupSfx=-1;deferredSfx=-1;activeRomStream=false;sonic2Session=false;sonic2SilenceSamples=0;sonic2GeneratedFrames=0;sonic2PendingBefore=0;sonic2PendingAfter=0;sonic2AudioPositionSamples=0;sonic2UptimeMilliseconds=0;sonic2ActiveRegion=0;sonic2TempoTimeout=0;sonic2CurrentTempo=0;sonic2PalFlag=0;
      romFadePending=false;romFadeComplete=false;romFadeEnd=0;
      streamTotalSamples=0;++streamEpoch;
      romJobIndex=-1;
#endif
      sourceResetDone.store(resetTicket,std::memory_order_release);
      continue;
    }
#ifdef MDA_ROM_AUDIO_ENABLED
    // Only the audio worker accesses romStream. The render job will consume
    // the queued command at its next original Z80 video-frame boundary.
    const int liveRegion=pendingRomRegion.exchange(0);
    if((liveRegion==50 || liveRegion==60) && romStream && romModeActive.load())
      romStream->requestRegion(liveRegion);
#endif
#ifdef MDA_ROM_AUDIO_ENABLED
    // SFX is independent of the music selection and does not invoke fade.
    // Dispatch to the persistent original driver from its owner thread.
    const int effectCommand=requestedSfx.exchange(-1);
    if(effectCommand>=0 && effectCommand<=255 && romModeActive.load() && !romScanOnly){
      if(activeRomStream && romStream){
        if(romFadePending && !romSfxIdle.load()) deferredSfx=effectCommand;
        else romStream->sendCommand(static_cast<uint8_t>(effectCommand));
      } else if(!romJobRunning && !romStream && pending<0 && requested.load()<0){
        // SFX before the first song: boot the original driver with no music.
        // Build the first VGM/PCM horizon asynchronously like a normal song.
        std::shared_ptr<const std::vector<uint8_t>> rom;
        {std::lock_guard<std::mutex> lock(romMutex);rom=openedRom;}
        if(rom){
          try {
            startupSfx=effectCommand;
            const int hz=selectedRegion.load();
            sonic2Session=mda::inspectRom(*rom).family==mda::SonicRomFamily::Sonic2;
            romJobIndex=-2;romJobRegion=hz;
            romStream=mda::createRomMusicStream(*rom,0,hz);
            auto session=romStream;
            romJob=std::async(std::launch::async,[session,frames=(sonic2Session?Sonic2InitialFrames:InitialFrames)]{
              auto chunk=session->advanceFrames(frames);
              mda::RomAudioResult result;
              result.vgm=std::move(chunk.vgm);result.error=std::move(chunk.error);
              result.totalSamples=chunk.totalSamples;
              return result;
            });
            romJobRunning=true;
          } catch(const std::exception& e){
            recordRomAudioFailure(e.what());romStream.reset();startupSfx=-1;
            PostMessageW(windowHandle,WM_STATUS,5,0);
          }
        }
      } else {
        // During the asynchronous first-song load, keep the most recent SFX.
        startupSfx=effectCommand;
      }
    }
#endif
    engine.setRegion(selectedRegion.load());
    engine.setTimingProfile(selectedTimingProfile.load());
    engine.setYamahaCombined(combinedYamaha.load());
    engine.setAnalogLowpass(analogLowpass.load(), analogStrength.load());
    if(stopRequested.exchange(false)){
      requested=-1;pending=-1;nextRequested=false;prevRequested=false;
#ifdef MDA_ROM_AUDIO_ENABLED
      if(activeRomStream && romStream && loaded && !engine.isFinished()) {
        if(!romSfxIdle.load()) {
        // The fade is generated INSIDE the original Sonic 3K sound driver.
        // No master fade and no host-side FM TL rewriting.
        romStream->cancelQueuedSong();
        romStream->beginFade(5);
        romFadePending=true;romFadeComplete=false;romFadeUiActive=true;
        }
      } else
#endif
      if(loaded && !engine.isFinished()) {
        if(engine.isPaused())engine.stop();else engine.requestFade();
      }
      pauseState=false;
    }
    if(nextRequested.exchange(false)){int i=current.load();int n;{std::lock_guard<std::mutex> lock(songsMutex);n=(int)songs.size();}
      if(n>0)requested=(i+1+n)%n;}
    if(prevRequested.exchange(false)){int i=current.load();int n;{std::lock_guard<std::mutex> lock(songsMutex);n=(int)songs.size();}
      if(n>0)requested=(i-1+n)%n;}
    int r=requested.exchange(-1);
    if(r>=0){
#ifdef MDA_ROM_AUDIO_ENABLED
      // If the VGM reader finished unexpectedly, a live ROM session cannot
      // accept another song through the exhausted PCM timeline. Rebuild only
      // in that exceptional case; normal Stop/SFX keep the driver intact.
      if(activeRomStream && engine.isFinished()){
        if(extending){extendJob.wait();try{(void)extendJob.get();}catch(...){}extending=false;}
        activeRomStream=false;romStream.reset();++streamEpoch;
        engine=MegaDriveEngine{};loaded=false;
        romFadePending=false;romFadeComplete=false;romFadeEnd=0;
        romFadeUiActive=false;romSfxIdle=false;
        streamTotalSamples=0;
      }
      if(activeRomStream && romStream && loaded && !engine.isFinished()){
        Song target;bool valid=false;
        {std::lock_guard<std::mutex> lock(songsMutex);
          if(r<(int)songs.size()){target=songs[r];valid=true;}}
        if(valid && target.fromRom && target.musicId) {
          // A second selection of the queued song overrides the native fade.
          // Any selection during a Stop fade (no queued target) also overrides.
          // The current Z80/OPN2/PSG session and audio device stay alive.
          const bool wasIdle=romSfxIdle.load();
          const bool interrupt=wasIdle || mda::shouldInterruptFade(romFadePending,pending,r);
          pending=r;
          if(interrupt){
            romStream->cancelQueuedSong();
            deferredSfx=-1;
            romStream->sendCommand(target.musicId);
            romFadePending=false;romFadeComplete=false;romFadeEnd=0;
            romFadeUiActive=false;romSfxIdle=false;
            if(wasIdle){current=r;pending=-1;PostMessageW(windowHandle,WM_STATUS,4,0);}
          }else{
            romStream->queueSongAfterFade(target.musicId);
            if(!romFadePending)romStream->beginFade(3);
            romFadePending=true;romFadeComplete=false;
            romFadeUiActive=true;
          }
        }else{
          pending=r;
          romStream->cancelQueuedSong();
          romStream->beginFade(3);
          romFadePending=true;romFadeComplete=false;
          romFadeUiActive=true;
        }
      }else
#endif
      {
        pending=r;
        if(loaded && !engine.isFinished() && !engine.isPaused())engine.requestFade();
        else loaded=false;
      }
    }
    if(pauseRequested.exchange(false) && loaded){
      if(engine.isFinished())pending=current.load(); // Play after Stop restarts selected song
      else if(engine.isPaused())engine.resume();
      else if(!engine.isFading())engine.requestPause();
    }
    pauseState=loaded&&engine.isPaused();
#ifdef MDA_ROM_AUDIO_ENABLED
    if(extending && extendJob.wait_for(std::chrono::milliseconds(0))==std::future_status::ready){
      auto chunk=extendJob.get();extending=false;
      if(activeRomStream && extendEpoch==streamEpoch && romModeActive.load() && chunk.error.empty() && !chunk.vgm.empty()) {
        if(engine.appendRomCommands(chunk.vgm,chunk.totalSamples)){
          streamTotalSamples=chunk.totalSamples;
          // This is a buffer horizon, NOT a musical loop boundary.
          playDuration=streamTotalSamples;
          bool matchedSwitch=false;
          if(chunk.songSwitched && pending>=0){
            Song desired;bool valid=false;
            {std::lock_guard<std::mutex> lock(songsMutex);
              if(pending<(int)songs.size()){desired=songs[pending];valid=true;}}
            matchedSwitch=valid && desired.fromRom && desired.musicId==chunk.switchedMusicId;
          }
          if(matchedSwitch){
            // Only acknowledge the exact requested ID: an older asynchronous
            // chunk must not overwrite a newer, fast-forwarded user selection.
            current=pending;pending=-1;
            romFadePending=false;romFadeComplete=false;romFadeEnd=0;
            romFadeUiActive=false;
            PostMessageW(windowHandle,WM_STATUS,4,0);
          } else if(romFadePending && chunk.fadeFinished && !romFadeComplete){
            // FadeFinished is sticky in the native driver. Capture its first
            // audio sample horizon ONCE, otherwise Stop can never complete.
            romFadeComplete=true;romFadeEnd=chunk.totalSamples;
          }
        }
      }
    }
    if(romJobRunning && romJob.wait_for(std::chrono::milliseconds(0))==std::future_status::ready){
      mda::RomAudioResult result;
      try {result=romJob.get();}
      catch(const std::exception& e){result.error=e.what();}
      catch(...){result.error="ROM startup failed unexpectedly";}
      romJobRunning=false;
      // Discard a stale result when a different song/mode was requested.
      if(romJobIndex==-2 && romModeActive.load()){
        // Complete silent boot before dispatching its first SFX command.
        std::string err;
        if(!result.error.empty() || result.vgm.empty() || !engine.load(result.vgm,err)){
          recordRomAudioFailure(!result.error.empty()?result.error:
              (err.empty()?"Silent SFX driver boot returned no VGM":"Silent SFX boot: "+err));
          romStream.reset();startupSfx=-1;loaded=false;
          PostMessageW(windowHandle,WM_STATUS,5,0);
        }else{
          engine.setRegion(romJobRegion);engine.setTimingProfile(0);
          engine.enableRomStream();activeRomStream=true;++streamEpoch;
          streamTotalSamples=result.totalSamples;playDuration=streamTotalSamples;
          loaded=true;romSfxIdle=true;romFadePending=false;romFadeComplete=false;
          current=-1;loadedVgm=result.vgm;checkpoints.clear();
          playPosition=0;lastCheckpoint=0;
          if(pending>=0){
            Song song;bool valid=false;
            {std::lock_guard<std::mutex> lock(songsMutex);
              if(pending<(int)songs.size()){song=songs[pending];valid=true;}}
            if(valid && song.fromRom && song.musicId){
              romStream->sendCommand(song.musicId);
              current=pending;pending=-1;romSfxIdle=false;
              PostMessageW(windowHandle,WM_STATUS,4,0);
            }
          } else if(startupSfx>=0 && startupSfx<=255){
            romStream->sendCommand(static_cast<uint8_t>(startupSfx));
          }
          startupSfx=-1;
        }
      }else if(romJobIndex==pending && romModeActive.load() && !result.error.empty()){
        recordRomAudioFailure(result.error);
        loaded=false;pending=-1;PostMessageW(windowHandle,WM_STATUS,5,0);
      }else if(romJobIndex==pending && romModeActive.load() && !result.vgm.empty()){
        std::string error;
        if(engine.load(result.vgm,error)){
          engine.setRegion(romJobRegion);engine.setTimingProfile(0);
          engine.enableRomStream();activeRomStream=true;++streamEpoch;
          romFadePending=false;romFadeComplete=false;romFadeEnd=0;
          romFadeUiActive=false;romSfxIdle=false;
          streamTotalSamples=result.totalSamples;
          currentFileRate=romJobRegion;currentFileRateDeclared=true;
          loaded=true;current=pending;pending=-1;
          loadedVgm=result.vgm;checkpoints.clear();checkpoints.emplace(0,engine);
          lastCheckpoint=0;playPosition=0;
          playDuration=result.totalSamples;
          playLoopStart=UINT64_MAX;
          PostMessageW(windowHandle,WM_STATUS,4,0);
        }else {recordRomAudioFailure("Audio decoder rejected ROM driver output: "+error);
          loaded=false;pending=-1;PostMessageW(windowHandle,WM_STATUS,5,0);}
      }else if(romJobIndex==pending && romModeActive.load()){
        recordRomAudioFailure("ROM engine returned no VGM events");
        loaded=false;pending=-1;PostMessageW(windowHandle,WM_STATUS,5,0);
      }
    }
#endif
#ifdef MDA_ROM_AUDIO_ENABLED
    // Music Stop is NOT driver shutdown: leave the original CPU, YM2612,
    // PSG and appendable audio timeline alive after the native fade.  This
    // is essential to play SFX against a silent background.  ROM switching
    // still tears down the old driver through sourceResetRequest above.
    if(romFadeComplete && engine.position()>=romFadeEnd){
      romFadePending=false;romFadeComplete=false;romFadeUiActive=false;
      romSfxIdle=true;
      romFadeEnd=0;
      if(deferredSfx>=0 && deferredSfx<=255 && romStream){
        romStream->sendCommand(static_cast<uint8_t>(deferredSfx));
      }
      deferredSfx=-1;
      PostMessageW(windowHandle,WM_STATUS,9,0);
      // Do not call engine.stop(), clear activeRomStream or reset romStream.
      // The refill scheduler below continues advancing the driver in silence.
    }
#endif
    if(pending>=0 && (!loaded || engine.isFinished())){
      Song song;bool ok=false;
      {std::lock_guard<std::mutex> lock(songsMutex);if(pending<(int)songs.size()){song=songs[pending];ok=true;}}
      if(ok){
#ifdef MDA_ROM_AUDIO_ENABLED
        if(song.fromRom){
          if(!romJobRunning){
            std::shared_ptr<const std::vector<uint8_t>> rom;
            {std::lock_guard<std::mutex> lock(romMutex);rom=openedRom;}
            if(rom){
              romJobIndex=pending;romJobRegion=selectedRegion.load();
              auto id=song.musicId;auto hz=romJobRegion;
              sonic2Session=mda::inspectRom(*rom).family==mda::SonicRomFamily::Sonic2;
              sonic2SilenceSamples=0;lastSonic2DiagTime=0;sonic2StartTime=GetTickCount64();sonic2ActiveRegion=hz;sonic2TempoTimeout=0;sonic2CurrentTempo=0;sonic2PalFlag=0;sonic2GeneratedFrames=0;sonic2PendingBefore=0;sonic2PendingAfter=0;sonic2AudioPositionSamples=0;sonic2UptimeMilliseconds=0;
              // Ensure a previous Stop/finished session no longer owns the
              // singleton Musashi core before constructing the next session.
              // Do not touch active streams: direct song changes must keep
              // using the same original driver and synthesizer state.
              if(!activeRomStream && romStream){
                if(extending){
                  extendJob.wait();
                  try {(void)extendJob.get();}catch(...){}
                  extending=false;
                }
                romStream.reset();
              }
              // A fresh persistent CPU is created for each song, and reused
              // by the asynchronous extension tasks.
              try {
                // Each ROM family has its own independent CPU backend.
                // The selected backend shares the existing synthesizer and UI.
                romStream=mda::createRomMusicStream(*rom,id,hz);
                auto session=romStream;
                romJob=std::async(std::launch::async,[session, frames=(sonic2Session?Sonic2InitialFrames:InitialFrames)]{
                    mda::RomAudioChunk chunk;
                    try {chunk=session->advanceFrames(frames);}
                    catch(const std::exception& e){chunk.error=e.what();}
                    catch(...){chunk.error="Sonic ROM audio worker failed";}
                    mda::RomAudioResult out;
                    out.vgm=std::move(chunk.vgm);out.error=std::move(chunk.error);
                    out.totalSamples=chunk.totalSamples;
                    return out;
                });
              } catch(const std::exception& e) {
                recordRomAudioFailure(e.what());
                pending=-1;PostMessageW(windowHandle,WM_STATUS,5,0);continue;
              } catch(...) {
                recordRomAudioFailure("Unknown exception while constructing ROM engine");
                pending=-1;PostMessageW(windowHandle,WM_STATUS,5,0);continue;
              }
              romJobRunning=true;
              PostMessageW(windowHandle,WM_STATUS,6,0);
            }else {pending=-1;PostMessageW(windowHandle,WM_STATUS,5,0);}
          }
        } else
#endif
        {std::vector<uint8_t> bytes;std::string error;
        if(readFile(song.path,bytes) && engine.load(bytes,error)){
          engine.setRegion(selectedRegion.load());
          engine.setTimingProfile(selectedTimingProfile.load());
          currentFileRate=engine.sourceRate();currentFileRateDeclared=engine.sourceRateDeclared();
          loaded=true;current=pending;
          loadedVgm=bytes;checkpoints.clear();checkpoints.emplace(0,engine);
          lastCheckpoint=0;playPosition=0;
          playDuration=uint64_t(readLe32(bytes,0x18));
          playLoopStart=vgmLoopSample(bytes);
          PostMessageW(windowHandle,WM_STATUS,1,0);}
        else {loaded=false;PostMessageW(windowHandle,WM_STATUS,3,0);}
        pending=-1;
        }
      }
      else pending=-1;
    }
#ifdef MDA_ROM_AUDIO_ENABLED
    // Render more original-driver events while the previous audio is playing.
    // Never reset the emulated chips at the chunk boundary.
    // CRITICAL: do not require streamTotalSamples > engine.position().
    // Following Stop the driver may run exactly to the end of its traced
    // horizon. The old strict comparison then prevented EVERY future frame
    // from being generated, so even newly queued music/SFX stayed silent.
    // A completed native fade is not a reason to suspend the Z80 scheduler.
    if(activeRomStream && !extending && !romJobRunning && romStream &&
       mda::needsRomRefill(streamTotalSamples,engine.position(),
           sonic2Session?Sonic2AheadThreshold:AheadThreshold) &&
       !engine.isFading() && !engine.isFinished()) {
        extending=true;extendEpoch=streamEpoch;
        auto session=romStream;
        extendJob=std::async(std::launch::async,[session, frames=(sonic2Session?Sonic2RefillFrames:RefillFrames)]{return session->advanceFrames(frames);});
    }
#endif
    const uint64_t seek=seekRequested.exchange(UINT64_MAX);
    if(seek!=UINT64_MAX && loaded && !loadedVgm.empty() && playDuration.load() && !activeRomStream){
      seekBusy=true;
      // Remove queued sound so audio does not briefly play the old position.
      waveOutReset(wo);
      for(auto& b:buffers)b.header.dwFlags|=WHDR_DONE;
      const bool wasPaused=engine.isPaused();
      const uint64_t target=std::min(seek,playDuration.load()-1);
      // Locate the most recent valid chip-state snapshot. Forward seeks into
      // unplayed territory are exact but may need some time to synthesize.
      auto it=checkpoints.upper_bound(target);
      if(it!=checkpoints.begin())--it;
      if(it!=checkpoints.end())engine=it->second;
      else {std::string err;engine.load(loadedVgm,err);}
      std::array<int16_t,4096> discard{};
      while(engine.position()<target && !engine.isFinished() && running){
        const int step=(int)std::min<uint64_t>(2048,target-engine.position());
        engine.render(discard.data(),step);
        if(engine.position()/MegaDriveEngine::Rate/5>lastCheckpoint/5){
          const auto second=engine.position()/MegaDriveEngine::Rate;
          checkpoints[engine.position()]=engine;lastCheckpoint=second;
        }
      }
      if(wasPaused)engine.requestPause();
      playPosition=engine.position();seekBusy=false;
      PostMessageW(windowHandle,WM_STATUS,7,0);
    }
    bool didWork=false;
    for(auto& b:buffers){
      if(!(b.header.dwFlags & WHDR_DONE))continue;
      if(loaded && !engine.isFinished()){
        engine.setVolumes(volumePercent[0].load(),volumePercent[1].load(),
                          volumePercent[2].load(),volumePercent[3].load());
        // Static, per-channel multipliers. Keep the 75/120/110 hardware-mix baseline.
        // 100% on every user-facing control is bit-identical to v0.83 playback.
        engine.setChannelPercents({channelPercent[0].load(),channelPercent[1].load(),
            channelPercent[2].load(),channelPercent[3].load(),channelPercent[4].load(),
            channelPercent[5].load(),channelPercent[6].load()});
        // +3 dB reference playback level, downstream of the chip mix.
        // The Master slider remains 100% at its default, and stem/WAV
        // export keeps its existing calibrated, unboosted PCM levels.
        engine.setPlaybackGainDb3(true);
#ifdef MDA_ROM_AUDIO_ENABLED
        if(activeRomStream){
          // Never advance YM/PSG state beyond the Z80 trace horizon. If a
          // frame is late, pad with silence rather than permanently drifting
          // the audio clock ahead of the original driver's event timeline.
          const uint64_t available=streamTotalSamples>engine.position()
              ?streamTotalSamples-engine.position():0;
          const int n=static_cast<int>(std::min<uint64_t>(kFrames,available));
          if(n>0)engine.render(b.data,n);
          if(n<kFrames){
            // Silence padding means a late asynchronous Z80 trace. It does NOT
            // advance the song clock; persistent padding will sound slow.
            std::memset(b.data+n*2,0,(kFrames-n)*2*sizeof(int16_t));
            if(sonic2Session){
              sonic2SilenceSamples.fetch_add(unsigned(kFrames-n));
              const uint64_t now=GetTickCount64();

            }
          }
        }else
#endif
        engine.render(b.data,kFrames);
        playPosition=engine.position();
#ifdef MDA_ROM_AUDIO_ENABLED
        if(sonic2Session && activeRomStream && romStream){
          const uint64_t now=GetTickCount64();
          if(now-lastSonic2DiagTime>=3000){
            lastSonic2DiagTime=now;
            const auto stats=romStream->timingDiagnostics();
            sonic2GeneratedFrames=stats.generatedFrames;
            sonic2PendingBefore=stats.pendingBeforeVblank;
            sonic2PendingAfter=stats.pendingAfterVblank;
            sonic2AudioPositionSamples=engine.position();
            sonic2UptimeMilliseconds=now-sonic2StartTime;
            sonic2ActiveRegion=stats.region;
            sonic2TempoTimeout=stats.tempoTimeout;sonic2CurrentTempo=stats.currentTempo;sonic2PalFlag=stats.palFlag;
            PostMessageW(windowHandle,WM_STATUS,8,0);
          }
        }
#endif
        const uint64_t sec=engine.position()/MegaDriveEngine::Rate;
        if(sec>=lastCheckpoint+5){
          checkpoints.emplace(engine.position(),engine);lastCheckpoint=sec;
        }
      }
      else memset(b.data,0,sizeof b.data);
      // Pure playback-mode choice; no modifications to rendered chip state.
      // A toggle takes effect at the next queued buffer (~12 ms per buffer).
      if(monoPlayback.load())mda::stereoToDualMono(b.data,kFrames);
      b.header.dwBufferLength=sizeof b.data;
      b.header.dwFlags&=~WHDR_DONE;
      if(waveOutWrite(wo,&b.header,sizeof(WAVEHDR))==MMSYSERR_NOERROR){didWork=true;++outputCount;}
      else b.header.dwFlags|=WHDR_DONE;
    }
    if(!didWork)WaitForSingleObject(event,10);
  }
  waveOutReset(wo);
  for(auto& b:buffers)waveOutUnprepareHeader(wo,&b.header,sizeof(WAVEHDR));
  waveOutClose(wo);CloseHandle(event);
}
// Subclass for repeatable single-click activation, including the selected row.
static LRESULT CALLBACK sfxListProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR){
  if(msg==WM_LBUTTONUP){
#ifdef MDA_ROM_AUDIO_ENABLED
    const LRESULT hit=SendMessageW(hwnd,LB_ITEMFROMPOINT,0,l);
    if(HIWORD(hit)==0){
      const int i=LOWORD(hit);
      if(romListMode && !romScanOnly && i>=0 && i<(int)sfxEntries.size())
        requestedSfx.store(sfxEntries[i].command);
    }
#endif
  }
  return DefSubclassProc(hwnd,msg,w,l);
}
static LRESULT CALLBACK wndProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l){
  switch(msg){
    case WM_CREATE:{
      INITCOMMONCONTROLSEX ic{};ic.dwSize=sizeof(ic);ic.dwICC=ICC_BAR_CLASSES;InitCommonControlsEx(&ic);
      uiBackgroundBrush=CreateSolidBrush(UiBackground);
      uiPanelBrush=CreateSolidBrush(UiPanel);
      uiFont=CreateFontW(-17,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
                CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_SWISS,L"Segoe UI");
      uiHeaderFont=CreateFontW(-27,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
                CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_SWISS,L"Segoe UI");
      auto label=[&](const wchar_t* text,int x,int y,int w,int h,bool header=false)->HWND{
          HWND control=CreateWindowW(L"STATIC",text,WS_CHILD|WS_VISIBLE,x,y,w,h,hwnd,nullptr,nullptr,nullptr);
          SendMessageW(control,WM_SETFONT,(WPARAM)(header?uiHeaderFont:uiFont),TRUE);
          return control;
      };
      label(L"SONIC SOUNDTRACKER",24,15,440,40,true);
      label(L"ORIGINAL ROM AUDIO PLAYER",26,52,350,21);
      CreateWindowW(L"BUTTON",L"Open ROM",WS_CHILD|WS_VISIBLE,650,24,130,33,hwnd,(HMENU)CTRL_OPEN_ROM,nullptr,nullptr);
      CreateWindowW(L"BUTTON",L"Open VGM / VGZ",WS_CHILD|WS_VISIBLE,790,24,156,33,hwnd,(HMENU)CTRL_OPEN,nullptr,nullptr);
      label(L"TRACKLIST",24,98,350,27);
      listHandle=CreateWindowExW(0,L"LISTBOX",L"",WS_CHILD|WS_VISIBLE|WS_VSCROLL|LBS_NOTIFY|LBS_OWNERDRAWFIXED|LBS_HASSTRINGS,
              24,132,340,260,hwnd,(HMENU)(INT_PTR)CTRL_LIST,nullptr,nullptr);
      SendMessageW(listHandle,WM_SETFONT,(WPARAM)uiFont,TRUE);
      label(L"SFX  ·  SINGLE CLICK TO PLAY",24,409,350,27);
      sfxListHandle=CreateWindowExW(0,L"LISTBOX",L"",WS_CHILD|WS_VISIBLE|WS_VSCROLL|LBS_NOTIFY|LBS_OWNERDRAWFIXED|LBS_HASSTRINGS,
              24,443,340,247,hwnd,(HMENU)(INT_PTR)CTRL_SFX_LIST,nullptr,nullptr);
      SendMessageW(sfxListHandle,WM_SETFONT,(WPARAM)uiFont,TRUE);
      SetWindowSubclass(sfxListHandle,sfxListProc,1,0);
      statusHandle=label(L"Open a ROM or VGM to begin",24,710,340,22);
      label(L"NOW PLAYING",396,89,540,24);
      nowPlayingHandle=label(L"No track selected",396,112,550,25);
      label(L"REGION",396,140,110,24);
      CreateWindowW(L"BUTTON",L"50 Hz / PAL",WS_CHILD|WS_VISIBLE|BS_AUTORADIOBUTTON|WS_GROUP,
                    395,166,135,27,hwnd,(HMENU)CTRL_PAL,nullptr,nullptr);
      CreateWindowW(L"BUTTON",L"60 Hz / NTSC",WS_CHILD|WS_VISIBLE|BS_AUTORADIOBUTTON,
                    542,166,147,27,hwnd,(HMENU)CTRL_NTSC,nullptr,nullptr);
      SendMessageW(GetDlgItem(hwnd,CTRL_NTSC),BM_SETCHECK,BST_CHECKED,0);
      label(L"MUSIC TIMING",706,140,200,24);
      profileHandle=CreateWindowW(WC_COMBOBOXW,L"",WS_CHILD|WS_VISIBLE|CBS_DROPDOWNLIST|WS_VSCROLL,
                          705,166,241,165,hwnd,(HMENU)CTRL_PROFILE,nullptr,nullptr);
      SendMessageW(profileHandle,CB_ADDSTRING,0,(LPARAM)L"Original game timing");
      SendMessageW(profileHandle,CB_ADDSTRING,0,(LPARAM)L"Sonic 1 PAL slowdown");
      SendMessageW(profileHandle,CB_ADDSTRING,0,(LPARAM)L"Sonic 3K PAL compensation");
      SendMessageW(profileHandle,CB_SETCURSEL,0,0);
      CreateWindowW(L"BUTTON",L"Previous",WS_CHILD|WS_VISIBLE,396,212,105,38,hwnd,(HMENU)CTRL_PREV,nullptr,nullptr);
      CreateWindowW(L"BUTTON",L"Play / Pause",WS_CHILD|WS_VISIBLE,510,212,176,38,hwnd,(HMENU)CTRL_PLAY,nullptr,nullptr);
      CreateWindowW(L"BUTTON",L"Stop",WS_CHILD|WS_VISIBLE,695,212,103,38,hwnd,(HMENU)CTRL_STOP,nullptr,nullptr);
      CreateWindowW(L"BUTTON",L"Next",WS_CHILD|WS_VISIBLE,807,212,139,38,hwnd,(HMENU)CTRL_NEXT,nullptr,nullptr);
      CreateWindowW(L"BUTTON",L"Mono playback",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,
        396,267,200,25,hwnd,(HMENU)(INT_PTR)CTRL_MONO,nullptr,nullptr);
      label(L"CHANNEL MIXER  ·  100% = ORIGINAL MIX",396,313,550,28);
      // Seven per-channel listening trims: the existing PSG 75 / FM 120 /
      // DAC 110 levels are unchanged internally. The eighth is Master.
      const wchar_t* names[]={L"FM1",L"FM2",L"FM3",L"FM4",L"FM5",L"FM6 / DAC",L"PSG",L"MASTER"};
      const int ids[]={CTRL_FM1,CTRL_FM2,CTRL_FM3,CTRL_FM4,CTRL_FM5,CTRL_DAC_TRIM,CTRL_PSG_TRIM,CTRL_MASTER_TRIM};
      for(int i=0;i<8;i++){
        const int y=352+i*39;
        label(names[i],398,y+4,130,25);
        sliderHandles[i]=CreateWindowExW(0,TRACKBAR_CLASSW,L"",WS_CHILD|WS_VISIBLE|TBS_HORZ|TBS_NOTICKS,
                              530,y,323,31,hwnd,(HMENU)(INT_PTR)ids[i],nullptr,nullptr);
        SendMessageW(sliderHandles[i],TBM_SETRANGE,TRUE,MAKELPARAM(0,200));
        SendMessageW(sliderHandles[i],TBM_SETPOS,TRUE,100);
        percentHandles[i]=label(L"100 %",862,y+4,77,25);
      }
      CreateWindowW(L"BUTTON",L"Export 7 Channel WAVs...",WS_CHILD|WS_VISIBLE,
        694,700,252,31,hwnd,(HMENU)(INT_PTR)CTRL_EXPORT_STEMS,nullptr,nullptr);
      // Retain diagnostic switches and optional analog coloration, without
      // adding any render-loop GUI animations or periodic timers.
      CreateWindowW(L"BUTTON",L"YM combined (diagnostic)",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,
                     396,671,220,25,hwnd,(HMENU)CTRL_COMBINED,nullptr,nullptr);
      CreateWindowW(L"BUTTON",L"Low-pass",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,
                     396,700,112,25,hwnd,(HMENU)CTRL_LOWPASS,nullptr,nullptr);
      lowpassSlider=CreateWindowExW(0,TRACKBAR_CLASSW,L"",WS_CHILD|WS_VISIBLE|TBS_HORZ|TBS_NOTICKS,
                     510,699,115,29,hwnd,(HMENU)CTRL_FILTER_STRENGTH,nullptr,nullptr);
      SendMessageW(lowpassSlider,TBM_SETRANGE,TRUE,MAKELPARAM(5,95));
      SendMessageW(lowpassSlider,TBM_SETPOS,TRUE,45);
      lowpassLabel=label(L"45 %",633,702,57,24);
      // Plain Windows controls are used rather than GPU effects to preserve CPU budget.
      for(int id: {CTRL_OPEN,CTRL_OPEN_ROM,CTRL_PREV,CTRL_PLAY,CTRL_STOP,CTRL_NEXT,CTRL_EXPORT_STEMS,
                    CTRL_PAL,CTRL_NTSC,CTRL_MONO,CTRL_COMBINED,CTRL_LOWPASS})
        SendMessageW(GetDlgItem(hwnd,id),WM_SETFONT,(WPARAM)uiFont,TRUE);
      SendMessageW(profileHandle,WM_SETFONT,(WPARAM)uiFont,TRUE);
      return 0;
    }
    case WM_MEASUREITEM: {
      auto* item=reinterpret_cast<MEASUREITEMSTRUCT*>(l);
      if(item && (item->CtlID==CTRL_LIST || item->CtlID==CTRL_SFX_LIST)){item->itemHeight=30;return TRUE;}
      break;
    }
    case WM_DRAWITEM: {
      auto* item=reinterpret_cast<DRAWITEMSTRUCT*>(l);
      if(!item || (item->CtlID!=CTRL_LIST && item->CtlID!=CTRL_SFX_LIST) || item->itemID==(UINT)-1)break;
      const bool selected=(item->itemState & ODS_SELECTED)!=0;
      HBRUSH brush=CreateSolidBrush(selected?RGB(57,58,60):UiPanel);
      FillRect(item->hDC,&item->rcItem,brush);DeleteObject(brush);
      wchar_t text[512]{};
      SendMessageW(item->CtlID==CTRL_LIST?listHandle:sfxListHandle,LB_GETTEXT,item->itemID,(LPARAM)text);
      const bool playing=item->CtlID==CTRL_LIST && (int)item->itemID==current.load();
      SetTextColor(item->hDC,playing?UiAccent:(selected?RGB(226,226,228):UiText));
      SetBkMode(item->hDC,TRANSPARENT);
      HFONT old=(HFONT)SelectObject(item->hDC,uiFont);
      RECT rect=item->rcItem;rect.left+=12;
      DrawTextW(item->hDC,text,-1,&rect,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
      SelectObject(item->hDC,old);
      return TRUE;
    }
    case WM_CTLCOLORSTATIC: {
      HDC dc=(HDC)w;
      SetTextColor(dc,UiText);SetBkColor(dc,UiBackground);
      return (LRESULT)uiBackgroundBrush;
    }
    case WM_CTLCOLORLISTBOX: {
      HDC dc=(HDC)w;
      SetTextColor(dc,UiText);SetBkColor(dc,UiPanel);
      return (LRESULT)uiPanelBrush;
    }
    case WM_ERASEBKGND: {
      RECT rect{};GetClientRect(hwnd,&rect);
      FillRect((HDC)w,&rect,uiBackgroundBrush);
      return TRUE;
    }
    case WM_HSCROLL:{
      HWND source=(HWND)l;
      for(int i=0;i<8;i++)if(source==sliderHandles[i]){
        const int value=(int)SendMessageW(source,TBM_GETPOS,0,0);
        if(i<7)channelPercent[i].store(value);
        else volumePercent[3].store(value);
        const std::wstring text=std::to_wstring(value)+L" %";
        SetWindowTextW(percentHandles[i],text.c_str());
        break;
      }
      if(source==lowpassSlider){
        const int value=(int)SendMessageW(lowpassSlider,TBM_GETPOS,0,0);
        analogStrength=value;
        const std::wstring text=std::to_wstring(value)+L" %";
        SetWindowTextW(lowpassLabel,text.c_str());
      }
      return 0;
    }
    case WM_COMMAND:{
      int id=LOWORD(w);
      if(id==CTRL_MONO)monoPlayback=(SendMessageW(GetDlgItem(hwnd,CTRL_MONO),BM_GETCHECK,0,0)==BST_CHECKED);
      if(id==CTRL_COMBINED)combinedYamaha=(SendMessageW(GetDlgItem(hwnd,CTRL_COMBINED),BM_GETCHECK,0,0)==BST_CHECKED);
      if(id==CTRL_LOWPASS)analogLowpass=(SendMessageW(GetDlgItem(hwnd,CTRL_LOWPASS),BM_GETCHECK,0,0)==BST_CHECKED);
      if(id==CTRL_OPEN)openSong();
      if(id==CTRL_OPEN_ROM)openRom();
      if(id==CTRL_EXPORT_STEMS){
#ifdef MDA_ROM_AUDIO_ENABLED
          openStemExportDialog();
#else
          MessageBoxW(hwnd,L"Z80 audio support is not enabled in this build.",L"Export",MB_OK);
#endif
      }
      if(id==CTRL_PROFILE && HIWORD(w)==CBN_SELCHANGE){
        const int profile=(int)SendMessageW(profileHandle,CB_GETCURSEL,0,0);
        if(profile>=0 && profile<=2)selectedTimingProfile=profile;
        PostMessageW(windowHandle,WM_STATUS,1,0);
      }
      if(id==CTRL_PAL || id==CTRL_NTSC){
        const int chosen=(id==CTRL_PAL ? 50 : 60);
        if(selectedRegion.load()!=chosen){
          selectedRegion=chosen;
#ifdef MDA_ROM_AUDIO_ENABLED
          // Communicate across threads; do not read/write romStream from UI.
          // The renderer applies the change between two original Z80 VBlanks.
          if(romListMode && !romScanOnly)pendingRomRegion.store(chosen);
#endif
        }
        PostMessageW(windowHandle,WM_STATUS,1,0);
      }
      if(id==CTRL_PLAY){
        if(exportBusy.load())return 0;
        if(romListMode && romScanOnly){showRomPending();return 0;}
        if(romListMode){
#ifdef MDA_ROM_AUDIO_ENABLED
          int i=(int)SendMessageW(listHandle,LB_GETCURSEL,0,0);
          if(i>=0 && (current.load()!=i || romFadeUiActive.load() || romSfxIdle.load())) requestSong(i);
          else if(i>=0 && current.load()==i) pauseRequested=true;
#else
          showRomPending();
#endif
        }else pauseRequested=true;
      }
      if(id==CTRL_STOP && !romScanOnly)stopRequested=true;
      if(id==CTRL_PREV){if(romListMode){int i=(int)SendMessageW(listHandle,LB_GETCURSEL,0,0);int n=(int)romTracks.size();if(n>0){i=(i-1+n)%n;SendMessageW(listHandle,LB_SETCURSEL,i,0);requestSong(i);}}else prevRequested=true;}
      if(id==CTRL_NEXT){if(romListMode){int i=(int)SendMessageW(listHandle,LB_GETCURSEL,0,0);int n=(int)romTracks.size();if(n>0){i=(i+1)%n;SendMessageW(listHandle,LB_SETCURSEL,i,0);requestSong(i);}}else nextRequested=true;}
      if(id==CTRL_LIST && HIWORD(w)==LBN_DBLCLK){
#ifdef MDA_ROM_AUDIO_ENABLED
        if(romListMode && romScanOnly)showRomPending();
        else requestSong((int)SendMessageW(listHandle,LB_GETCURSEL,0,0));
#else
        if(romListMode)showRomPending();else requestSong((int)SendMessageW(listHandle,LB_GETCURSEL,0,0));
#endif
      }
      return 0;
    }
    case WM_STATUS:{
      // Redraw the playlist only on state changes, never per audio frame.
      if(listHandle)InvalidateRect(listHandle,nullptr,FALSE);
      if(romListMode){
        if(romScanOnly)return 0;
        if(w==9)showStatus(L"Music stopped | original sound driver running | SFX ready");
        else if(w==6)showStatus(openedCatalog.family==mda::SonicRomFamily::Sonic1
          ? L"Sonic 1: Starting Motorola 68000 audio session..."
          : L"ROM: Starting persistent Z80 audio session...");
        else if(w==5){
          const std::wstring engine=(openedCatalog.family==mda::SonicRomFamily::Sonic1)
              ? L"Sonic 1 / 68000" : L"Original Z80";
          const std::wstring reason=getRomAudioFailure();
          const std::wstring message=engine+L": "+(reason.empty()?L"Audio initialization failed":reason);
          showStatus(message);
          // Long exceptions are clipped by the narrow status bar. Surface the
          // complete 68000 failure on the UI thread, not from the audio worker.
          if(openedCatalog.family==mda::SonicRomFamily::Sonic1)
              MessageBoxW(windowHandle,message.c_str(),L"Sonic 1 engine",MB_OK|MB_ICONWARNING);
        }
        else if(w==3)showStatus(L"ROM: Failed to initialize audio engine");
        else if(w==8 && openedCatalog.family==mda::SonicRomFamily::Sonic2){
          // Display raw measurements, no inferred speed multiplier.
          const uint64_t wallMs=sonic2UptimeMilliseconds.load();
          const uint64_t musicalMs=sonic2AudioPositionSamples.load()*1000/44100;
          showStatus(L"Sonic2 ["+std::to_wstring(sonic2ActiveRegion.load())+L" Hz active] " +
            L"audio="+std::to_wstring(musicalMs)+L"ms wall="+std::to_wstring(wallMs)+L"ms " +
            L"frames="+std::to_wstring(sonic2GeneratedFrames.load())+L" " +
            L"IRQ pending="+std::to_wstring(sonic2PendingBefore.load())+L"/"+std::to_wstring(sonic2PendingAfter.load())+L" " +
            L"silence="+std::to_wstring(sonic2SilenceSamples.load())+
            L" tempo="+std::to_wstring(sonic2CurrentTempo.load())+
            L" tick="+std::to_wstring(sonic2TempoTimeout.load())+
            L" PALflag="+std::to_wstring(sonic2PalFlag.load()));
        }
        else if(w==4 || w==1){
          int i=current.load();
          if(i>=0 && i<(int)romTracks.size()){
            SetWindowTextW(nowPlayingHandle,widenAscii(romTracks[i].label).c_str());
            showStatus(L"ROM playback: "+widenAscii(romTracks[i].label)+L" | "+(selectedRegion.load()==50?L"PAL":L"NTSC")+
                (openedCatalog.family==mda::SonicRomFamily::Sonic1
                    ? L" | Sonic 1 Motorola 68000" : L" | continuous original Z80 driver"));
            SendMessageW(listHandle,LB_SETCURSEL,i,0);
          }
        }
        return 0;
      }
      if(w==2)showStatus(L"Could not open Windows audio output");
      else if(w==3)showStatus(L"Could not load file (unsupported VGM/VGZ or decoder failure)");
      else {
        int i=current.load();std::wstring title;
        {std::lock_guard<std::mutex> lock(songsMutex);if(i>=0 && i<(int)songs.size())title=songs[i].title;}
        if(!title.empty()){
          const std::wstring region=selectedRegion.load()==50?L"PAL 50Hz":L"NTSC 60Hz";
          const std::wstring source=currentFileRateDeclared.load()?
              (L"source "+std::to_wstring(currentFileRate.load())+L"Hz"):
              L"source unspecified (60Hz assumed)";
          const int profile=selectedTimingProfile.load();
          const std::wstring timing=profile==0?L"VGM original timing":
              (profile==1?L"Sonic 1 timing":L"Sonic 3K timing (approx.)");
          SetWindowTextW(nowPlayingHandle,title.c_str());
          showStatus(region+L" | "+timing+L" | "+source+L" | "+title);
          SendMessageW(listHandle,LB_SETCURSEL,i,0);
        }
      }
      return 0;
    }
    case WM_EXPORT_PROGRESS:{
      if(exportBusy.load())showStatus(L"Exporting 7-channel WAV stems: "+std::to_wstring(static_cast<unsigned>(w))+L"%...");
      return 0;
    }
    case WM_EXPORT_DONE:{
      std::unique_ptr<std::wstring> result((std::wstring*)l);
      if(result){showStatus(*result);MessageBoxW(hwnd,result->c_str(),L"Channel WAV Export",
         MB_OK|(w?MB_ICONINFORMATION:MB_ICONERROR));}
      return 0;
    }
    case WM_DESTROY:
      if(sfxListHandle)RemoveWindowSubclass(sfxListHandle,sfxListProc,1);
      running=false;
      if(uiFont)DeleteObject(uiFont);
      if(uiHeaderFont)DeleteObject(uiHeaderFont);
      if(uiBackgroundBrush)DeleteObject(uiBackgroundBrush);
      if(uiPanelBrush)DeleteObject(uiPanelBrush);
      PostQuitMessage(0);return 0;
  }
  return DefWindowProcW(hwnd,msg,w,l);
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR,int show){
  WNDCLASSW wc{};wc.lpfnWndProc=wndProc;wc.hInstance=inst;wc.lpszClassName=L"MegaDriveAudioPlayerClass";
  wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
  if(!RegisterClassW(&wc))return 1;
  windowHandle=CreateWindowExW(0,wc.lpszClassName,L"Sonic Soundtracker Desktop v0.84",WS_OVERLAPPEDWINDOW,
    CW_USEDEFAULT,CW_USEDEFAULT,980,810,nullptr,nullptr,inst,nullptr);
  if(!windowHandle)return 2;
  ShowWindow(windowHandle,show);UpdateWindow(windowHandle);
  audioThread=std::thread(audioWorker);
  MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
  running=false;if(audioThread.joinable())audioThread.join();return 0;
}
