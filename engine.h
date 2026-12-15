
#pragma once
#ifdef __AVX2__
#include <immintrin.h>
#endif
#ifdef TORRES_SMP
#include <atomic>
#define LOCAL thread_local
static std::atomic<bool> cancelWorkers{false};
static bool parallelSearch=false;
#else
#define LOCAL
#endif
static LOCAL int workerIndex=0;

typedef unsigned long long u64; typedef unsigned int u32; typedef unsigned short u16;
typedef signed short i16; typedef signed char i8; typedef signed int i32;
#include "net.h"

long long now_ms();
void info_line(int depth,int score,u64 nodes,long long ms,const u16* pv,int n);

enum {PAWN,KNIGHT,BISHOP,ROOK,QUEEN,KING,NONE=6};
const int INF=32000, MATE=31000, MATE_IN=30000, MAXPLY=100;
static inline int lsb(u64 b){return __builtin_ctzll(b);}
static inline int popc(u64 b){return __builtin_popcountll(b);}
static inline int pop(u64&b){int s=lsb(b);b&=b-1;return s;}
static inline u64 bit(int s){return 1ULL<<s;}
static inline int imax(int a,int b){return a>b?a:b;}
static inline int imin(int a,int b){return a<b?a:b;}
static inline int iabs(int a){return a<0?-a:a;}
template<class T> static void clr(T&x){__builtin_memset(&x,0,sizeof(x));}

static u64 KN[64],KG[64],PA[2][64],ZP[2][6][64],ZC[16],ZE[8],ZS,BETWEEN[64][64];
struct Magic{u64 mask,mul;u64*att;int sh;}; static Magic MB[64],MR[64];
static u64 TB[5248],TR[102400];
static u64 rs=0x9E3779B97F4A7C15ULL;
static u64 rnd(){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return rs;}
static u64 slide(int s,u64 occ,bool rook){
  static const int D[8][2]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
  u64 a=0;for(int d=rook?0:4;d<(rook?4:8);d++){int r=s/8,f=s%8;for(;;){r+=D[d][0];f+=D[d][1];if(r<0||r>7||f<0||f>7)break;a|=bit(r*8+f);if(occ&bit(r*8+f))break;}}return a;}
static void init_magic(bool rook,Magic*M,u64*tab){
  static u64 occ[4096],ref[4096];static int seen[4096];
  for(int s=0;s<64;s++){
    u64 edges=((0xFFULL|0xFF00000000000000ULL)&~(0xFFULL<<(s&56)))|((0x0101010101010101ULL|0x8080808080808080ULL)&~(0x0101010101010101ULL<<(s&7)));
    Magic&m=M[s];m.mask=slide(s,0,rook)&~edges;m.sh=64-popc(m.mask);m.att=tab;
    int n=0;u64 b=0;do{occ[n]=b;ref[n]=slide(s,b,rook);n++;b=(b-m.mask)&m.mask;}while(b);
    for(int i=0;i<n;i++)seen[i]=0;
    for(int tries=1;;tries++){
      m.mul=rnd()&rnd()&rnd(); if(popc((m.mul*m.mask)>>56)<6)continue; int i=0;
      for(;i<n;i++){u32 x=(u32)(((occ[i]&m.mask)*m.mul)>>m.sh);if(seen[x]<tries){seen[x]=tries;m.att[x]=ref[i];}else if(m.att[x]!=ref[i])break;}
      if(i==n)break;
    }
    tab+=n;
  }
}
static inline u64 batt(int s,u64 o){const Magic&m=MB[s];return m.att[((o&m.mask)*m.mul)>>m.sh];}
static inline u64 ratt(int s,u64 o){const Magic&m=MR[s];return m.att[((o&m.mask)*m.mul)>>m.sh];}

static inline int mfrom(u16 m){return m&63;} static inline int mto(u16 m){return (m>>6)&63;} static inline int mflag(u16 m){return m>>12;}
static inline u16 mk(int f,int t,int fl=0){return (u16)(f|(t<<6)|(fl<<12));}

// Piece-square totals are maintained with the network accumulators.
static int pst[2][6][64];
static u64 fileMask[64], adjacent[64], passed[2][64];
static void init_eval(){
  static const int value[6]={100,320,330,500,900,0};
  for(int s=0;s<64;s++){
    int f=s&7;
    fileMask[s]=0x0101010101010101ULL<<f;
    adjacent[s]=(f?fileMask[s]>>1:0)|(f<7?fileMask[s]<<1:0);
    for(int c=0;c<2;c++){
      int r=c?7-s/8:s/8;
      int center=6-(iabs(2*f-7)+iabs(2*r-7))/2;
      passed[c][s]=0;
      for(int q=s+(c?-8:8);q>=0&&q<64;q+=c?-8:8)
        passed[c][s]|=(fileMask[s]|adjacent[s])&(255ULL<<(q&56));
      for(int p=0;p<6;p++){
        int v=value[p];
        if(p==PAWN)v+=r*r*2+(f>=2&&f<=5?r*3:0);
        if(p==KNIGHT||p==BISHOP)v+=center*6;
        if(p==QUEEN)v+=center*2;
        pst[c][p][s]=c?-v:v;
      }
    }
  }
}

