// Otoform, TNOTawa. GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace oto {
constexpr double pi = 3.141592653589793;
inline double ratio(double semitones) { return std::exp2(semitones / 12.0); }
inline float midi(double hz) { return float(69 + 12 * std::log2(hz / 440)); }

struct Frame {
  float note = 0, energy = 0;
  double cycles = 0;
};

struct Clip {
  int rate = 44100, hop = 441;
  std::vector<float> left, right;
  std::vector<Frame> frames;
  float root = 60, loop = .45f, length = .35f;
  int size() const { return int(left.size()); }

  // Cumulative mean normalized difference, on a low-passed analysis copy.
  // Select the first convincing period instead of a louder harmonic.
  static float detect(const float* x, int n, double sr, float& energy) {
    double sum = 0, mean = 0;
    for (int i = 0; i < n; ++i) mean += x[i];
    mean /= n;
    for (int i = 0; i < n; ++i) sum += (x[i] - mean) * (x[i] - mean);
    energy = float(std::sqrt(sum / n));
    if (energy < 0.00005f) return 0;
    int minLag = std::max(2, int(sr / 1250));
    int maxLag = std::min(n / 2, int(sr / 50));
    std::vector<float> diff(maxLag + 1, 1);
    double total = 0;
    int best = 0;
    for (int t = 1; t <= maxLag; ++t) {
      float d = 0;
      for (int j = 0; j < n - maxLag; ++j) {
        float v = x[j] - x[j + t];
        d += v * v;
      }
      total += d;
      diff[t] = float(d * t / std::max(1e-20, total));
      if (t > minLag && diff[t-1] <= diff[t] && diff[t-1] < diff[best]) {
        best = t-1;
        if (diff[best] < .13f) break;
      }
    }
    if (!best || diff[best] > .32f) return 0;
    float a = diff[best-1], b = diff[best], c = diff[best+1];
    return midi(sr / (best + .5 * (a-c) / std::max(1.e-8f, a+c-2*b)));
  }

  void analyse() {
    hop = std::max(1, rate / 100);
    const int stride = std::max(1, rate / 11025);
    const double sr = double(rate) / stride;
    int n = std::min(size() / stride, int(sr * .046));
    frames.assign(size() / hop + 2, {});
    root = 60;
    loop=.45f;
    length=.35f;
    if (n < 32) return;
    std::vector<float> mono(size() / stride, 0);
    double el = 0, er = 0;
    for (float v : left) el += v*v;
    for (float v : right) er += v*v;
    const auto& src = er > el ? right : left;
    for (int i = 0; i < int(mono.size()); ++i)
      for (int j = 0; j < stride; ++j) mono[i] += src[i*stride+j] / stride;
    float peak = 0;
    for (int i = 0; i < int(frames.size()); ++i) {
      int x = std::clamp(i*hop/stride - n/2, 0, int(mono.size())-n);
      auto& f = frames[i];
      f.note = detect(mono.data()+x, n, sr, f.energy);
      peak = std::max(peak, f.energy);
    }
    std::vector<float> voiced;
    const auto raw = frames;
    for (int i = 0; i < int(frames.size()); ++i) {
      auto& f = frames[i];
      if (f.energy < peak * .025f) f.note = 0;
      else if (i && i+1 < int(frames.size())) {
        float a = raw[i-1].note, b = raw[i+1].note;
        if (a && b && std::abs(a-b) < 2 && std::abs(a-f.note) > 4)
          f.note = (a+b)*.5f;
      }
      if (f.note) voiced.push_back(f.note);
    }
    if (!voiced.empty()) {
      auto mid = voiced.begin()+voiced.size()/2;
      std::nth_element(voiced.begin(), mid, voiced.end());
      root = *mid;
    }
    rebuild();
    // Prefer the longest stable, audible vowel after the attack.
    int best = 0, start = 0;
    for (int i = 1; i < int(frames.size()); ++i) {
      if (!frames[i].note || frames[i].energy < peak*.18f ||
          std::abs(frames[i].note-frames[i-1].note) > .55f) start = i;
      if (i-start > best) {
        best = i-start;
        if (best >= 5) {
          loop = (start + .20f*best)*hop/size();
          length = std::min(1.f-loop, .65f*best*hop/size());
        }
      }
    }
  }

