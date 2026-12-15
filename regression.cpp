#include <cassert>
#include <cstdio>
#include "engine.h"
long long now_ms(){return 0;}
void info_line(int,int,u64,long long,const u16*,int){}
static int tested=0;
void verify(const Pos& p,int depth){
  int value=0;
  int accumulators[2][NH];
  for(int v=0;v<2;v++)for(int i=0;i<NH;i++)accumulators[v][i]=net_fb[i];
  for(int s=0;s<64;s++)if(p.board[s]!=12){
    int c=p.board[s]/6,t=ptype(p,s);
    value+=pst[c][t][s];
    for(int v=0;v<2;v++)for(int i=0;i<NH;i++)
      accumulators[v][i]+=net_ft[feat(v,c,t,s)][i];
  }
  assert(value==p.psq);
  for(int v=0;v<2;v++)for(int i=0;i<NH;i++)assert(accumulators[v][i]==p.acc[v][i]);
  tested++;
  if(!depth)return;
  List l;gen(p,l,false);
  for(int i=0;i<l.n;i++){Pos q=p;if(make(q,l.m[i]))verify(q,depth-1);}
}
int main(){
  engine_init();
  const char* start="rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
  set_position(start);
  assert(perft(ROOT,5)==4865609);
  verify(ROOT,3);
  set_position("r3k2r/1P6/8/3pP3/8/8/1p6/R3K2R w KQkq d6 0 1");
  verify(ROOT,3);
  set_position(start);
  for(int i=0;i<2;i++){
    assert(play("g1f3")&&play("g8f6")&&play("f3g1")&&play("f6g8"));
    assert(repeated(ROOT,4));
    assert(repeated(ROOT,1)==(i==1));
  }
  assert(play("e2e4")&&!repeated(ROOT,6));
  set_position("7k/8/5KQ1/8/8/8/8/8 w - - 0 1");
  assert(think(0,0,4,0)==parse_move(ROOT,"g6g7"));
  assert(LAST_SCORE==MATE-1);
  printf("%d positions verified. Repetition and mate tests passed.\n",tested);
}