struct Pos{
  int psq;
  u64 bb[6],col[2],key; i8 board[64]; int stm,castle,ep,half;
  i16 acc[2][NH];
  u64 occ()const{return col[0]|col[1];}
};
static inline int feat(int persp,int c,int p,int s){return ((c!=persp)*6+p)*64+(persp?s^56:s);}
template<int SIGN> static inline void accum(Pos&P,int c,int p,int s){
  P.psq+=SIGN*pst[c][p][s];
  for(int v=0;v<2;v++){const i16*w=net_ft[feat(v,c,p,s)];i16*a=P.acc[v];for(int i=0;i<NH;i++)a[i]=(i16)(a[i]+SIGN*w[i]);}
}
static inline void put(Pos&P,int c,int p,int s){P.bb[p]|=bit(s);P.col[c]|=bit(s);P.board[s]=(i8)(p+6*c);P.key^=ZP[c][p][s];accum<1>(P,c,p,s);}
static inline void rem(Pos&P,int c,int p,int s){P.bb[p]&=~bit(s);P.col[c]&=~bit(s);P.board[s]=12;P.key^=ZP[c][p][s];accum<-1>(P,c,p,s);}
static inline int ptype(const Pos&P,int s){int x=P.board[s];return x==12?NONE:x%6;}

static u64 attackers(const Pos&P,int s,u64 o){
  return (PA[1][s]&P.bb[PAWN]&P.col[0])|(PA[0][s]&P.bb[PAWN]&P.col[1])|(KN[s]&P.bb[KNIGHT])|(KG[s]&P.bb[KING])
    |(batt(s,o)&(P.bb[BISHOP]|P.bb[QUEEN]))|(ratt(s,o)&(P.bb[ROOK]|P.bb[QUEEN]));
}
static inline bool attacked(const Pos&P,int s,int by){return attackers(P,s,P.occ())&P.col[by];}
static inline int ksq(const Pos&P,int c){return lsb(P.bb[KING]&P.col[c]);}
static inline bool in_check(const Pos&P){return attacked(P,ksq(P,P.stm),P.stm^1);}

static int CMASK[64];

static bool make(Pos&P,u16 m){
  int f=mfrom(m),t=mto(m),fl=mflag(m),us=P.stm,them=us^1,p=ptype(P,f),cap=ptype(P,t);
  P.half++; if(P.ep>=0){P.key^=ZE[P.ep&7];P.ep=-1;}
  if(cap!=NONE){rem(P,them,cap,t);P.half=0;}
  rem(P,us,p,f); put(P,us,fl>=4?fl-3:p,t);
  if(p==PAWN){P.half=0;
    if(fl==1)rem(P,them,PAWN,t^8);
    else if((f^t)==16){int e=(f+t)/2;if(PA[us][e]&P.bb[PAWN]&P.col[them]){P.ep=e;P.key^=ZE[e&7];}}
  }
  if(fl==2){int rf=t>f?t+1:t-2,rt=t>f?t-1:t+1;rem(P,us,ROOK,rf);put(P,us,ROOK,rt);}
  P.key^=ZC[P.castle];P.castle&=CMASK[f]&CMASK[t];P.key^=ZC[P.castle];
  P.stm=them;P.key^=ZS;
  return !attacked(P,ksq(P,us),them);
}
static void make_null(Pos&P){if(P.ep>=0){P.key^=ZE[P.ep&7];P.ep=-1;}P.stm^=1;P.key^=ZS;P.half=0;}

