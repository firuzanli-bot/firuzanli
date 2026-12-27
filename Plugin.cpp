#include "DistrhoPlugin.hpp"
#include "Core.hpp"
START_NAMESPACE_DISTRHO
class Perde : public Plugin {
  Tuner t; float val[pCount];
public:
  Perde() : Plugin(pCount,0,0) {
    for(float& v:val) v=0;
    val[pKarar]=7; val[pSpeed]=30; val[pAmount]=100; val[pMix]=100; val[pRef]=440; val[pCur]=val[pTarget]=val[pMidi]=-1;
    t.reset(getSampleRate()); setLatency(t.latency()); apply();
  }
protected:
  const char* getLabel() const override { return "MaqamTune"; }
  const char* getMaker() const override { return "MaqamTune"; }
  const char* getLicense() const override { return "ISC"; }
  uint32_t getVersion() const override { return d_version(0,1,0); }
  void initParameter(uint32_t i, Parameter& p) override {
    static const char* nm[]={"Maqam","Key","Speed","Amount","Mix","Hard","Reference"};
    static const float lo[]={0,0,0,0,0,0,380}, hi[]={kNumMakams-1,11,200,100,100,1,500};
    p.hints=kParameterIsAutomatable;
    if(i<pOff0){ p.name=nm[i]; p.symbol=nm[i]; p.ranges.min=lo[i]; p.ranges.max=hi[i];
      if(i==pMakam||i==pKarar) p.hints|=kParameterIsInteger; if(i==pHard) p.hints|=kParameterIsBoolean; }
    else if(i==pByp){ p.name="Bypassed notes"; p.symbol="bypass"; p.hints|=kParameterIsInteger; p.ranges.min=0; p.ranges.max=4095; }
    else if(i<pByp){ p.name=String("Degree ")+String(int(i-pOff0+1)); p.symbol=String("off")+String(int(i-pOff0)); p.ranges.min=-60; p.ranges.max=60; }
    else { p.hints=kParameterIsOutput; p.name=i==pCur?"Voice":i==pTarget?"Target":"Note"; p.symbol=i==pCur?"cur":i==pTarget?"tgt":"note"; p.ranges.min=-1; p.ranges.max=1200; }
    p.ranges.def=val[i];
  }
  float getParameterValue(uint32_t i) const override { return val[i]; }
  void setParameterValue(uint32_t i, float v) override { val[i]=v; apply(); }
  void apply() {
    t.makam=std::min(std::max((int)(val[pMakam]+0.5f),0),kNumMakams-1); t.karar=(int)(val[pKarar]+0.5f);
    t.speed=val[pSpeed]; t.amount=val[pAmount]*0.01f; t.mix=val[pMix]*0.01f; t.hard=val[pHard]>0.5f; t.ref=val[pRef]; t.bypass=(int)(val[pByp]+0.5f);
    for(int i=0;i<12;++i) t.off[i]=val[pOff0+i];
  }
  void activate() override { t.reset(getSampleRate()); }
  void sampleRateChanged(double s) override { t.reset(s); setLatency(t.latency()); }
  void run(const float** in, float** out, uint32_t n) override {
    t.process(in[0],in[1],out[0],out[1],(int)n); val[pCur]=t.cur; val[pTarget]=t.tgt; val[pMidi]=t.midi;
  }
};
Plugin* createPlugin() { return new Perde(); }
END_NAMESPACE_DISTRHO
