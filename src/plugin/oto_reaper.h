// Otoform, TNOTawa. REAPER extension calls stay on the main thread.
#pragma once
#include "oto_host.h"
#include "sample_source.h"

namespace oto {
  struct Slide {
    double start, end, noteEnd;
    int key;
    float from, to;
    float offset(double time) const {
      double t=std::clamp((std::min(time,noteEnd)-start)/(end-start),0.,1.);
      return float(from+(to-from)*t);
    }
  };

  class Reaper : public HostClient, private juce::Timer {
    using Handle=void*;
    Handle context=nullptr;
    Handle (*query)(Handle,const char*)=nullptr;
    Handle (*parent)(Handle,int)=nullptr;
    int change=-1;
    Handle lastTrack=nullptr;
    struct Note { double start, end; int pitch; };
    struct Schedule {
      std::vector<Slide> slides;
      std::vector<Note> normal, marked;

      // An upstream MIDI effect can replace the channel before the VST3 sees it.
      // Only recover unambiguous slide attacks at the original sample position.
      bool slideAttack(int pitch, double time, double tolerance) const {
        auto matches=[&](const std::vector<Note>& notes) {
          auto it=std::lower_bound(notes.begin(),notes.end(),time-tolerance,
            [](const Note& n,double t){ return n.start<t; });
          for (;it!=notes.end() && it->start<=time+tolerance;++it)
            if (it->pitch==pitch) return true;
          return false;
        };
        return matches(marked) && !matches(normal);
      }
    };
    std::shared_ptr<const Schedule> schedule=std::make_shared<Schedule>();
    bool suppressed[15][128]{};

    void timerCallback() override { refresh(); }
    void refresh() {
      if (!context) return;
      auto project=parent(context,3);
      auto track=parent(context,1);
      if (!track) return;
      auto revision=GetProjectStateChangeCount(project);
      if (revision==change && track==lastTrack) return;
      lastTrack=track;
      change=revision;
      auto result=std::make_shared<Schedule>();
      auto& normal=result->normal;
      auto& marked=result->marked;
      for (int i=0;i<CountTrackMediaItems(track);++i) {
        Handle item=GetTrackMediaItem(track,i);
        if (!item || GetMediaItemInfo_Value(item,"B_MUTE")) continue;
        Handle take=GetActiveTake(item);
        if (!take || !TakeIsMIDI(take)) continue;
        int count=0;
        MIDI_CountEvts(take,&count,nullptr,nullptr);
        double begin=GetMediaItemInfo_Value(item,"D_POSITION");
        double finish=begin+GetMediaItemInfo_Value(item,"D_LENGTH");
        for (int j=0;j<count;++j) {
          bool muted=false;
          int channel=0, pitch=0;
          double a=0,b=0;
          if (!MIDI_GetNote(take,j,nullptr,&muted,&a,&b,&channel,&pitch,nullptr) || muted) continue;
          double x=std::max(begin,MIDI_GetProjTimeFromPPQPos(take,a));
          double y=std::min(finish,MIDI_GetProjTimeFromPPQPos(take,b));
          if (x<y) (channel==15 ? marked : normal).push_back({x,y,pitch});
        }
      }
      auto earlier=[](const Note& a,const Note& b){return a.start<b.start;};
      std::sort(normal.begin(),normal.end(),earlier);
      std::stable_sort(marked.begin(),marked.end(),earlier);
      // Chain by the held note, so a repeated key starts at its own pitch.
      std::vector<size_t> previous(normal.size(),marked.size());
      for (const auto& mark : marked) {
        auto it=std::upper_bound(normal.begin(),normal.end(),mark.start,
          [](double t,const Note& n){ return t<n.start; });
        while (it!=normal.begin()) {
          --it;
          if (it->end<=mark.start) continue;
          auto& last=previous[it-normal.begin()];
          float from=last<result->slides.size() ? result->slides[last].offset(mark.start) : 0.f;
          last=result->slides.size();
          result->slides.push_back({mark.start,mark.end,it->end,it->pitch,from,float(mark.pitch-it->pitch)});
          break;
        }
      }
      std::atomic_store(&schedule,std::shared_ptr<const Schedule>(result));
    }

#define OTO_REAPER_API(X) \
    X(int,CountSelectedMediaItems,(Handle)) \
    X(Handle,GetSelectedMediaItem,(Handle,int)) \
    X(Handle,GetActiveTake,(Handle)) \
    X(bool,TakeIsMIDI,(Handle)) \
    X(double,GetMediaItemInfo_Value,(Handle,const char*)) \
    X(Handle,CreateTakeAudioAccessor,(Handle)) \
    X(void,DestroyAudioAccessor,(Handle)) \
    X(double,GetAudioAccessorStartTime,(Handle)) \
    X(double,GetAudioAccessorEndTime,(Handle)) \
    X(int,GetAudioAccessorSamples,(Handle,int,int,double,int,double*)) \
    X(const char*,GetTakeName,(Handle)) \
    X(Handle,GetMediaItemTake_Source,(Handle)) \
    X(int,GetMediaSourceNumChannels,(Handle)) \
    X(double,GetMediaSourceSampleRate,(Handle)) \
    X(int,GetProjectStateChangeCount,(Handle)) \
    X(int,CountTrackMediaItems,(Handle)) \
    X(Handle,GetTrackMediaItem,(Handle,int)) \
    X(int,MIDI_CountEvts,(Handle,int*,int*,int*)) \
    X(bool,MIDI_GetNote,(Handle,int,bool*,bool*,double*,double*,int*,int*,int*)) \
    X(double,MIDI_GetProjTimeFromPPQPos,(Handle,double))
#define DECLARE_FN(type, name, args) type (*name) args = nullptr;
    OTO_REAPER_API(DECLARE_FN)
#undef DECLARE_FN

