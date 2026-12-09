// BOZ 1.3.5 controller bridge. Uses only Objective-C runtime and engine's view touch entry points.
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <math.h>
#include <stdio.h>
#include <dlfcn.h>
typedef void *id; typedef void *SEL; typedef void *Class; typedef void *Method; typedef void (*IMP)(void);
typedef unsigned long U; typedef signed char BOOL;
typedef struct {double x,y;} Point; typedef struct {double w,h;} Size; typedef struct {Point p;Size s;} Rect;
extern id objc_msgSend(id,SEL,...); extern SEL sel_registerName(const char*); extern Class objc_getClass(const char*); extern Class objc_allocateClassPair(Class,const char*,size_t); extern void objc_registerClassPair(Class); extern BOOL class_addMethod(Class,SEL,IMP,const char*); extern Method class_getInstanceMethod(Class,SEL); extern IMP method_setImplementation(Method,IMP);
#define S(x) sel_registerName(x)
#define M(ret, ...) ((ret(*)(id,SEL, ##__VA_ARGS__))objc_msgSend)
#define O(a,b) M(id)(a,S(b))
#define V(a,b) M(void)(a,S(b))
#define OBJ(a,b,c) M(id,id)(a,S(b),c)
#define SET(a,b,c) M(void,id)(a,S(b),c)
#define F(a,b) M(float)(a,S(b))
#define B(a,b) M(BOOL)(a,S(b))
#define CL(a) ((id)objc_getClass(a))
#define RESP(a,b) M(BOOL,SEL)(a,S("respondsToSelector:"),S(b))
static id str(const char*s){return M(id,const char*)(CL("NSString"),S("stringWithUTF8String:"),s);}
static id view, label, timer, controllerClass; static Class fakeClass; static IMP oldBegin,oldMove,oldEnd,oldCancel,oldWindow;
static const char* names[]={"MOVE joystick center","LOOK area (empty right side)","FIRE","AIM / ADS","RELOAD","INTERACT / USE","SWITCH WEAPON","CROUCH","GRENADE","KNIFE","SPRINT","PAUSE"};
enum{MOVE,LOOK,FIRE,AIM,RELOAD,USE,SWAP,CROUCH,GRENADE,KNIFE,SPRINT,PAUSE,N};
static struct {id obj;Point loc,anchor;bool active,enabled;} slots[N];
static int banner=0;
static int cal=-1; static bool ready,comboOld,skipOld,enabled=true; static double w,h; static int lookTicks; static id target; static bool installed;
static Point fakeLoc(id self,SEL sel,id v){(void)sel;(void)v;for(int i=0;i<N;i++)if(slots[i].obj==self)return slots[i].loc;return (Point){0,0};}
static U fakeTap(id self,SEL sel){return 1;}
static void labelText(const char *s){if(label)SET(label,"setText:",str(s));}
static void hideLabel(bool hide){if(label)M(void,BOOL)(label,S("setHidden:"),hide);}
static void releaseSlot(int i){if(!slots[i].active)return;slots[i].active=false;if(!view||!oldEnd)return;id set=OBJ(CL("NSSet"),"setWithObject:",slots[i].obj);((void(*)(id,SEL,id,id))oldEnd)(view,S("touchesEnded:withEvent:"),set,0);}
static void releaseAll(void){for(int i=0;i<N;i++)releaseSlot(i);lookTicks=0;}
static void emit(int i,Point p){if(!view||!slots[i].enabled)return;p.x=fmax(1,fmin(w-1,p.x));p.y=fmax(1,fmin(h-1,p.y));if(slots[i].active&&p.x==slots[i].loc.x&&p.y==slots[i].loc.y)return;slots[i].loc=p;id set=OBJ(CL("NSSet"),"setWithObject:",slots[i].obj);if(!slots[i].active){slots[i].active=true;((void(*)(id,SEL,id,id))oldBegin)(view,S("touchesBegan:withEvent:"),set,0);}else ((void(*)(id,SEL,id,id))oldMove)(view,S("touchesMoved:withEvent:"),set,0);}
static id defaults(void){return O(CL("NSUserDefaults"),"standardUserDefaults");}
static void key(char *buf,int i,char type){snprintf(buf,48,"BOZDS4v1_%d_%c",i,type);}
static void save(void){id d=defaults();char k[48];for(int i=0;i<N;i++){key(k,i,'x');M(void,double,id)(d,S("setDouble:forKey:"),slots[i].anchor.x,str(k));key(k,i,'y');M(void,double,id)(d,S("setDouble:forKey:"),slots[i].anchor.y,str(k));key(k,i,'e');M(void,BOOL,id)(d,S("setBool:forKey:"),slots[i].enabled,str(k));}M(void,BOOL,id)(d,S("setBool:forKey:"),true,str("BOZDS4v1_ready"));}
static void load(void){id d=defaults();ready=M(BOOL,id)(d,S("boolForKey:"),str("BOZDS4v1_ready"));if(!ready)return;char k[48];for(int i=0;i<N;i++){key(k,i,'x');slots[i].anchor.x=M(double,id)(d,S("doubleForKey:"),str(k));key(k,i,'y');slots[i].anchor.y=M(double,id)(d,S("doubleForKey:"),str(k));key(k,i,'e');slots[i].enabled=M(BOOL,id)(d,S("boolForKey:"),str(k));}}
static void prompt(void){char b[160];if(cal>=N){cal=-1;banner=240;ready=slots[MOVE].enabled&&slots[LOOK].enabled;if(ready){save();labelText("Controller ready. Share+Options: remap.");}else labelText("Move and look required. Share+Options to retry.");return;}snprintf(b,sizeof b,"PS4 %d/%d: Tap %s. D-pad right skips.",cal+1,N,names[cal]);labelText(b);hideLabel(false);}
static void startCal(void){releaseAll();cal=0;ready=false;for(int i=0;i<N;i++)slots[i].enabled=false;prompt();}
static void capture(id self,SEL cmd,id touches,id event){if(cal<0){((void(*)(id,SEL,id,id))oldBegin)(self,cmd,touches,event);return;}id t=O(touches,"anyObject");if(!t||w<=0||h<=0)return;Point p=M(Point,id)(t,S("locationInView:"),self);slots[cal].anchor=(Point){p.x/w,p.y/h};slots[cal].enabled=true;cal++;prompt();}
static bool suppressedTouch=false;
static void beginHook(id self,SEL cmd,id touches,id event){suppressedTouch=cal>=0;capture(self,cmd,touches,event);}
static void moveHook(id self,SEL cmd,id touches,id event){if(!suppressedTouch)((void(*)(id,SEL,id,id))oldMove)(self,cmd,touches,event);}
static void endHook(id self,SEL cmd,id touches,id event){if(!suppressedTouch)((void(*)(id,SEL,id,id))oldEnd)(self,cmd,touches,event);suppressedTouch=false;}
static void cancelHook(id self,SEL cmd,id touches,id event){if(!suppressedTouch)((void(*)(id,SEL,id,id))oldCancel)(self,cmd,touches,event);suppressedTouch=false;}
static void attach(id self){if(view==self)return;releaseAll();if(label){V(label,"removeFromSuperview");V(label,"release");label=0;}view=self;if(!view)return;Rect r=M(Rect)(view,S("bounds"));w=r.s.w;h=r.s.h;label=M(id,Rect)(O(CL("UILabel"),"alloc"),S("initWithFrame:"),(Rect){{4,4},{fmax(100,w-8),25}});SET(label,"setBackgroundColor:",M(id,double,double)(CL("UIColor"),S("colorWithWhite:alpha:"),0.,.76));SET(label,"setTextColor:",O(CL("UIColor"),"whiteColor"));SET(label,"setFont:",M(id,double)(CL("UIFont"),S("systemFontOfSize:"),12.));M(void,BOOL)(label,S("setUserInteractionEnabled:"),false);M(void,BOOL)(label,S("setAdjustsFontSizeToFitWidth:"),true);SET(view,"addSubview:",label);hideLabel(true);}
static void windowHook(id self,SEL cmd){((void(*)(id,SEL))oldWindow)(self,cmd);if(O(self,"window"))attach(self);else if(view==self)attach(0);}
static id find(id v){if(!v)return 0;if(M(BOOL,id)(v,S("isKindOfClass:"),CL("MainView")))return v;id a=O(v,"subviews");U n=M(U)(a,S("count"));for(U i=0;i<n;i++){id r=find(M(id,U)(a,S("objectAtIndex:"),i));if(r)return r;}return 0;}
static id getView(void){id app=O(CL("UIApplication"),"sharedApplication");id a=O(app,"windows");U n=M(U)(a,S("count"));for(U i=0;i<n;i++){id r=find(M(id,U)(a,S("objectAtIndex:"),i));if(r)return r;}return 0;}
static bool pressed(id pad,const char* prop){if(!RESP(pad,prop))return false;id v=O(pad,prop);return v&&B(v,"isPressed");}
static Point xy(id pad,const char* name){id stick=O(pad,name);return (Point){F(O(stick,"xAxis"),"value"),-F(O(stick,"yAxis"),"value")};}
static Point dead(Point p){double m=hypot(p.x,p.y);if(m<.18)return (Point){0,0};double f=fmin(1.,(m-.18)/.82)/m;return(Point){p.x*f,p.y*f};}
static Point anchor(int i){return(Point){slots[i].anchor.x*w,slots[i].anchor.y*h};}
static void button(int i,bool down){if(down)emit(i,anchor(i));else releaseSlot(i);}
static bool hadPad;
static void tick(id self,SEL cmd,id t){(void)self;(void)cmd;(void)t;if(!view)attach(getView());if(!view)return;Rect r=M(Rect)(view,S("bounds"));if(r.s.w<=0||r.s.h<=0)return;if(w!=r.s.w||h!=r.s.h){releaseAll();w=r.s.w;h=r.s.h;M(void,Rect)(label,S("setFrame:"),(Rect){{4,4},{fmax(100,w-8),25}});}
 id app=O(CL("UIApplication"),"sharedApplication");if(M(long)(app,S("applicationState"))!=0){releaseAll();return;}
 id arr=O(controllerClass,"controllers"),pad=0;U count=M(U)(arr,S("count"));for(U i=0;i<count;i++){id c=M(id,U)(arr,S("objectAtIndex:"),i);pad=O(c,"extendedGamepad");if(pad)break;}if(!pad){releaseAll();if(cal>=0){cal=-1;load();}hadPad=false;comboOld=false;skipOld=false;hideLabel(true);return;}
 if(!hadPad){hadPad=true;hideLabel(false);labelText(ready?"PS4 connected. Share+Options: remap.":"PS4 connected. Enter a map, then hold Share+Options to map controls.");banner=300;}
 bool combo=pressed(pad,"buttonOptions")&&pressed(pad,"buttonMenu"); // DS4 Share = buttonOptions, Options = buttonMenu
 if(combo&&!comboOld){if(cal>=0){cal=-1;load();labelText("Mapping cancelled.");banner=180;}else startCal();}comboOld=combo;
 if(cal>=0){id dp=O(pad,"dpad");bool skip=pressed(dp,"right");if(skip&&!skipOld){slots[cal].enabled=false;cal++;prompt();if(cal<0)banner=180;}skipOld=skip;return;}skipOld=false;
 if(banner>0){if(--banner==0)hideLabel(true);}if(!ready||combo||!enabled)return;
 Point p=dead(xy(pad,"leftThumbstick"));if(p.x||p.y){Point a=anchor(MOVE);if(!slots[MOVE].active)emit(MOVE,a);double radius=.13*fmin(w,h);emit(MOVE,(Point){a.x+p.x*radius,a.y+p.y*radius});}else releaseSlot(MOVE);
 p=dead(xy(pad,"rightThumbstick"));if(p.x||p.y){Point a=anchor(LOOK);if(!slots[LOOK].active){emit(LOOK,a);lookTicks=0;}else{Point q=slots[LOOK].loc;double speed=.025*fmin(w,h);q.x+=p.x*speed;q.y+=p.y*speed;if(++lookTicks>20||hypot(q.x-a.x,q.y-a.y)>.23*fmin(w,h)||q.x<4||q.x>w-4||q.y<4||q.y>h-4){releaseSlot(LOOK);lookTicks=0;}else emit(LOOK,q);}}else{releaseSlot(LOOK);lookTicks=0;}
 button(FIRE,pressed(pad,"rightTrigger"));button(AIM,pressed(pad,"leftTrigger"));button(RELOAD,pressed(pad,"buttonX"));button(USE,pressed(pad,"buttonA"));button(SWAP,pressed(pad,"buttonY"));button(CROUCH,pressed(pad,"buttonB"));button(GRENADE,pressed(pad,"rightShoulder"));button(KNIFE,pressed(pad,"rightThumbstickButton"));button(SPRINT,pressed(pad,"leftThumbstickButton"));button(PAUSE,pressed(pad,"buttonMenu")&&!pressed(pad,"buttonOptions"));
}
static void setup(id self,SEL cmd){if(installed)return;installed=true;dlopen("/System/Library/Frameworks/GameController.framework/GameController",RTLD_LAZY|RTLD_GLOBAL);controllerClass=CL("GCController");Class c=objc_getClass("MainView");if(!c||!controllerClass)return;
#define HOOK(var,sel,fun) var=method_setImplementation(class_getInstanceMethod(c,S(sel)),(IMP)fun)
 HOOK(oldBegin,"touchesBegan:withEvent:",beginHook);HOOK(oldMove,"touchesMoved:withEvent:",moveHook);HOOK(oldEnd,"touchesEnded:withEvent:",endHook);HOOK(oldCancel,"touchesCancelled:withEvent:",cancelHook);HOOK(oldWindow,"didMoveToWindow",windowHook);
 fakeClass=objc_allocateClassPair(objc_getClass("NSObject"),"BOZControllerTouch",0);class_addMethod(fakeClass,S("locationInView:"),(IMP)fakeLoc,"{CGPoint=dd}@:@");class_addMethod(fakeClass,S("tapCount"),(IMP)fakeTap,"Q@:");objc_registerClassPair(fakeClass);for(int i=0;i<N;i++)slots[i].obj=O(O((id)fakeClass,"alloc"),"init");load();timer=M(id,double,id,SEL,id,BOOL)(CL("NSTimer"),S("timerWithTimeInterval:target:selector:userInfo:repeats:"),1./60.,self,S("tick:"),0,true);M(void,id,id)(O(CL("NSRunLoop"),"mainRunLoop"),S("addTimer:forMode:"),timer,str("kCFRunLoopCommonModes"));}
__attribute__((constructor)) static void start(void){Class c=objc_allocateClassPair(objc_getClass("NSObject"),"BOZControllerBridge",0);if(!c)return;class_addMethod(c,S("setup"),(IMP)setup,"v@:");class_addMethod(c,S("tick:"),(IMP)tick,"v@:@");objc_registerClassPair(c);target=O(O((id)c,"alloc"),"init");M(void,SEL,id,BOOL)(target,S("performSelectorOnMainThread:withObject:waitUntilDone:"),S("setup"),0,false);}