struct List{u16 m[256];int s[256];int n=0;void add(u16 x){m[n++]=x;}};
static void gen(const Pos&P,List&L,bool noisy){
  int us=P.stm,them=us^1;u64 o=P.occ(),own=P.col[us],en=P.col[them],tg=noisy?en:~own;
  u64 pw=P.bb[PAWN]&own;int up=us?-8:8;
  while(pw){int f=pop(pw);int t=f+up;bool pr=(t>=56||t<8);
    u64 c=PA[us][f]&en;while(c){int x=pop(c);if(pr){for(int k=7;k>=4;k--)L.add(mk(f,x,k));}else L.add(mk(f,x));}
    if(P.ep>=0&&(PA[us][f]&bit(P.ep)))L.add(mk(f,P.ep,1));
    if(!(o&bit(t))){
      if(pr){L.add(mk(f,t,7));for(int k=6;k>=4;k--)L.add(mk(f,t,k));}
      else if(!noisy){L.add(mk(f,t));if((f/8)==(us?6:1)&&!(o&bit(t+up)))L.add(mk(f,t+up));}
    }
  }
  for(int p=KNIGHT;p<=KING;p++){u64 b=P.bb[p]&own;while(b){int f=pop(b);
    u64 a=p==KNIGHT?KN[f]:p==KING?KG[f]:p==BISHOP?batt(f,o):p==ROOK?ratt(f,o):(batt(f,o)|ratt(f,o));
    a&=tg;while(a)L.add(mk(f,pop(a)));}}
  if(!noisy){int k=us?60:4,base=us?2:0;
    if((P.castle>>base&3)&&P.board[k]==KING+6*us&&!attacked(P,k,them)){
      if((P.castle>>base&1)&&!(o&(bit(k+1)|bit(k+2)))&&!attacked(P,k+1,them))L.add(mk(k,k+2,2));
      if((P.castle>>base&2)&&!(o&(bit(k-1)|bit(k-2)|bit(k-3)))&&!attacked(P,k-1,them))L.add(mk(k,k-2,2));
    }
  }
}

static void set_fen(Pos&P,const char*s){
  clr(P);for(int i=0;i<64;i++)P.board[i]=12;P.ep=-1;
  for(int v=0;v<2;v++)for(int i=0;i<NH;i++)P.acc[v][i]=net_fb[i];
  int r=7,f=0;for(;*s&&*s!=' ';s++){char c=*s;if(c=='/'){r--;f=0;}else if(c>='1'&&c<='8')f+=c-'0';else{int col=c>='a';char l=c|32;int p=l=='p'?0:l=='n'?1:l=='b'?2:l=='r'?3:l=='q'?4:5;put(P,col,p,r*8+f);f++;}}
  if(*s)s++; P.stm=(*s=='b');if(P.stm)P.key^=ZS; if(*s)s++; if(*s)s++;
  for(;*s&&*s!=' ';s++){if(*s=='K')P.castle|=1;if(*s=='Q')P.castle|=2;if(*s=='k')P.castle|=4;if(*s=='q')P.castle|=8;}
  P.key^=ZC[P.castle]; if(*s)s++;
  if(*s&&*s!='-'){int e=(s[1]-'1')*8+(s[0]-'a');if(PA[P.stm^1][e]&P.bb[PAWN]&P.col[P.stm]){P.ep=e;P.key^=ZE[e&7];}s+=2;}else if(*s)s++;
  if(*s)s++; while(*s>='0'&&*s<='9')P.half=P.half*10+*s++-'0';
}

static int CLASSIC=0;
static int classic(const Pos&P){
  static const int bonus[8]={0,0,3,8,17,34,65,0};
  int phase=imin(24,popc(P.bb[KNIGHT]|P.bb[BISHOP])+2*popc(P.bb[ROOK])+4*popc(P.bb[QUEEN]));
  int total=P.psq;
  for(int c=0;c<2;c++){
    const u64 own=P.col[c], pawns=own&P.bb[PAWN], enemy=P.col[1-c]&P.bb[PAWN];
    int t=popc(own&P.bb[BISHOP])>=2?32:0;
    u64 b=pawns;
    while(b){
      int q=pop(b), r=c?7-q/8:q/8;
      if(!(adjacent[q]&pawns))t-=12;
      if(fileMask[q]&b)t-=13;
      if(!(passed[c][q]&enemy))t+=bonus[r]*(36-phase)/24;
    }
    b=own&P.bb[ROOK];
    while(b){
      int q=pop(b);
      if(!(fileMask[q]&pawns))t+=(fileMask[q]&enemy)?10:20;
    }
    int k=ksq(P,c), f=k&7,r=c?7-k/8:k/8;
    int center=6-(iabs(2*f-7)+iabs(2*r-7))/2;
    int safety=-r*12+iabs(2*f-7)*3+9*popc(KG[k]&pawns);
    t+=(phase*safety+(24-phase)*center*10)/24;
    total+=c?-t:t;
  }
  return P.stm?-total:total;
}
static int evaluate(const Pos&P){
  if(CLASSIC)return classic(P)*(200-imin(P.half,100))/200;
  const i16*a=P.acc[P.stm],*b=P.acc[P.stm^1];i32 sum=0;
#ifdef __AVX2__
  static_assert(NH%16==0,"AVX2 requires full vectors");
  __m256i sums=_mm256_setzero_si256();
  for(int side=0;side<2;side++){
    for(int i=0;i<NH;i+=16){
      __m256i x=_mm256_loadu_si256((const __m256i*)((side?b:a)+i));
      x=_mm256_min_epi16(_mm256_max_epi16(x,_mm256_setzero_si256()),_mm256_set1_epi16(QA));
      __m256i w=_mm256_loadu_si256((const __m256i*)(net_out+side*NH+i));
      sums=_mm256_add_epi32(sums,_mm256_madd_epi16(x,w));
    }
  }
  int lanes[8];_mm256_storeu_si256((__m256i*)lanes,sums);
  for(int x:lanes)sum+=x;
#else
  for(int i=0;i<NH;i++){int x=a[i];x=x<0?0:x>QA?QA:x;sum+=x*net_out[i];}
  for(int i=0;i<NH;i++){int x=b[i];x=x<0?0:x>QA?QA:x;sum+=x*net_out[NH+i];}
#endif
  int v=(int)(((long long)sum+net_ob)*SCALE/(QA*QB));
  v=(v+classic(P))/2;

  v=v*(200-imin(P.half,100))/200;
  return v<-20000?-20000:v>20000?20000:v;
}

