#include "DistrhoUI.hpp"
#include "Core.hpp"
#include "Fonts.hpp"
#include <cstdio>
START_NAMESPACE_DISTRHO
static const float PI=3.14159265f, KX=24, KY=424, WW=928/36.f, WH=84, BW=17, BH=50;
static const char* kNotes[]={"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
static const int kWhite[]={0,2,4,5,7,9,11}, kBlack[]={1,3,6,8,10};
static const unsigned TQ=0x2FE0C4, TQD=0x3D2F6B, AC=0x8B63E8, BG=0x0B0B11, PANEL=0x15141D, LINE=0x2C2B39, TXT=0xEAF2F3, DIM=0xBCC9CF, INK=0x0B0B11;
struct Knob{int p; float x,y,lo,hi; const char* n; const char* f;};
static const Knob kn[]={{pSpeed,764,140,0,200,"Speed","%.0f ms"},{pAmount,884,140,0,100,"Amount","%.0f%%"},{pMix,764,274,0,100,"Mix","%.0f%%"},{pRef,884,274,380,500,"A ref","%.0f Hz"}};
class PerdeUI : public UI {
  float v[pCount]; int tab=0, drag=-1; double d0=0; float dv=0;
  float sd=0, glow=0; int shown=-1, pend=-1, stable=0;     // smoothed needle and note name
  static Color C(unsigned h,int a=255){ return Color((int)(h>>16)&255,(int)(h>>8)&255,(int)h&255,a); }
  void box(float x,float y,float w,float h,unsigned c,float r=8,int a=255){ beginPath(); roundedRect(x,y,w,h,r); fillColor(C(c,a)); fill(); }
  void label(float x,float y,const char* s,float size,unsigned c,int al=ALIGN_CENTER){ fontSize(size*1.17f); fillColor(C(c)); textAlign(al|ALIGN_MIDDLE); text(x,y,s,nullptr); }
  void arcLine(float x,float y,float r,float a,float b,unsigned c,float w){ beginPath(); arc(x,y,r,a,b,CW); strokeColor(C(c)); strokeWidth(w); lineCap(ROUND); stroke(); }
  void set(int i,float x){ v[i]=x; editParameter(i,true); setParameterValue(i,x); editParameter(i,false); repaint(); }
  int mk() const { return (int)(v[pMakam]+0.5f); }
  float absSemi(int i) const { return (int)(v[pKarar]+0.5f)+(degreeCents(mk(),i)+v[pOff0+i])/100.f; }
public:
  PerdeUI() : UI(960,534) { for(float& x:v) x=0; v[pKarar]=7; v[pSpeed]=30; v[pAmount]=v[pMix]=100; v[pRef]=440; v[pCur]=v[pTarget]=v[pMidi]=-1;
    createFontFromMemory("title",kTitleTtf,sizeof(kTitleTtf),false); createFontFromMemory("ui",kUiTtf,sizeof(kUiTtf),false);
    }
  float S() const { return std::min(getWidth()/960.f,getHeight()/534.f); }      // one uniform scale for drawing and mouse
  float OX() const { return (getWidth()-960*S())/2; }
  float OY() const { return (getHeight()-534*S())/2; }
  void uiIdle() override {
    const bool on=v[pCur]>=0&&v[pTarget]>=0;
    if(on){ const float d=std::max(-50.f,std::min(50.f,wrapCents(v[pCur]-v[pTarget]))); sd+=(d-sd)*0.12f;
      const int n=(int)std::floor(v[pMidi]+0.52f);
      if(n!=pend){ pend=n; stable=0; } else if(++stable>=3||shown<0) shown=n; }
    else sd*=0.92f;
    glow+=((on?1.f:0.f)-glow)*(on?0.25f:0.06f); if(!on&&glow<0.02f) shown=-1;
    repaint(); }
  void parameterChanged(uint32_t i,float x) override { if(v[i]!=x){ v[i]=x; repaint(); } }
  void knob(const Knob& q,float r){
    char s[32]; const float f=(v[q.p]-q.lo)/(q.hi-q.lo), a0=PI*0.75f, a=a0+f*PI*1.5f;
    arcLine(q.x,q.y,r,a0,PI*2.25f,LINE,2.5f); if(f>0.01f) arcLine(q.x,q.y,r,a0,a,TQ,2.5f);
    beginPath(); circle(q.x,q.y+3,r-6); fillPaint(radialGradient(q.x,q.y+4,r-12,r,C(0,150),C(0,0))); fill();
    beginPath(); circle(q.x,q.y,r-7); fillPaint(linearGradient(q.x,q.y-r,q.x,q.y+r,C(0x34333F),C(0x17161E))); fill(); strokeColor(C(0x45434F)); strokeWidth(1); stroke();
    beginPath(); circle(q.x+(r-13)*cosf(a),q.y+(r-13)*sinf(a),2.5f); fillColor(C(TXT)); fill();
    label(q.x,q.y-r-16,q.n,13,DIM); snprintf(s,sizeof s,q.f,v[q.p]); label(q.x,q.y+r+16,s,14,TXT); }
  void meter(){
    char s[32]; const float mx=480, my=242, r=132, top=PI*1.5f, span=PI*0.75f;
    box(272,64,416,348,PANEL,14);
    beginPath(); circle(mx,my,r-26); fillPaint(radialGradient(mx,my-50,10,160,C(0x2B2A38),C(0x0E0D13))); fill(); strokeColor(C(LINE)); strokeWidth(1.5f); stroke();
    const float pos=sd/50.f;
    for(int i=-40;i<=40;++i){ const float f=i/40.f, a=top+f*span; const bool lit=(pos>=0? f>=0&&f<=pos : f<=0&&f>=pos);
      const float len=i%20==0?20.f:12.f, k=lit&&std::fabs(pos)>0.01f?0.35f+0.65f*f/pos:0.f;
      beginPath(); moveTo(mx+(r-len)*cosf(a),my+(r-len)*sinf(a)); lineTo(mx+r*cosf(a),my+r*sinf(a)); lineCap(ROUND);
      strokeColor(C(LINE)); strokeWidth(2.5f); stroke();
      if(k*glow>0.02f){ strokeColor(C(TQ,(int)(255*std::min(1.f,k*glow)))); strokeWidth(3); stroke(); } }
    const float a=top+pos*span, px=mx+(r+10)*cosf(a), py=my+(r+10)*sinf(a);
    beginPath(); circle(px,py,14); fillPaint(radialGradient(px,py,2,14,C(TQ,(int)(200*glow)),C(TQ,0))); fill();
    beginPath(); circle(px,py,4); fillColor(C(TXT,(int)(60+195*glow))); fill();
    beginPath(); circle(mx,my-r-10,2.5f); fillColor(C(AC)); fill();
    if(shown>=0){ snprintf(s,sizeof s,"%s%d",kNotes[((shown%12)+12)%12],shown/12-1); label(mx,my-10,s,66,TXT); snprintf(s,sizeof s,"%+.0f cents",std::floor(sd+0.5f)); label(mx,my+42,s,17,TQ); }
    else label(mx,my-4,v[pCur]>=0?"Bypass":"No signal",26,DIM);
    label(mx,my+78,kMakams[mk()].name,18,DIM); }
  // makam list: one tab per group, two columns
  void cell(int n,float& x,float& y){ x=24+(n/9)*114; y=216+(n%9)*21; }
  // 61 keys, C2 to C7
  static bool isBlack(int n){ const int s=n%12; return s==1||s==3||s==6||s==8||s==10; }
  static int whitesBelow(int n){ static const int w[]={0,1,1,2,2,3,4,4,5,5,6,6}; return (n-36)/12*7+w[n%12]; }
  static float keyX(int n){ return KX+whitesBelow(n)*WW+(isBlack(n)?0:WW/2); }
  static float badgeY(int n){ return isBlack(n)?KY+32:KY+61; }
  int degOf(int semi) const { for(int i=0;i<kMakams[mk()].n;++i) if(((int)std::floor(absSemi(i)+0.52f)+24)%12==semi) return i; return -1; }
  void drawKey(int n){
    const int semi=n%12, deg=degOf(semi); const bool black=isBlack(n), by=((int)v[pByp]>>semi)&1, live=shown==n&&glow>0.3f; char s[24];
    const float w=black?BW:WW, h=black?BH:WH, x=keyX(n)-w/2;
    unsigned top=black?0x2A2931:0xE4E5EC, bot=black?0x0F0E14:0xB9BBC6;
    if(by){ top=0x5C5E69; bot=0x44454F; }
    if(live){ top=0x9DF5E6; bot=TQ; }
    beginPath(); roundedRect(x+0.5f,KY,w-1,h,3); fillPaint(linearGradient(x,KY,x,KY+h,C(top),C(bot))); fill(); strokeColor(C(INK)); strokeWidth(1.5f); stroke();
    if(semi==0){ snprintf(s,sizeof s,"C%d",n/12-1); label(x+w/2,KY+h-8,s,11,INK); }
    if(deg>=0){ const float cx=keyX(n), cy=badgeY(n);
      beginPath(); circle(cx,cy,black?7.5f:9); fillColor(C(by?LINE:AC)); fill(); snprintf(s,sizeof s,"%d",deg+1); label(cx,cy,s,black?10:11,TXT);
      const float dev=(absSemi(deg)-std::floor(absSemi(deg)+0.52f))*100;
      if(std::fabs(dev)>=1&&live&&!black){ snprintf(s,sizeof s,"%+.0f",dev); label(cx,cy+15,s,10,black&&!live?TQ:INK); } }
  }
  void onNanoDisplay() override {
    box(0,0,getWidth(),getHeight(),BG,0); translate(OX(),OY()); scale(S(),S()); fontFace("ui");
    const int m=mk(), k=(int)(v[pKarar]+0.5f); char s[64];
    box(0,0,960,534,BG,0);
    fontFace("title"); label(24,30,"MaqamTune",36,TQ,ALIGN_LEFT); fontFace("ui");
    snprintf(s,sizeof s,"%s in %s",kMakams[m].name,kNotes[k]); label(300,34,s,18,TXT,ALIGN_LEFT);
    // key and makam
    box(16,64,240,348,PANEL,12);
    for(int i=0;i<12;++i){ const float x=24+(i%6)*38, y=74+(i/6)*36; box(x,y,34,30,i==k?AC:LINE,6); label(x+17,y+15,kNotes[i],14,TXT); }
    const char* tn[]={"Turkish","Arabic","Western"};
    for(int i=0;i<3;++i){ const float x=24+i*76; box(x,154,72,28,i==tab?AC:LINE,6); label(x+36,168,tn[i],13,TXT); }
    for(int i=0,n=0;i<kNumMakams;++i){ if(kMakams[i].group!=tab) continue; float x,y; cell(n++,x,y); y-=12; if(i==m) box(x,y-10,112,20,AC,5); label(x+6,y,kMakams[i].name,tab==2?12:14,TXT,ALIGN_LEFT); }
    meter();
    box(704,64,240,348,PANEL,14);
    for(const Knob& q:kn) knob(q,32);
    const bool hd=v[pHard]>0.5f; box(724,356,200,42,hd?AC:LINE,21); label(824,377,hd?"Hard tune on":"Hard tune off",17,TXT);
    label(480,522,"Click a key to switch it off. Right-click sets the key. Drag a number up or down to fine-tune it.",13,DIM);
    for(int n=36;n<=96;++n) if(!isBlack(n)) drawKey(n);
    for(int n=36;n<=96;++n) if(isBlack(n)) drawKey(n);
  }
  bool onMouse(const MouseEvent& e) override {
    const float x=(e.pos.getX()-OX())/S(), y=(e.pos.getY()-OY())/S();
    if(!e.press){ if(drag>=0){ editParameter(drag,false); drag=-1; return true; } return false; }
    const int m=mk();
    for(int n=36;n<=96;++n){ const int i=degOf(n%12); if(i<0) continue; const float dx=x-keyX(n), dy=y-badgeY(n), r=isBlack(n)?8.5f:10;
      if(dx*dx+dy*dy<r*r){ if(e.button!=1){ set(pOff0+i,0); return true; } drag=pOff0+i; d0=y; dv=v[drag]; editParameter(drag,true); return true; } }
    if(y>=KY&&y<KY+WH){ int hit=-1;
      for(int n=36;n<=96;++n){ const bool b=isBlack(n); if(std::fabs(x-keyX(n))<(b?BW:WW)/2&&y<KY+(b?BH:WH)&&(b||hit<0)) hit=n; }
      if(hit>=0){ if(e.button==1) set(pByp,(float)((int)v[pByp]^(1<<(hit%12)))); else set(pKarar,hit%12); return true; } }
    if(e.button!=1) return false;
    for(int i=0;i<12;++i){ const float bx=24+(i%6)*38, by=74+(i/6)*36; if(x>=bx&&x<bx+34&&y>=by&&y<by+30){ set(pKarar,i); return true; } }
    if(y>=154&&y<182&&x>=24&&x<252){ tab=std::min(2,(int)((x-24)/76)); repaint(); return true; }
    for(int i=0,n=0;i<kNumMakams;++i){ if(kMakams[i].group!=tab) continue; float lx,ly; cell(n++,lx,ly); ly-=12;
      if(x>=lx&&x<lx+110&&std::fabs(y-ly)<10.5f){ for(int j=0;j<12;++j) set(pOff0+j,0); set(pMakam,i); return true; } }
    if(x>724&&x<924&&y>356&&y<398){ set(pHard,v[pHard]>0.5f?0:1); return true; }
    for(const Knob& q:kn) if(std::fabs(x-q.x)<44&&std::fabs(y-q.y)<44){ drag=q.p; d0=y; dv=v[drag]; editParameter(drag,true); return true; }
    return false;
  }
  bool onMotion(const MotionEvent& e) override {
    if(drag<0) return false;
    const float up=(float)(d0-(e.pos.getY()-OY())/S());
    if(drag>=pOff0&&drag<pByp) v[drag]=std::max(-45.f,std::min(45.f,dv+up*0.5f));
    else for(const Knob& q:kn) if(q.p==drag) v[drag]=std::max(q.lo,std::min(q.hi,dv+up*(q.hi-q.lo)/150));
    setParameterValue(drag,v[drag]); repaint(); return true;
  }
};
UI* createUI() { return new PerdeUI(); }
END_NAMESPACE_DISTRHO
