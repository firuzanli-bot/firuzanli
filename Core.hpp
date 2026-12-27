#pragma once
#include <cmath>
#include <cstring>
#include <algorithm>
struct Makam { const char* name; int group; int n; float v[12]; };   // group 0: Türk (koma), 1: Arap (sent), 2: Batı (sent)
static const Makam kMakams[] = {
 {"Rast",0,7,{0,9,17,22,31,40,48}}, {"Ushshaq",0,7,{0,8,13,22,31,35,44}}, {"Beyati",0,7,{0,8,13,22,31,35,44}},
 {"Huseyni",0,7,{0,8,13,22,31,39,44}}, {"Hijaz",0,7,{0,5,17,22,31,39,44}}, {"Humayun",0,7,{0,5,17,22,31,35,44}},
 {"Zirguleli Hijaz",0,7,{0,5,17,22,31,36,48}}, {"Nihavend",0,7,{0,9,13,22,31,35,44}}, {"Kurdi",0,7,{0,4,13,22,31,35,44}},
 {"Buselik",0,7,{0,9,13,22,31,35,44}}, {"Mahur",0,7,{0,9,18,22,31,40,49}}, {"Segah",0,7,{0,5,14,22,31,36,48}},
 {"Huzzam",0,7,{0,5,14,19,31,36,45}}, {"Saba",0,8,{0,8,13,18,31,35,44,49}}, {"Karcigar",0,7,{0,8,13,22,27,39,44}},
 {"Suzinak",0,7,{0,9,17,22,31,36,48}}, {"Nikriz",0,7,{0,9,14,26,31,40,44}},
 {"Rast",1,7,{0,200,350,500,700,900,1050}}, {"Bayati",1,7,{0,150,300,500,700,800,1000}}, {"Saba",1,7,{0,150,300,400,700,800,1000}},
 {"Hijaz",1,7,{0,100,400,500,700,800,1000}}, {"Sikah",1,7,{0,150,350,550,700,850,1050}}, {"Nahawand",1,7,{0,200,300,500,700,800,1000}},
 {"Kurd",1,7,{0,100,300,500,700,800,1000}}, {"Ajam",1,7,{0,200,400,500,700,900,1100}}, {"Nawa Athar",1,7,{0,200,300,600,700,800,1100}},
 {"Chromatic",2,12,{0,100,200,300,400,500,600,700,800,900,1000,1100}},
 {"Major",2,7,{0,200,400,500,700,900,1100}},
 {"Minor",2,7,{0,200,300,500,700,800,1000}},
 {"Harmonic Minor",2,7,{0,200,300,500,700,800,1100}},
 {"Melodic Minor",2,7,{0,200,300,500,700,900,1100}},
 {"Dorian",2,7,{0,200,300,500,700,900,1000}},
 {"Phrygian",2,7,{0,100,300,500,700,800,1000}},
 {"Lydian",2,7,{0,200,400,600,700,900,1100}},
 {"Mixolydian",2,7,{0,200,400,500,700,900,1000}},
 {"Locrian",2,7,{0,100,300,500,600,800,1000}},
 {"Major Penta",2,5,{0,200,400,700,900}},
 {"Minor Penta",2,5,{0,300,500,700,1000}},
 {"Blues",2,6,{0,300,500,600,700,1000}},
 {"Whole Tone",2,6,{0,200,400,600,800,1000}},
 {"Diminished",2,8,{0,200,300,500,600,800,900,1100}},
};
static const int kNumMakams = sizeof(kMakams)/sizeof(kMakams[0]);
static inline float degreeCents(int m, int i) { const Makam& k = kMakams[m]; return k.group == 0 ? k.v[i]*1200.f/53.f : k.v[i]; }
static inline float wrapCents(float c) { return c - 1200.f*std::floor((c+600.f)/1200.f); }

struct Tuner {
  static const int N = 1<<16, M = 1024;                 // M: detection window (about 24 kHz)
  float last[3] = {}; int li = 0, miss = 0;
  float bufL[N], bufR[N]; int wp = 0, hop = 0; double sr = 48000;
  float period = 240, hz = 0, shift = 0, mixS = 1, del = 400, del2 = 0, fade = 0, fadeLen = 1; int degree = -1;
  float slow = 1e9f, away = 0, cur = -1, tgt = -1, midi = -1;   // midi: absolute output note
  int makam = 0, karar = 7; float speed = 30, amount = 1, mix = 1, ref = 440, off[12] = {}; bool hard = false; int bypass = 0;
  void reset(double s) { sr = s; std::memset(bufL,0,sizeof bufL); std::memset(bufR,0,sizeof bufR); wp=hop=0; del=400; fade=0; shift=0; hz=0; degree=-1; cur=tgt=-1; li=miss=0; last[0]=last[1]=last[2]=0; mixS=mix; }
  int latency() const { return (int)(sr*0.008); }