static bool dead(const Pos&P){return !(P.bb[PAWN]|P.bb[ROOK]|P.bb[QUEEN])&&popc(P.occ())<=3;}

struct TTE{u64 key;u16 move;i16 score,eval;i8 depth;unsigned char flag;};
const int TTBITS=20; static TTE TT[1<<TTBITS];
// Copy entire entries under striped locks. Never hold a lock across recursion.
#ifdef TORRES_SMP
static std::atomic<bool> busy[16384]{};
struct TableGuard{
  int slot;
  TableGuard(u64 key):slot(key&16383){
    if(parallelSearch)while(busy[slot].exchange(true,std::memory_order_acquire)){}
  }
  ~TableGuard(){if(parallelSearch)busy[slot].store(false,std::memory_order_release);}
};
#endif
static inline TTE probe(u64 key){
#ifdef TORRES_SMP
  TableGuard guard(key);
#endif
  return TT[key&((1<<TTBITS)-1)];
}
static inline void store_entry(TTE e){
#ifdef TORRES_SMP
  TableGuard guard(e.key);
#endif
  auto& slot=TT[e.key&((1<<TTBITS)-1)];
  if(slot.key==e.key){
    if(!e.depth&&slot.depth>0)return;
    if(e.flag!=3&&slot.depth>e.depth+4)return;
    if(!e.move)e.move=slot.move;
  }
  slot=e;
}
static LOCAL int correction[2][16384];
static inline int& pawn_bias(const Pos&P){
  u64 a=(P.bb[PAWN]&P.col[0])*0x9e3779b97f4a7c15ULL;
  u64 b=(P.bb[PAWN]&P.col[1])*0xd6e8feb86659fd93ULL;
  return correction[P.stm][(a^b)>>50];
}
static const int VAL[7]={100,320,330,500,900,20000,0};
static LOCAL u64 NODES,LIMIT_NODES; static LOCAL long long T0,SOFT,HARD; static LOCAL volatile int STOP;
static LOCAL u16 killers[MAXPLY+2][2],counter[64][64],PV[MAXPLY+2][MAXPLY+2]; static LOCAL int PVN[MAXPLY+2];
static LOCAL int hist[2][64][64],caph[12][64][6],evstack[MAXPLY+2];
static LOCAL u64 reps[1200]; static LOCAL int nrep; static int LMR[64][64];