  void rebuild() {
    double phase = 0;
    for (auto& f : frames) {
      f.cycles = phase;
      phase += hop * (f.note ? 440 * ratio(f.note-69) : 100) / rate;
    }
  }
  float pitch(double pos) const {
    if (frames.empty()) return 0;
    double p = std::clamp(pos / hop, 0., double(frames.size()-1));
    int i = int(p);
    float a = frames[i].note;
    if (i+1 == int(frames.size()) || !a || !frames[i+1].note) return a;
    return float(a+(frames[i+1].note-a)*(p-i));
  }
  double phaseAt(double pos) const {
    double p = std::clamp(pos / hop, 0., double(frames.size()-1));
    int i = std::min(int(p), int(frames.size())-2);
    return frames[i].cycles+(p-i)*(frames[i+1].cycles-frames[i].cycles);
  }
  // Find the nearest matching phase without snapping to a sample boundary.
  double align(double pos, double phase) const {
    if (frames.size()<2) return pos;
    double here = phaseAt(pos);
    double target = phase + std::round(here-phase);
    int i = std::clamp(int(pos/hop), 0, int(frames.size())-2);
    while (i>0 && frames[i].cycles>target) --i;
    while (i+2<int(frames.size()) && frames[i+1].cycles<target) ++i;
    return hop*(i + (target-frames[i].cycles)/std::max(1.e-9,frames[i+1].cycles-frames[i].cycles));
  }
};

// Windowed sinc with a variable cutoff when reading above the source rate.
struct Sinc {
  static constexpr int resolution = 1024, radius = 10;
  float table[resolution*radius+1];
  Sinc() {
    table[0] = 1;
    for (int i = 1; i <= resolution*radius; ++i) {
      double x = pi*i/resolution;
      table[i] = float(std::sin(x)/x*(.5+.5*std::cos(x/radius)));
    }
  }
  float read(const std::vector<float>& x, double p, double step, int lo, int hi) const {
    if (p < lo || p >= hi) return 0;
    double cutoff = std::min(1., 1./std::max(.001,std::abs(step)));
    int width = std::min(48, int(radius/cutoff));
    float out = 0, sum = 0;
    for (int i=std::max(lo,int(p)-width+1); i<std::min(hi,int(p)+width+1); ++i) {
      int k = int(std::abs(p-i)*cutoff*resolution+.5);
      float w = table[std::min(k,resolution*radius)];
      sum += w;
      out += x[i]*w;
    }
    return out / std::max(.5f,sum);
  }
};
inline const Sinc interpolation;

struct Params {
  float target=60, root=60, flatten=0, enhance=0, speed=1, formant=0;
  float crossfade=8, start=0, end=1, loopStart=0, loopLength=1, scrub=0, noise=0;
  bool stretch=false, preserve=false, reverse=false, repeat=false, bounce=false;
};

inline double transpose(const Params& p, float f0) {
  double amount = (1-p.flatten)*(1+p.enhance)-1;
  return p.target-p.root + (f0 ? (f0-p.root)*amount : 0.);
}

// Both ends use the same overlap. Keep it inside the loop and leave at
// least half a cycle of playback, even for extremely short loops.
struct LoopSeam {
  double a, b, fade;
  bool bounce;

  LoopSeam(double start, double end, double ms, double rate, bool pingPong, double period=0)
    : a(start), b(end), fade(std::clamp(rate*ms*.001,0.,(end-start)*.5)), bounce(pingPong) {
    // Match the two phases on sustained notes without overriding a zero fade.
    if (!bounce && period>0 && fade>period*.5 && b-a>3*period) {
      double matched=b-a-std::round((b-a-fade)/period)*period;
      if (matched>period*.25 && matched<=(b-a)*.5) fade=matched;
    }
  }
  double wrap(double pos,int& dir) const {
    if (dir>0 && pos>=b) {
      if (bounce) { dir=-1; return std::max(a,b-1-fade); }
      return a+fade+std::fmod(pos-b,b-a-fade);
    }
    if (dir<0 && pos<a) {
      if (bounce) { dir=1; return a+fade; }
      return b-fade-std::fmod(a-pos,b-a-fade);
    }
    return pos;
  }

  float read(const std::vector<float>& audio, double pos, double step, int lo, int hi, int dir) const {
    float value=interpolation.read(audio,pos,step,lo,hi);
    if (fade<=0) return value;
    double distance=dir>0 ? b-pos : pos-a;
    if (distance>=fade || distance<0) return value;
    double into=fade-distance;
    double other=dir>0 ? (bounce ? b-1-into : a+into)
                       : (bounce ? a+into : b-into);
    other=std::clamp(other,a,std::max(a,b-1));
    double gain=.5-.5*std::cos(pi*into/fade);
    return value+float(gain)*(interpolation.read(audio,other,step,lo,hi)-value);
  }
};

