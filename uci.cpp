#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <string>
#include <iostream>
#include <sstream>
#include "engine.h"
long long now_ms(){return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
void info_line(int d,int s,u64 n,long long ms,const u16*pv,int k){
  printf("info depth %d score ",d); if(iabs(s)>=MATE_IN)printf("mate %d",s>0?(MATE-s+1)/2:-(MATE+s)/2);else printf("cp %d",s);
  printf(" nodes %llu time %lld nps %llu pv",n,ms,n*1000/(ms+1));for(int i=0;i<k;i++){char b[6];move_str(pv[i],b);printf(" %s",b);}printf("\n");fflush(stdout);}
static const char*START="rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
int main(){
  engine_init();set_position(START);std::string line;
  while(std::getline(std::cin,line)){std::istringstream in(line);std::string c,t;in>>c;
    if(c=="uci")puts("id name Torres\nid author Torres authors\noption name Hash type spin default 32 min 32 max 32\noption name Threads type spin default 1 min 1 max 1\noption name Classic type check default false\nuciok");
    else if(c=="isready")puts("readyok");
    else if(c=="ucinewgame")engine_newgame();
    else if(c=="position"){in>>t;std::string fen;if(t=="startpos"){fen=START;in>>t;}else{while(in>>t&&t!="moves")fen+=t+" ";}
      set_position(fen.c_str());while(in>>t)if(t!="moves")play(t.c_str());}
    else if(c=="go"){long long wt=0,bt=0,wi=0,bi=0,mt=0;int d=99,mtg=0;u64 n=0;
      while(in>>t){if(t=="wtime")in>>wt;else if(t=="btime")in>>bt;else if(t=="winc")in>>wi;else if(t=="binc")in>>bi;else if(t=="movetime")in>>mt;else if(t=="depth")in>>d;else if(t=="nodes")in>>n;else if(t=="movestogo")in>>mtg;}
      long long soft=0,hard=0,my=ROOT.stm?bt:wt,inc=ROOT.stm?bi:wi;
      if(mt){hard=mt;}else if(my){soft=my/(mtg?mtg+2:25)+inc*3/4;hard=my/(mtg>0&&mtg<6?mtg+1:6)+inc*3/4;if(hard>my-30)hard=my>60?my-30:my/2+1;if(soft>hard)soft=hard;}
      u16 m=think(soft,hard,d,n);char b[6];move_str(m,b);printf("bestmove %s\n",m?b:"0000");}
    else if(c=="perft"){int d;in>>d;printf("perft %llu\n",perft(ROOT,d));}
    else if(c=="eval")printf("eval %d\n",evaluate(ROOT));
    else if(c=="setoption"){std::string a,b,v;in>>a>>b>>a>>v;if(b=="Classic")CLASSIC=v=="true";}
    else if(c=="quit")break;
    fflush(stdout);}
}