static bool see_ge(const Pos&P,u16 m,int th){
  if(mflag(m))return 0>=th;
  int f=mfrom(m),t=mto(m);int bal=VAL[ptype(P,t)]-th;if(bal<0)return false;
  bal=VAL[ptype(P,f)]-bal;if(bal<=0)return true;
  u64 o=P.occ()^bit(f)^bit(t);int stm=P.stm;u64 att=attackers(P,t,o);int res=1;
  for(;;){stm^=1;att&=o;u64 mine=att&P.col[stm];if(!mine)break;res^=1;int p=0;u64 x=0;
    for(;p<6;p++){x=mine&P.bb[p];if(x)break;}
    if(p==KING)return (att&P.col[stm^1])?res^1:res;
    bal=VAL[p]-bal;if(bal<res)break;
    o^=x&-x;
    if(p==PAWN||p==BISHOP||p==QUEEN)att|=batt(t,o)&(P.bb[BISHOP]|P.bb[QUEEN]);
    if(p==ROOK||p==QUEEN)att|=ratt(t,o)&(P.bb[ROOK]|P.bb[QUEEN]);
  }
  return res;
}
static inline bool is_noisy(const Pos&P,u16 m){return P.board[mto(m)]!=12||mflag(m)==1||mflag(m)>=4;}
// Learn quiet replies conditioned on the previous piece and destination.
static LOCAL int replies[12][64][64];
static inline int* reply_table(const Pos&P,u16 prev){
  if(!prev)return nullptr;
  int sq=mto(prev),piece=P.board[sq];
  return piece<12?replies[piece][sq]:nullptr;
}
static void score_moves(const Pos&P,List&L,u16 tm,int ply,u16 prev){
  int* reply=reply_table(P,prev);
  for(int i=0;i<L.n;i++){u16 m=L.m[i];int s;
    if(m==tm)s=1<<30;
    else if(is_noisy(P,m)){int v=mflag(m)==1?PAWN:ptype(P,mto(m));int g=v==NONE?0:VAL[v];
      s=(see_ge(P,m,-20)?(1<<28):-(1<<28))+g*16+caph[(int)P.board[mfrom(m)]][mto(m)][v==NONE?PAWN:v]/16+(mflag(m)==7?20000:mflag(m)>=4?-(1<<27):0);}
    else if(ply>=0&&m==killers[ply][0])s=(1<<27);
    else if(ply>=0&&m==killers[ply][1])s=(1<<27)-1;
    else if(prev&&m==counter[mfrom(prev)][mto(prev)])s=(1<<27)-2;
    else s=hist[P.stm][mfrom(m)][mto(m)]+(reply?reply[mto(m)]:0);
    L.s[i]=s;}
}
static inline u16 pick(List&L,int i){int b=i;for(int j=i+1;j<L.n;j++)if(L.s[j]>L.s[b])b=j;
  u16 m=L.m[b];int s=L.s[b];L.m[b]=L.m[i];L.s[b]=L.s[i];L.m[i]=m;L.s[i]=s;return m;}

#ifdef TRACE
#include "trace.h"
#endif
static inline void check_time(){
#ifdef TORRES_SMP
  if(workerIndex&&(NODES&127)==0&&cancelWorkers.load(std::memory_order_relaxed))STOP=1;
#endif
#ifdef TRACE
  if((NODES&2047)==0)trace_tick();
#endif
  if((NODES&511)==0&&HARD&&now_ms()-T0>=HARD)STOP=1;
  if(LIMIT_NODES&&NODES>=LIMIT_NODES)STOP=1;
}
static inline int to_tt(int s,int ply){return s>=MATE_IN?s+ply:s<=-MATE_IN?s-ply:s;}
static inline int from_tt(int s,int ply){return s>=MATE_IN?s-ply:s<=-MATE_IN?s+ply:s;}

// The final entry is the current position. Count a search cycle once,
// but require two earlier occurrences for a draw from game history.
static bool repeated(const Pos&P,int ply){
  int previous=0;
  for(int back=4;back<=P.half&&back<nrep;back+=2){
    if(reps[nrep-1-back]!=P.key)continue;
    if(back<=ply||++previous>=2)return true;
  }
  return false;
}
static int qsearch(const Pos&P,int alpha,int beta,int ply){
  NODES++;check_time();if(STOP)return 0;
  PVN[ply]=0;
  if(dead(P)||(P.half>=4&&repeated(P,ply)))return 0;
  if(ply>=MAXPLY)return evaluate(P);
  TTE e=probe(P.key);u16 tm=0;
  if(e.key==P.key){tm=e.move;int s=from_tt(e.score,ply);
    if(beta-alpha==1&&(e.flag==3||(e.flag==1&&s>=beta)||(e.flag==2&&s<=alpha)))return s;}
  const int initialAlpha=alpha;
  bool chk=in_check(P);int best=-INF,stat=0;
  int raw=0;
  if(!chk){raw=e.key==P.key?e.eval:evaluate(P);stat=raw+pawn_bias(P)/256;best=stat;if(best>=beta)return best;if(best>alpha)alpha=best;}
  List L;gen(P,L,!chk);score_moves(P,L,tm,-1,0);int legal=0;u16 bm=0;
  for(int i=0;i<L.n;i++){u16 m=pick(L,i);
    if(!chk&&!see_ge(P,m,0))continue;
    if(!chk&&mflag(m)<4){int v=mflag(m)==1?PAWN:ptype(P,mto(m));if(stat+VAL[v]+200<=alpha)continue;}
    Pos Q=P;if(!make(Q,m))continue;legal++;
    reps[nrep++]=Q.key;
    int s=-qsearch(Q,-beta,-alpha,ply+1);nrep--;if(STOP)return 0;
    if(s>best){best=s;if(s>alpha){alpha=s;bm=m;if(s>=beta)break;}}

  }
  if(chk&&!legal)return -MATE+ply;
  if(e.key!=P.key||e.depth<=0){e.key=P.key;e.move=bm;e.score=(i16)to_tt(best,ply);e.eval=(i16)raw;e.depth=0;e.flag=best>=beta?1:best>initialAlpha?3:2;store_entry(e);}
  return best;
}