struct Grain {
  double position=0, step=0, age=1, increment=1;
};
struct Head {
  bool first=true;
  double cursor=0, pitchStep=0, prevScrub=0, phase=0, next=0;
  float gate=1;
  int direction=1, slot=0;
  bool done=true;
  Grain grains[8];
  void reset(const Clip& c, const Params& p, double offset=0) {
    *this = Head{};
    direction=p.reverse ? -1 : 1;
    double a = std::min(double(p.start),double(p.end))*(c.size()-1);
    double b = std::max(double(p.start),double(p.end))*(c.size()-1);
    cursor = direction>0 ? a+(b-a)*offset : b-(b-a)*offset;
    cursor=std::clamp(cursor+p.scrub*(b-a),a,b);
    prevScrub = p.scrub;
    done = false;
  }

  void render(const Clip& c, const Params& p, double outputRate, bool right, float* dst, int count) {
    if (done || c.size()<2) return;
    int lo = int(std::min(p.start,p.end)*(c.size()-1));
    int hi = std::max(lo+1, int(std::max(p.start,p.end)*(c.size()-1))+1);
    double a = std::clamp(double(p.loopStart)*c.size(),double(lo),double(hi-1));
    double b = std::min(double(hi), a + std::max(1.,double(p.loopLength)*c.size()));
    const auto& data = right && !c.right.empty() ? c.right : c.left;
    double sr = c.rate/outputRate;
    double scrub = (p.scrub-prevScrub)*(hi-lo)/std::max(1,count);
    prevScrub = p.scrub;
    if (!p.bounce) direction=p.reverse ? -1 : 1;
    float f0 = c.pitch(cursor);
    double step = sr*ratio(std::clamp(transpose(p,f0),-60.,60.));
    if (!pitchStep) pitchStep=step;
    double glide=(step-pitchStep)/std::max(1,count);
    double timbre = ratio(p.formant) * (p.preserve ? sr : step);
    double period = c.rate/(f0 ? 440*ratio(f0-69) : 100.);
    bool granular = p.stretch || p.preserve || p.formant!=0 || p.speed!=1;
    double seamNote = p.repeat ? c.pitch(std::max(a,b-1)) : 0;
    double seamPeriod = seamNote ? c.rate/(440*ratio(seamNote-69)) : 0;
    LoopSeam seam(a,b,p.repeat ? p.crossfade : 0,c.rate,p.bounce,seamPeriod);
    float threshold = .0002f * std::pow(100.f,p.noise);
    for (int j=0; j<count && !done; ++j) {
      pitchStep += glide;
      double inc = (p.stretch ? sr : pitchStep)*p.speed;
      if (p.repeat) cursor=seam.wrap(cursor,direction);
      double delta = direction*inc+scrub;
      if (cursor<lo || cursor>=hi) {
        if (scrub!=0 || p.scrub!=0 || p.repeat) cursor=std::clamp(cursor,double(lo),double(hi-1));
        else { done=true; break; }
      }
      float v = 0;
      if (!granular) {
        v=seam.read(data,cursor,delta,lo,hi,direction);
        next=0;
        first=true;
      }
      else {
        // Pitch-synchronous overlap-add. Grain spacing sets F0, intra-grain
        // read speed sets the spectral envelope, cursor sets word duration.
        if (next<=0) {
          double spacing = std::max(2.,period/pitchStep);
          double half = std::max(spacing, std::min(3.*spacing,period/timbre));
          Grain& grain = grains[slot = (slot+1) % 8];
          double center = cursor + direction*half*inc;
          if (f0 && center>=lo && center<hi) center=c.align(center,phase);
          grain = {center-direction*half*timbre, direction*timbre, 0, .5/half};
          if (first) {
            first=false;
            phase=c.phaseAt(cursor);
            grain = {cursor,direction*timbre,.5,.5/half};
          }
          next+=spacing;
        }
        --next;
        float sum=0;
        for (auto& grain : grains) {
          if (grain.age>=1) continue;
          float w = float(.5-.5*std::cos(2*pi*grain.age));
          double pos=grain.position;
          int grainDirection=grain.step>=0 ? 1 : -1;
          if (p.repeat) {
            pos=seam.wrap(pos,grainDirection);
            grain.step=grainDirection*std::abs(grain.step);
            grain.position=pos;
          }
          v+=w*seam.read(data,pos,grain.step,lo,hi,grainDirection);
          sum+=w;
          grain.position+=grain.step;
          grain.age+=grain.increment;
        }
        v/=std::max(.2f,sum);
      }
      if (p.noise>0 && !c.frames.empty()) {
        float rms=c.frames[std::clamp(int(cursor/c.hop),0,int(c.frames.size()-1))].energy;
        float gain=std::clamp((rms-threshold*.4f)/threshold,0.f,1.f);
        gate+=(gain-gate)*float(std::min(1.,250./outputRate));
        v*=gate;
      }
      dst[j]+=v;
      cursor+=delta;
    }
  }
};
} // namespace oto
