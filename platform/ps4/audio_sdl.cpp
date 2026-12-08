/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "audio/audiodevice.h"
#include "audio_sdl.h"
#include <SDL.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>
#ifdef OPENTS_PS4_HOST_TEST
#include <cstdlib>
#include <vector>
#include <string>
#endif

namespace {
std::atomic<bool> GameplayMark{false};
class SDLAudioDevice final : public AudioDeviceClass {
    SDL_AudioDeviceID Device=0;
    SDL_AudioSpec Spec{};
    RenderCallback Render=nullptr;
    void *Context=nullptr;
    bool Initialized=false;
    std::atomic<bool> Started{false};
    std::atomic<unsigned long long> Callbacks{0}, Frames{0}, Nonzero{0}, Invalid{0};
    std::atomic<unsigned> Peak{0};
    bool Gameplay=false;
    unsigned long long GameFrames=0,GameNonzero=0;
#ifdef OPENTS_PS4_HOST_TEST
    std::vector<float> Capture;
    size_t Captured=0;
    std::string CapturePath;
    bool CaptureGameOnly=false;
#endif
    static void Callback(void *context,Uint8 *bytes,int length) {
        auto &self=*static_cast<SDLAudioDevice *>(context);
        if(length<=0) return;
        std::memset(bytes,0,static_cast<size_t>(length));
        unsigned framebytes=sizeof(float)*self.Spec.channels;
        if(!self.Started.load(std::memory_order_acquire)||!self.Render||length<=0||
            !framebytes||static_cast<unsigned>(length)%framebytes) return;
        if(GameplayMark.exchange(false,std::memory_order_acq_rel)) {
            self.Gameplay=true;self.GameFrames=self.Frames.load();self.GameNonzero=self.Nonzero.load();
#ifdef OPENTS_PS4_HOST_TEST
            if(self.CaptureGameOnly) self.Captured=0;
#endif
        }
        unsigned frames=static_cast<unsigned>(length)/framebytes;
        auto output=reinterpret_cast<float *>(bytes);
        self.Render(self.Context,output,frames);
        unsigned nonzero=0,invalid=0,peak=0;
        for(unsigned i=0;i<frames*self.Spec.channels;++i) {
            float sample=output[i];
            if(!std::isfinite(sample)) {sample=0;++invalid;}
            sample=std::max(-1.0f,std::min(1.0f,sample));output[i]=sample;
            float magnitude=sample<0?-sample:sample;
            if(magnitude>0.000001f) ++nonzero;
            peak=std::max(peak,static_cast<unsigned>(magnitude*1000000.0f));
        }
#ifdef OPENTS_PS4_HOST_TEST
        size_t count=std::min(self.Capture.size()-self.Captured,size_t(frames*self.Spec.channels));
        if(count) {std::memcpy(self.Capture.data()+self.Captured,output,count*sizeof(float));self.Captured+=count;}
#endif
        self.Callbacks.fetch_add(1,std::memory_order_relaxed);
        self.Frames.fetch_add(frames,std::memory_order_relaxed);
        self.Nonzero.fetch_add(nonzero,std::memory_order_relaxed);
        self.Invalid.fetch_add(invalid,std::memory_order_relaxed);
        if(peak>self.Peak.load(std::memory_order_relaxed)) self.Peak.store(peak,std::memory_order_relaxed);
    }
#ifdef OPENTS_PS4_HOST_TEST
    void Save_Capture() {
        if(CapturePath.empty()||!Captured) return;
        FILE *f=std::fopen(CapturePath.c_str(),"wb");if(!f) return;
        auto u16=[&](unsigned n){std::fputc(n&255,f);std::fputc((n>>8)&255,f);};
        auto u32=[&](unsigned n){u16(n&65535);u16(n>>16);};
        unsigned size=static_cast<unsigned>(Captured*2);
        std::fwrite("RIFF",1,4,f);u32(36+size);std::fwrite("WAVEfmt ",1,8,f);u32(16);
        u16(1);u16(Spec.channels);u32(Spec.freq);u32(Spec.freq*Spec.channels*2);u16(Spec.channels*2);u16(16);
        std::fwrite("data",1,4,f);u32(size);
        for(size_t i=0;i<Captured;++i) u16(static_cast<unsigned short>(static_cast<short>(Capture[i]*32767.0f)));
        bool ok=std::ferror(f)==0;std::fclose(f);
        std::fprintf(stderr,"PS4_HOST_AUDIO_CAPTURE samples=%zu saved=%d\n",Captured,ok);
    }
#endif
public:
    ~SDLAudioDevice() override {Close();}
    bool Open(unsigned rate,unsigned channels,RenderCallback render,void *context) override {
        Close();
        if(rate!=48000||channels!=2||!render) return false;
        if(SDL_InitSubSystem(SDL_INIT_AUDIO)) {std::fprintf(stderr,"PS4_AUDIO_INIT_FAILED %s\n",SDL_GetError());return false;}
        Initialized=true;
        SDL_AudioSpec wanted{};wanted.freq=rate;wanted.channels=channels;
        wanted.format=AUDIO_F32SYS;wanted.samples=1024;wanted.callback=Callback;wanted.userdata=this;
        Render=render;Context=context;Callbacks=0;Frames=0;Nonzero=0;Invalid=0;Peak=0;
        Gameplay=false;GameFrames=0;GameNonzero=0;GameplayMark=false;
        // No allowed changes: the engine callback always receives float stereo at 48 kHz.
        Device=SDL_OpenAudioDevice(nullptr,0,&wanted,&Spec,0);
        if(!Device||Spec.format!=AUDIO_F32SYS||Spec.channels!=channels||Spec.freq!=int(rate)) {
            std::fprintf(stderr,"PS4_AUDIO_OPEN_FAILED %s\n",SDL_GetError());Close();return false;
        }
#ifdef OPENTS_PS4_HOST_TEST
        const char *path=SDL_getenv("OPENTS_PS4_AUDIO_CAPTURE");CapturePath=path?path:"";Captured=0;
        CaptureGameOnly=SDL_getenv("OPENTS_PS4_AUDIO_CAPTURE_GAMEPLAY")!=nullptr;
        if(path) {
            const char *seconds=SDL_getenv("OPENTS_PS4_AUDIO_CAPTURE_SECONDS");
            unsigned duration=seconds?std::clamp(std::atoi(seconds),1,120):12;
            Capture.assign(size_t(rate)*channels*duration,0);
        } else Capture.clear();
#endif
        std::fprintf(stderr,"PS4_AUDIO_OPEN driver=%s rate=%d channels=%u format=0x%x period=%u\n",SDL_GetCurrentAudioDriver(),Spec.freq,Spec.channels,Spec.format,Spec.samples);
        return true;
    }
    void Close() override {
        if(Device) {
            Stop();SDL_CloseAudioDevice(Device);Device=0;
            std::fprintf(stderr,"PS4_AUDIO_SUMMARY callbacks=%llu frames=%llu nonzero=%llu peak=%.6f invalid=%llu\n",
                Callbacks.load(),Frames.load(),Nonzero.load(),Peak.load()/1000000.0,Invalid.load());
            if(Gameplay) std::fprintf(stderr,"PS4_AUDIO_GAMEPLAY frames=%llu nonzero=%llu\n",Frames.load()-GameFrames,Nonzero.load()-GameNonzero);
#ifdef OPENTS_PS4_HOST_TEST
            Save_Capture();Capture.clear();CapturePath.clear();Captured=0;
#endif
        }
        Render=nullptr;Context=nullptr;
        if(Initialized) {SDL_QuitSubSystem(SDL_INIT_AUDIO);Initialized=false;}
    }
    bool Start() override {
        if(!Device) return false;
        Started.store(true,std::memory_order_release);SDL_PauseAudioDevice(Device,0);
        return SDL_GetAudioDeviceStatus(Device)==SDL_AUDIO_PLAYING;
    }
    void Stop() override {Started.store(false,std::memory_order_release);if(Device) SDL_PauseAudioDevice(Device,1);}
    bool Is_Open() const override {return Device!=0;}
    bool Is_Running() const override {return Device&&Started.load(std::memory_order_acquire)&&SDL_GetAudioDeviceStatus(Device)==SDL_AUDIO_PLAYING;}
    bool Is_Lost() const override {return Device&&Started.load(std::memory_order_acquire)&&SDL_GetAudioDeviceStatus(Device)==SDL_AUDIO_STOPPED;}
    unsigned Rate() const override {return Spec.freq;}
    unsigned Channels() const override {return Spec.channels;}
    unsigned Period_Frames() const override {return Spec.samples;}
    unsigned Periods() const override {return 2;}
    char const *Name() const override {return "SDL2 PS4 audio";}
};
}
// Retain the engine's existing factory ABI; this target supplies SDL instead.
std::unique_ptr<AudioDeviceClass> Audio_Create_Miniaudio_Device() {return std::unique_ptr<AudioDeviceClass>(new(std::nothrow) SDLAudioDevice);}
void PS4_Audio_Gameplay_Begin() {GameplayMark.store(true,std::memory_order_release);}