static void upd(int&h,int bonus){h+=bonus-h*iabs(bonus)/16384;}

static LOCAL u64 effort[4096];
static int search(const Pos&P,int depth,int alpha,int beta,int ply,bool cut,u16 prev,u16 excl){
  bool root=ply==0,pvn=beta-alpha>1;PVN[ply]=0;
  bool chk=in_check(P);
  if(depth<=0&&!chk)return qsearch(P,alpha,beta,ply);
  if(depth<1)depth=1;
  NODES++;check_time();if(STOP)return 0;
  if(!root){
    if(P.half>=100&&!chk)return 0;
    if(dead(P))return 0;
    if(repeated(P,ply))return 0;
    if(ply>=MAXPLY-1)return evaluate(P);
    alpha=imax(alpha,-MATE+ply);beta=imin(beta,MATE-ply-1);if(alpha>=beta)return alpha;
  }
  TTE e=probe(P.key);bool hit=e.key==P.key&&!excl;
  u16 tm=hit?e.move:0;int ts=hit?from_tt(e.score,ply):0,td=hit?e.depth:-1,tf=hit?e.flag:0;
  if(hit&&!pvn&&td>=depth&&P.half<90&&(tf==3||(tf==1&&ts>=beta)||(tf==2&&ts<=alpha)))return ts;
  int raw=chk?0:(hit?e.eval:evaluate(P));
  int stat=chk?-INF:raw+pawn_bias(P)/256,ev=stat;
  if(hit&&!chk&&(tf==3||(tf==1&&ts>stat)||(tf==2&&ts<stat)))ev=ts;
  evstack[ply]=stat;
  bool improving=!chk&&ply>=2&&stat>evstack[ply-2];
  killers[ply+1][0]=killers[ply+1][1]=0;
  if(!pvn&&!chk&&!excl){
    if(depth<=8&&ev-80*(depth-improving)>=beta&&ev<MATE_IN)return ev;
    if(depth<=3&&ev+250*depth<=alpha){int s=qsearch(P,alpha,alpha+1,ply);if(s<=alpha)return s;}
    if(prev&&depth>=3&&ev>=beta&&stat>=beta-30&&(P.col[P.stm]&~(P.bb[PAWN]|P.bb[KING]))){
      int R=4+depth/4+imin((ev-beta)/200,3);Pos Q=P;make_null(Q);reps[nrep++]=Q.key;
#ifdef TRACE
      tcur[ply+1]=-1;
#endif
      int s=-search(Q,depth-R,-beta,-beta+1,ply+1,!cut,0,0);nrep--;if(STOP)return 0;
      if(s>=beta)return s>=MATE_IN?beta:s;
    }
  }
  // ProbCut: verify promising captures twice before pruning a non-PV node.
  if(!pvn&&!chk&&!excl&&depth>=5&&iabs(beta)<MATE_IN-300){
    int bound=beta+180-40*improving;
    if(!(hit&&td>=depth-3&&tf!=1&&ts<bound)){
      List captures;gen(P,captures,true);score_moves(P,captures,tm,-1,0);
      for(int i=0;i<captures.n;i++){
        u16 move=pick(captures,i);
        if(!see_ge(P,move,bound-stat))continue;
        Pos child=P;if(!make(child,move))continue;
#ifdef TRACE
        tcur[ply+1]=-1;
#endif
        reps[nrep++]=child.key;
        int score=-qsearch(child,-bound,1-bound,ply+1);
        if(!STOP&&score>=bound)
          score=-search(child,depth-4,-bound,1-bound,ply+1,!cut,move,0);
        --nrep;
        if(STOP)return 0;
        if(score>=bound&&score<MATE_IN)return score-(bound-beta);
      }
    }
  }
  if(!excl&&depth>=4&&!tm&&(pvn||cut))depth--;
  List L;gen(P,L,false);score_moves(P,L,tm,ply,prev);
  int best=-INF,legal=0,quiets=0,flag=2;u16 bm=0,qt[64],ct[32];int nq=0,nc=0;
  for(int i=0;i<L.n;i++){u16 m=pick(L,i);if(m==excl)continue;
    bool noisy=is_noisy(P,m);
    if(!root&&!chk&&best>-MATE_IN){
      if(!noisy){
        if(!pvn&&!chk&&depth<=8&&quiets>(3+depth*depth)/(improving?1:2))continue;
        if(!chk&&depth<=7&&ev+120+90*depth<=alpha&&legal>0)continue;
        if(depth<=8&&!see_ge(P,m,-60*depth))continue;
      }else if(depth<=6&&!see_ge(P,m,-25*depth*depth))continue;
    }
    int ext=0;

    if(!root&&depth>=7&&m==tm&&!excl&&(tf&1)&&td>=depth-3&&iabs(ts)<MATE_IN&&ply<40){
      int sb=ts-2*depth;int s=search(P,(depth-1)/2,sb-1,sb,ply,cut,prev,m);if(STOP)return 0;
      if(s<sb)ext=1+(!pvn&&s<sb-30&&ply<20);else if(sb>=beta)return sb;else if(ts>=beta)ext=-1;
      PVN[ply]=0;
    }
    Pos Q=P;if(!make(Q,m))continue;legal++;if(!noisy)quiets++;
    bool gives=in_check(Q);if(gives&&!ext&&ply<60)ext=1;
#ifdef TRACE
    tcur[ply+1]=trace_add(tcur[ply],m,false);
#endif
    u64 before=NODES;
    int nd=depth-1+ext,s;int h=hist[P.stm][mfrom(m)][mto(m)];
    reps[nrep++]=Q.key;
    if(depth>=3&&legal>1+root*2&&(!noisy||L.s[i]<0)){
      int R=LMR[imin(depth,63)][imin(legal,63)];
      R+=!pvn+(cut?1:0)-improving-gives;
      if(!noisy){if(m==killers[ply][0]||m==killers[ply][1])R--;R-=h/8192;}
      int d=imax(1,imin(nd-R,nd));
      s=-search(Q,d,-alpha-1,-alpha,ply+1,true,m,0);
      if(s>alpha&&d<nd)s=-search(Q,nd,-alpha-1,-alpha,ply+1,!cut,m,0);
    }else if(!pvn||legal>1)s=-search(Q,nd,-alpha-1,-alpha,ply+1,!cut,m,0);
    if(pvn&&(legal==1||(s>alpha&&(root||s<beta))))s=-search(Q,nd,-beta,-alpha,ply+1,false,m,0);
    nrep--;if(STOP)return 0;
    if(root)effort[m&4095]+=NODES-before;
    if(s>best){best=s;
      if(s>alpha){alpha=s;bm=m;flag=3;
        PV[ply][0]=m;for(int k=0;k<PVN[ply+1];k++)PV[ply][k+1]=PV[ply+1][k];PVN[ply]=PVN[ply+1]+1;
        if(s>=beta){flag=1;
          int bonus=imin(1600,depth*depth*16);
          if(!noisy){
            if(killers[ply][0]!=m){killers[ply][1]=killers[ply][0];killers[ply][0]=m;}
            if(int* reply=reply_table(P,prev)){
              upd(reply[mto(m)],bonus);
              for(int k=0;k<nq;k++)if(mto(qt[k])!=mto(m))upd(reply[mto(qt[k])],-bonus/2);
            }
            if(prev)counter[mfrom(prev)][mto(prev)]=m;
            upd(hist[P.stm][mfrom(m)][mto(m)],bonus);
            for(int k=0;k<nq;k++)upd(hist[P.stm][mfrom(qt[k])][mto(qt[k])],-bonus);
          }else{int v=ptype(P,mto(m));upd(caph[(int)P.board[mfrom(m)]][mto(m)][v==NONE?PAWN:v],bonus);}
          for(int k=0;k<nc;k++){u16 c=ct[k];int v=ptype(P,mto(c));upd(caph[(int)P.board[mfrom(c)]][mto(c)][v==NONE?PAWN:v],-bonus);}
          break;
        }
      }
    }
    if(m!=bm){if(!noisy&&nq<64)qt[nq++]=m;else if(noisy&&nc<32)ct[nc++]=m;}
  }
  if(!legal)return excl?alpha:chk?-MATE+ply:0;
  if(!excl){e.move=bm?bm:(e.key==P.key?e.move:0);e.key=P.key;e.score=(i16)to_tt(best,ply);e.eval=(i16)raw;e.depth=(i8)imin(depth,120);e.flag=(unsigned char)flag;store_entry(e);}
  if(!chk&&!excl&&iabs(best)<MATE_IN&&(!bm||!is_noisy(P,bm))&&
     (flag==3||(flag==1&&best>stat)||(flag==2&&best<stat))){
    int& bias=pawn_bias(P);
    int target=imax(-96,imin(96,best-raw))*256;
    bias+=(target-bias)*imin(depth+1,16)/128;
  }
  return best;
}

