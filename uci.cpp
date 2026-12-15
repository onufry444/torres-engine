#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <string>
#include <iostream>
#include <sstream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#define TORRES_SMP
#include "engine.h"

// Persistent helpers share only immutable root data and a synchronized table.
class SearchPool {
  std::mutex lock;
  std::condition_variable start,finished;
  std::vector<std::thread> helpers;
  int generation=0,active=0,historyEpoch=0,count=0,depth=0;
  bool closing=false;
  u64 history[1200];
  void worker(int id){
    workerIndex=id;
    int seen=0,lastEpoch=-1;
    std::unique_lock<std::mutex> guard(lock);
    for(;;){
      start.wait(guard,[&]{return closing||generation!=seen;});
      if(closing)return;
      seen=generation;
      nrep=count;std::memcpy(reps,history,count*sizeof(u64));
      guard.unlock();
      if(lastEpoch!=historyEpoch){reset_history();lastEpoch=historyEpoch;}
      think(0,0,depth,0);
      guard.lock();
      if(--active==0)finished.notify_one();
    }
  }
  void close(){
    {std::lock_guard<std::mutex> guard(lock);closing=true;}
    start.notify_all();
    for(auto& thread:helpers)thread.join();
    helpers.clear();closing=false;generation=0;
  }
public:
  ~SearchPool(){close();}
  void resize(int n){
    close();
    for(int id=1;id<n;id++)helpers.emplace_back([this,id]{worker(id);});
  }
  void newGame(){++historyEpoch;engine_newgame();}
  u16 go(long long soft,long long hard,int d,u64 limit){
    // Fixed-node runs keep their exact budget and reproducibility.
    if(helpers.empty()||limit||d<4)return think(soft,hard,d,limit);
    {
      std::lock_guard<std::mutex> guard(lock);
      count=nrep;std::memcpy(history,reps,count*sizeof(u64));
      depth=d;active=int(helpers.size());parallelSearch=true;
      cancelWorkers.store(false);++generation;
    }
    start.notify_all();
    u16 move=think(soft,hard,d,limit);
    cancelWorkers.store(true);
    std::unique_lock<std::mutex> guard(lock);
    finished.wait(guard,[&]{return active==0;});
    parallelSearch=false;
    return move;
  }
};
long long now_ms(){return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
void info_line(int d,int s,u64 n,long long ms,const u16*pv,int k){
  printf("info depth %d score ",d); if(iabs(s)>=MATE_IN)printf("mate %d",s>0?(MATE-s+1)/2:-(MATE+s)/2);else printf("cp %d",s);
  printf(" nodes %llu time %lld nps %llu pv",n,ms,n*1000/(ms+1));for(int i=0;i<k;i++){char b[6];move_str(pv[i],b);printf(" %s",b);}printf("\n");fflush(stdout);}
static const char*START="rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
int main(){
  SearchPool pool;engine_init();set_position(START);std::string line;
  while(std::getline(std::cin,line)){std::istringstream in(line);std::string c,t;in>>c;
    if(c=="uci")puts("id name Torres 4.2\nid author Torres authors\noption name Hash type spin default 32 min 32 max 32\noption name Threads type spin default 1 min 1 max 8\noption name Classic type check default false\nuciok");
    else if(c=="isready")puts("readyok");
    else if(c=="ucinewgame")pool.newGame();
    else if(c=="position"){in>>t;std::string fen;if(t=="startpos"){fen=START;in>>t;}else{while(in>>t&&t!="moves")fen+=t+" ";}
      set_position(fen.c_str());while(in>>t)if(t!="moves")play(t.c_str());}
    else if(c=="go"){long long wt=0,bt=0,wi=0,bi=0,mt=0;int d=99,mtg=0;u64 n=0;
      while(in>>t){if(t=="wtime")in>>wt;else if(t=="btime")in>>bt;else if(t=="winc")in>>wi;else if(t=="binc")in>>bi;else if(t=="movetime")in>>mt;else if(t=="depth")in>>d;else if(t=="nodes")in>>n;else if(t=="movestogo")in>>mtg;}
      long long soft=0,hard=0,my=ROOT.stm?bt:wt,inc=ROOT.stm?bi:wi;
      if(mt){hard=mt;}else if(my){soft=my/(mtg?mtg+2:25)+inc*3/4;hard=my/(mtg>0&&mtg<6?mtg+1:6)+inc*3/4;if(hard>my-30)hard=my>60?my-30:my/2+1;if(soft>hard)soft=hard;}
      u16 m=pool.go(soft,hard,d,n);char b[6];move_str(m,b);printf("bestmove %s\n",m?b:"0000");}
    else if(c=="perft"){int d;in>>d;printf("perft %llu\n",perft(ROOT,d));}
    else if(c=="eval")printf("eval %d\n",evaluate(ROOT));
    else if(c=="setoption"){std::string a,b,v;in>>a>>b>>a>>v;if(b=="Threads")pool.resize(imax(1,imin(8,std::atoi(v.c_str()))));
      if(b=="Classic"){CLASSIC=v=="true";pool.newGame();}}
    else if(c=="quit")break;
    fflush(stdout);}
}
