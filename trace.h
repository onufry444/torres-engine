
#pragma once
struct TNode{int parent;u16 move;u16 ply;};
const int TMAX=9000,TQUOTA=420,TPLY=10;
static TNode TN_[TMAX];static int tkid[TMAX],tsib[TMAX],tkids[TMAX],troot[TMAX],tquota[TMAX],TN=1,tcur[128];
static void trace_reset(){TN=1;TN_[0]={-1,0,0};tkid[0]=tsib[0]=tkids[0]=0;troot[0]=0;tcur[0]=0;}
static int trace_add(int par,u16 m,bool force){
  if(par<0)return -1;
  for(int c=tkid[par];c;c=tsib[c])if(TN_[c].move==m)return c;
  if(TN>=TMAX)return -1;
  int ply=TN_[par].ply;
  if(!force){
    static const int CAP[TPLY]={218,9,6,5,4,3,3,3,2,2};
    if(ply>=TPLY||tkids[par]>=CAP[ply]||(ply&&tquota[troot[par]]>=TQUOTA))return -1;
  }
  int i=TN++;TN_[i]={par,m,(u16)(ply+1)};tkid[i]=0;tkids[i]=0;tquota[i]=0;
  troot[i]=ply?troot[par]:i;tquota[troot[i]]++;
  tsib[i]=tkid[par];tkid[par]=i;tkids[par]++;return i;
}
void trace_tick();