static double ln_(double x){int k=0;while(x>=2){x/=2;k++;}double y=(x-1)/(x+1),y2=y*y,t=y,s=0;for(int i=1;i<20;i+=2){s+=t/i;t*=y2;}return 2*s+k*0.6931471805599453;}
static void engine_init(){
  init_eval();
  for(int s=0;s<64;s++){int r=s/8,f=s%8;KN[s]=KG[s]=PA[0][s]=PA[1][s]=0;
    for(int t=0;t<64;t++){int dr=t/8-r,df=t%8-f,a=iabs(dr),b=iabs(df);
      if((a==1&&b==2)||(a==2&&b==1))KN[s]|=bit(t); if(imax(a,b)==1)KG[s]|=bit(t);
      if(b==1&&dr==1)PA[0][s]|=bit(t); if(b==1&&dr==-1)PA[1][s]|=bit(t);}
    CMASK[s]=15;}
  CMASK[4]=12;CMASK[7]=14;CMASK[0]=13;CMASK[60]=3;CMASK[63]=11;CMASK[56]=7;
  init_magic(false,MB,TB);init_magic(true,MR,TR);
  for(int c=0;c<2;c++)for(int p=0;p<6;p++)for(int s=0;s<64;s++)ZP[c][p][s]=rnd();
  for(int i=0;i<16;i++)ZC[i]=rnd();for(int i=0;i<8;i++)ZE[i]=rnd();ZS=rnd();
  for(int d=1;d<64;d++)for(int m=1;m<64;m++)LMR[d][m]=(int)(0.75+ln_(d)*ln_(m)/2.25);
}
static void reset_history(){clr(correction);clr(hist);clr(caph);clr(replies);clr(killers);clr(counter);}

