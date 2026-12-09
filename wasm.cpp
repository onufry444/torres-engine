#include "engine.h"
#define IMPORT(n) __attribute__((import_module("env"),import_name(n)))
#define EXPORT(n) extern "C" __attribute__((export_name(n)))
IMPORT("now") double js_now();
IMPORT("info") void js_info(int d,int s,double nodes,double ms,const char*pv);
long long now_ms(){return (long long)js_now();}
#ifdef TRACE
IMPORT("tree") void js_tree(const void*nodes,int count,double visited);
void trace_tick(){js_tree(TN_,TN,(double)NODES);}
#endif
void info_line(int d,int s,u64 n,long long ms,const u16*pv,int k){
#ifdef TRACE
  trace_tick();
#endif
  static char buf[800];int p=0;for(int i=0;i<k&&p<780;i++){char b[6];move_str(pv[i],b);for(int j=0;b[j];j++)buf[p++]=b[j];buf[p++]=' ';}buf[p]=0;
  js_info(d,s,(double)n,(double)ms,buf);}
static char IO[16384]; static char OUT[8];
EXPORT("io") char* io(){return IO;}
EXPORT("init") void init(){engine_init();}
EXPORT("newgame") void ng(){engine_newgame();}
EXPORT("position") void pos(){set_position(IO);}
EXPORT("play") int pl(){return play(IO);}
EXPORT("classic") void cl(int v){if(v!=CLASSIC)engine_newgame();CLASSIC=v;}
EXPORT("go") const char* go(int soft,int hard,int depth,int nodes){u16 m=think(soft,hard,depth,(u64)nodes);if(m)move_str(m,OUT);else OUT[0]=0;return OUT;}
EXPORT("eval") int ev(){return evaluate(ROOT);}