  public:
    void syncProjectNotes() {
      if (context && juce::MessageManager::getInstance()->isThisTheMessageThread()) {
        change=-1;
        refresh();
      }
    }
    ~Reaper() override { stopTimer(); }
    void attachHost(void* (*api)(void*,const char*),void* (*getParent)(void*,int),void* h) override {
      parent=getParent;
      query=api;
#define LOAD_FN(type,name,args) name=reinterpret_cast<decltype(name)>(query(h,#name)); if (!name) return;
      OTO_REAPER_API(LOAD_FN)
#undef LOAD_FN
#undef OTO_REAPER_API
      context=h;
      if (juce::MessageManager::getInstance()->isThisTheMessageThread()) refresh();
      startTimer(80);
    }
    void filterSlideNotes(juce::MidiBuffer& input, juce::MidiBuffer& scratch,
                          bool playing, double start, double sampleTime) {
      if (input.isEmpty()) return;
      auto notes=std::atomic_load(&schedule);
      scratch.clear();
      for (const auto event : input) {
        const auto* data=event.data;
        if (event.numBytes==3 && (data[0]&0xe0)==0x80 && data[1]<128) {
          int channel=data[0]&15;
          if (channel==15) continue;
          bool& skip=suppressed[channel][data[1]];
          if ((data[0]&0xf0)==0x90 && data[2]!=0) {
            skip=playing && notes->slideAttack(data[1],start+event.samplePosition*sampleTime,sampleTime);
            if (skip) continue;
          }
          else if (skip) {
            // A remapped slide release must not end an ordinary held note.
            skip=false;
            continue;
          }
        }
        scratch.addEvent(data,event.numBytes,event.samplePosition);
      }
      input.swapWith(scratch);
    }
    void slidesAt(double start, double end, std::array<vital::Sample::SlideValue,128>& offsets) const {
      auto list=std::atomic_load(&schedule);
      for (const auto& slide : list->slides) {
        if (slide.start>=end) break;
        if (slide.noteEnd<=start || slide.key<0 || slide.key>=128) continue;
        // Head::render ramps to the requested pitch over this slice.
        offsets[slide.key]={slide.offset(end),float((slide.noteEnd-start)/(end-start))};
      }
    }
    String readItem(vital::Sample& sample) {
      if (!context) return "Open the VST3 in REAPER or drop a file";
      auto project=parent(context,3);
      if (CountSelectedMediaItems(project)!=1) return "Select one audio item in REAPER";
      Handle item=GetSelectedMediaItem(project,0);
      auto take=item ? GetActiveTake(item) : nullptr;
      if (!take || TakeIsMIDI(take)) return "Select an audio item";
      auto source=GetMediaItemTake_Source(take);
      if (!source) return "Missing media source";
      int channels=std::clamp(GetMediaSourceNumChannels(source),1,2);
      int rate=int(GetMediaSourceSampleRate(source));
      if (rate<1000 || rate>384000) rate=48000;
      auto access=CreateTakeAudioAccessor(take);
      if (!access) return "Cannot read this take";
      std::unique_ptr<void,void(*)(void*)> release(access,DestroyAudioAccessor);
      double start=GetAudioAccessorStartTime(access);
      double length=std::min(GetMediaItemInfo_Value(item,"D_LENGTH"),GetAudioAccessorEndTime(access)-start);
      if (!(length*rate>=2 && length*rate<=vital::Sample::maxFrames)) return "Select a shorter audio item";
      int size=int(std::lround(length*rate));
      std::vector<double> data(4096*channels);
      std::vector<float> left(size), right(channels>1 ? size : 0);
      bool read=false;
      for (int i=0;i<size;i+=4096) {
        int n=std::min(4096,size-i);
        int status=GetAudioAccessorSamples(access,rate,channels,start+double(i)/rate,n,data.data());
        if (status<0) return "Cannot read audio";
        if (!status) continue;
        read=true;
        for (int j=0;j<n;++j) {
          left[i+j]=float(data[j*channels]);
          if (channels==2) right[i+j]=float(data[j*2+1]);
        }
      }
      if (!read) return "No readable audio in this item";
      sample.loadSample(left.data(),right.empty()?nullptr:right.data(),size,rate);
      auto name=GetTakeName(take);
      sample.setName(name && *name ? name : "REAPER item");
      sample.setLastBrowsedFile("");
      return {};
    }
  };
}