static void engine_newgame(){clr(TT);reset_history();}

static void move_str(u16 m,char*o){o[0]='a'+(mfrom(m)&7);o[1]='1'+(mfrom(m)>>3);o[2]='a'+(mto(m)&7);o[3]='1'+(mto(m)>>3);o[4]=mflag(m)>=4?"nbrq"[mflag(m)-4]:0;o[5]=0;}
static u16 parse_move(const Pos&P,const char*s){
  List L;gen(P,L,false);for(int i=0;i<L.n;i++){char b[6];move_str(L.m[i],b);int k=0;while(b[k]&&s[k]==b[k])k++;
    if(!b[k]&&(s[k]==0||s[k]==' '||s[k]=='\n'||s[k]=='\r')){Pos Q=P;if(make(Q,L.m[i]))return L.m[i];}}return 0;}

static Pos ROOT; static LOCAL int LAST_SCORE,LAST_DEPTH;
static void set_position(const char*fen){set_fen(ROOT,fen);nrep=0;reps[nrep++]=ROOT.key;}
static bool play(const char*s){u16 m=parse_move(ROOT,s);if(!m)return false;make(ROOT,m);if(ROOT.half==0)nrep=0;
  if(nrep>=1000)nrep=0;reps[nrep++]=ROOT.key;return true;}

static u16 think(long long soft,long long hard,int maxd,u64 maxn){
  
#ifdef TRACE
  trace_reset();
#endif
  clr(effort);
  T0=now_ms();SOFT=soft;HARD=hard;LIMIT_NODES=maxn;NODES=0;STOP=0;clr(killers);
  u16 best=0;{List L;gen(ROOT,L,false);for(int i=0;i<L.n;i++){Pos Q=ROOT;if(make(Q,L.m[i])){best=L.m[i];break;}}}
  int score=0,stable=0;LAST_DEPTH=0;LAST_SCORE=0;int saved=nrep;
  for(int d=1+workerIndex%3;d<=maxd&&d<MAXPLY-4;d++){
    int delta=18,a=-INF,b=INF;if(d>=5){a=score-delta;b=score+delta;}int s;
    for(;;){s=search(ROOT,d,a,b,0,false,0,0);nrep=saved;if(STOP)break;
      if(s<=a){b=(a+b)/2;a=imax(-INF,s-delta);}else if(s>=b)b=imin(INF,s+delta);else break;
      delta+=delta/2+5;}
    if(STOP)break;
    int drop=score-s;score=s;u16 nb=PVN[0]?PV[0][0]:best;stable=nb==best?stable+1:0;best=nb;
    LAST_SCORE=s;LAST_DEPTH=d;
#ifdef TRACE
    for(int i=0,at=0;i<PVN[0]&&i<TPLY+4&&at>=0;i++)at=trace_add(at,PV[0][i],true);
#endif
    if(!workerIndex)info_line(d,s,NODES,now_ms()-T0,PV[0],PVN[0]);
    if(SOFT&&d>=3){
      double share=double(effort[best&4095])/double(NODES);
      double k=(stable>=5?.78:stable>=2?1.0:1.34)*(1.36-.79*share);
      if(drop>25)k*=1.32;
      if(drop>75)k*=1.18;
      if(now_ms()-T0>=SOFT*k||iabs(s)>=MATE_IN)break;
    }
  }
  return best;
}
static u64 perft(const Pos&P,int d){if(!d)return 1;List L;gen(P,L,false);u64 n=0;for(int i=0;i<L.n;i++){Pos Q=P;if(make(Q,L.m[i]))n+=perft(Q,d-1);}return n;}