  void lost() { if (++miss > 3) { hz = 0; li = 0; last[0]=last[1]=last[2]=0; } }   // ride over short dropouts
  void found(float f, float fs) {                       // median of 3 rejects single octave jumps
    miss = 0; last[li%3] = f; ++li; float m = f;
    if (li >= 3) m = std::max(std::min(last[0],last[1]), std::min(std::max(last[0],last[1]),last[2]));
    hz = m; period = (float)(sr/m); (void)fs; }
  void detect() {                                       // McLeod pitch method
    float x[M]; double e = 0, mean = 0;
    const int step = std::max(1,(int)(sr/24000.0+0.5)); const double fs = sr/step;
    for (int i=0;i<M;++i){ float a=0; for(int j=0;j<step;++j){ int p=(wp-(M-i)*step+j+1)&(N-1); a+=bufL[p]+bufR[p]; } x[i]=a/(2*step); mean+=x[i]; }
    mean/=M; for (int i=0;i<M;++i){ x[i]-=(float)mean; e+=x[i]*x[i]; }
    if (e/M < 1e-5) { lost(); return; }
    const int lo = std::max(2,(int)(fs/1000)), hi = std::min(M/2,(int)(fs/65));
    float n[M/2+2] = {}; float best = 0;
    for (int t=lo-1;t<=hi;++t){ float a=0,m=0; for(int i=0;i<M-t;++i){a+=x[i]*x[i+t]; m+=x[i]*x[i]+x[i+t]*x[i+t];} n[t]= m>0?2*a/m:0; }
    bool crossed=false; for(int t=lo;t<hi;++t){ if(n[t]<0) crossed=true; if((crossed||n[lo]<0.5f) && n[t]>n[t-1]&&n[t]>=n[t+1]) best=std::max(best,n[t]); }
    if (best < 0.6f) { lost(); return; }
    crossed=false;
    for(int t=lo;t<hi;++t){ if(n[t]<0) crossed=true;
      if((crossed||n[lo]<0.5f) && n[t]>n[t-1]&&n[t]>=n[t+1]&&n[t]>=0.9f*best){
        float a=n[t-1],b=n[t],c=n[t+1], d=a-2*b+c, f=d!=0?0.5f*(a-c)/d:0;
        found((float)(fs/(t+f)),(float)fs); return; } }
    lost();
  }
  float target(float dt) {                              // returns wanted shift in cents
    if (hz <= 0) { cur = tgt = midi = -1; degree = -1; slow = 1e9f; return 0; }
    midi = 69.f+12.f*std::log2(hz/ref);
    const float tonic = ref*std::pow(2.f,(karar-9)/12.f);
    const float c = 1200.f*std::log2(hz/tonic);
    // a move that stays away for about 85 ms is a new note; vibrato swings back sooner
    const float gap = c - slow;
    if (std::fabs(gap) < 45 || gap*away < 0) away = 0; else away += gap > 0 ? dt : -dt;
    if (std::fabs(gap) > 130 || std::fabs(away) > 0.085f) { slow = c; away = 0; } else slow += (c-slow)*(1.f-std::exp(-dt/0.12f));
    int best=0; float bd=1e9f;
    for(int i=0;i<kMakams[makam].n;++i){ float d=std::fabs(wrapCents(degreeCents(makam,i)+off[i]-slow)); if(d<bd){bd=d;best=i;} }
    if (degree>=0 && degree<kMakams[makam].n && degree!=best &&
        std::fabs(wrapCents(degreeCents(makam,degree)+off[degree]-slow)) < bd+30) best=degree;   // hysteresis
    degree=best;
    const float diff = wrapCents(degreeCents(makam,best)+off[best]-c);
    cur = c - 1200.f*std::floor(c/1200.f); tgt = cur + diff; tgt -= 1200.f*std::floor(tgt/1200.f);
    // bypass: the sung key or the target key is switched off (keys counted from Do)
    auto key=[&](float rel){ int s=(int)std::floor(karar+rel/100.f+0.5f)%12; return s<0?s+12:s; };
    if (bypass & ((1<<key(c)) | (1<<key(degreeCents(makam,best)+off[best])))) { tgt=-1; return 0; }
    midi += diff*(hard?1.f:amount)/100.f;
    return diff*(hard?1.f:amount);
  }
  static float tap(const float* b, int w, float d) {    // cubic interpolation
    float p = w - d + N; int i=(int)p; float f=p-i;
    float a=b[(i-1)&(N-1)], c0=b[i&(N-1)], c1=b[(i+1)&(N-1)], c2=b[(i+2)&(N-1)];
    return c0+0.5f*f*(c1-a+f*(2*a-5*c0+4*c1-c2+f*(3*(c0-c1)+c2-a)));
  }
  void process(const float* inL, const float* inR, float* outL, float* outR, int frames) {
    float want = 0; const int H = 256;
    for (int s=0;s<frames;++s) {
      const float l=std::isfinite(inL[s])?inL[s]:0.f, r=std::isfinite(inR[s])?inR[s]:0.f;
      bufL[wp]=l; bufR[wp]=r;
      if (++hop >= H) { hop=0; detect(); }
      if ((hop & 31) == 0) {
        const float dt = 32.f/(float)sr; want = target(dt);
        const float ms = hard?0.f:speed;
        const float k = ms<=0?1.f:1.f-std::exp(-dt/(ms*0.001f));
        shift += (want-shift)*k;
      }
      const float ratio = std::pow(2.f, shift/1200.f);
      del += 1.f-ratio; if (fade>0) del2 += 1.f-ratio;
      // jump exactly one period so the splice stays in phase
      const float P = std::min(std::max(period,32.f),(float)(sr/60)), mn = 32.f, mid = (float)latency();
      const float lowLim = std::max(mn, mid-0.5f*P-32), highLim = lowLim+P+64;
      if (fade<=0 && (del<lowLim || del>highLim)) {
        del2=del; while(del<lowLim) del+=P; while(del>highLim) del-=P;
        fadeLen=std::min(P,384.f); fade=fadeLen; }
      float yl=tap(bufL,wp,del), yr=tap(bufR,wp,del);
      if (fade>0) { const float g=fade/fadeLen; yl+=(tap(bufL,wp,std::max(2.f,del2))-yl)*g; yr+=(tap(bufR,wp,std::max(2.f,del2))-yr)*g; fade-=1; }
      const int dp=(wp-latency())&(N-1);
      outL[s]=bufL[dp]+(yl-bufL[dp])*mixS; outR[s]=bufR[dp]+(yr-bufR[dp])*mixS; mixS+=(mix-mixS)*0.002f;
      wp=(wp+1)&(N-1);
    }
  }
};
