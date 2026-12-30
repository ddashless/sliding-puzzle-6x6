// Two joined stages: A tiles first, then B tiles, then a rest of known cost.
// Every state of stage A whose bound (steps + worst B) is above the target is walked to its end. Only the B placements
// that are really bad at that end can fail; they are carried back along the walk and listed as complete states.
// Each failing state is then solved explicitly by other walks, including the mirrored order. What is left is written out.
// usage: walk n "fixed" "A" wA prefixA "B" wB prefixB target tries leftfile
// optional files named in the environment: EXTRA (first stages inside A plus an exact table), CHAINS (other orders)
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <atomic>
#include <mutex>
#include <omp.h>
#include <sys/mman.h>
using namespace std; typedef uint64_t u64;
#define DIE(...) do{fprintf(stderr,__VA_ARGS__);exit(1);}while(0)
#define CHECK(x) do{if(!(x))DIE("check failed line %d\n",__LINE__);}while(0)
static vector<int> ints(const char*s){vector<int>v;stringstream ss(s);int x;while(ss>>x)v.push_back(x);return v;}
int n;
struct Stage{ int m=0,k; vector<int> tiles; int id[64],cell[64],w[64]; int nbc[64],nb[64][4]; vector<uint32_t> t32; vector<u64> t64; string pre; bool notable=false;
  void load(vector<int> fixed,vector<int> T,const char*wf,const char*prefix){ tiles=T;k=T.size();pre=prefix; for(int i=0;i<64;i++){id[i]=-1;w[i]=-1;nbc[i]=0;}
    for(int i=0;i<n*n;i++)if(find(fixed.begin(),fixed.end(),i)==fixed.end()){id[i]=m;cell[m++]=i;}
    for(int c=0;c<n*n;c++)if(id[c]>=0)for(int d=0;d<4;d++){int r=c/n+(d==0)-(d==1),q=c%n+(d==2)-(d==3);if(r<0||q<0||r>=n||q>=n||id[r*n+q]<0)continue;nb[c][nbc[c]++]=r*n+q;}
    ifstream f(wf);CHECK(f);string l;while(getline(f,l)){int x,y;if(sscanf(l.c_str(),"W %d %d",&x,&y)==2)w[x]=y;}
    if(notable)return;
    u64 size=1;for(int i=0;i<k;i++)size*=m; FILE*g=fopen((pre+".bit").c_str(),"rb");CHECK(g);
    if(m<=32){t32.reserve(size);madvise((void*)(((u64)t32.data()+4095)&~4095ull),size*4>8192?size*4-4096:0,MADV_HUGEPAGE);t32.resize(size);CHECK(fread(t32.data(),4,size,g)==size);}else{t64.reserve(size);madvise((void*)(((u64)t64.data()+4095)&~4095ull),size*8>8192?size*8-4096:0,MADV_HUGEPAGE);t64.resize(size);CHECK(fread(t64.data(),8,size,g)==size);} CHECK(fgetc(g)==EOF);fclose(g);}
  bool bit(const int*pos,int b)const{u64 x=0;for(int i=0;i<k;i++)x=x*m+id[pos[tiles[i]]];return (m<=32?t32[x]:t64[x])>>id[b]&1;}
  bool home(const int*pos)const{for(int t:tiles)if(pos[t]!=t)return false;return true;}
};
// Board: pos[tile]=cell for followed tiles, at[cell]=tile or -1, b=empty cell
struct Board{ int pos[64]; int at[64]; int b; void go(int c){int t=at[c];at[b]=t;if(t>=0)pos[t]=b;at[c]=-1;b=c;} };
// walk down from the current state; returns steps; the end satisfies w[b]==remaining value. val<0: value unknown.
// seq (optional) receives the cells visited by the empty square.
int down(const Stage&S,Board&B,unsigned&rng,vector<int>*seq){ int steps=0; 
  // the value mod 4 is known: parity from the empty cell and the weights, second bit from the table
  auto par=[&](int c){return (c/n+c%n)&1;}; int base=-1; for(int c=0;c<n*n;c++)if(S.id[c]>=0&&S.w[c]>=0){base=(S.w[c]+par(c))&1;break;}
  auto mod4=[&](){return 2*S.bit(B.pos,B.b)+((par(B.b)+base)&1);};
  int v=mod4();
  for(;;){ if(S.home(B.pos)&&S.w[B.b]>=0&&(S.w[B.b]&3)==v) { return steps; }
    int c=S.nbc[B.b],s=(rng=rng*1664525u+1013904223u)>>16; bool ok=false; int from=B.b;
    for(int j=0;j<c;j++){int q=S.nb[from][(j+s)%c]; B.go(q); if(mod4()==((v+3)&3)){ok=true;break;} B.go(from);}
    CHECK(ok); v=(v+3)&3; steps++; if(seq)seq->push_back(B.b); CHECK(steps<400);} }
atomic<unsigned long long> win[64],bwin[4];
Stage A,B; vector<vector<Stage*>> chains; // other orders, from the file named in CHAINS
int solve(Board X,unsigned&rng,int which){ int s=0; if(which<0){s=down(A,X,rng,0);s+=down(B,X,rng,0);CHECK(B.home(X.pos)&&A.home(X.pos));return s+B.w[X.b];}
  for(Stage*g:chains[which])s+=down(*g,X,rng,0); CHECK(B.home(X.pos)&&A.home(X.pos)); return s+B.w[X.b]; }
// the same walks for many boards at once: the table reads of all of them are started before the first is needed
void downmany(const Stage&S,Board**Bs,int cnt,int*len,unsigned&rng){ const int k=S.k; int base=-1; auto par=[&](int c){return (c/n+c%n)&1;}; for(int c=0;c<n*n;c++)if(S.id[c]>=0&&S.w[c]>=0){base=(S.w[c]+par(c))&1;break;}
  int64_t pw[8]; {int64_t x=1;for(int i=k-1;i>=0;i--){pw[i]=x;x*=S.m;}} int which[64]; for(int i=0;i<64;i++)which[i]=-1; for(int i=0;i<k;i++)which[S.tiles[i]]=i;
  auto fetch=[&](u64 x){if(S.m<=32)__builtin_prefetch(&S.t32[x]);else __builtin_prefetch(&S.t64[x]);}; auto rd=[&](u64 x,int b)->int{return (S.m<=32?(u64)S.t32[x]:S.t64[x])>>S.id[b]&1;};
  struct St{u64 ix,nx[4];int v,s,steps;}; vector<St> st(cnt); vector<int> act(cnt); for(int i=0;i<cnt;i++){act[i]=i;u64 x=0;for(int j=0;j<k;j++)x=x*S.m+S.id[Bs[i]->pos[S.tiles[j]]];st[i].ix=x;st[i].steps=0;fetch(x);}
  for(int i=0;i<cnt;i++)st[i].v=2*rd(st[i].ix,Bs[i]->b)+((par(Bs[i]->b)+base)&1);
  while(act.size()){ size_t o=0;
    for(int i:act){ Board&X=*Bs[i]; St&t=st[i]; if(S.home(X.pos)&&S.w[X.b]>=0&&(S.w[X.b]&3)==t.v){len[i]=t.steps;continue;} act[o++]=i; int c=S.nbc[X.b]; t.s=((rng=rng*1664525u+1013904223u)>>16)%c;
      for(int j=0;j<c;j++){int q=S.nb[X.b][j],tl=X.at[q]; u64 x=t.ix; if(tl>=0&&which[tl]>=0)x+=pw[which[tl]]*(S.id[X.b]-S.id[q]); t.nx[j]=x; fetch(x);} }
    act.resize(o);
    for(int i:act){ Board&X=*Bs[i]; St&t=st[i]; int c=S.nbc[X.b],want=(t.v+3)&3; bool ok=false; for(int z=0;z<c;z++){int j=(z+t.s)%c,q=S.nb[X.b][j]; if(2*rd(t.nx[j],q)+((par(q)+base)&1)==want){X.go(q);t.ix=t.nx[j];t.v=want;ok=true;break;}} CHECK(ok); t.steps++; CHECK(t.steps<400); } } }
// listed B states (value >= listmin) in an open-addressing table: key -> value; absent means value < listmin
struct Top{ vector<u64> t; u64 sz; static u64 mix(u64 x){x*=0x9E3779B97F4A7C15ull;return x^(x>>29);}
  u64 slot(u64 key)const{return (unsigned __int128)mix(key)*sz>>64;}
  void init(u64 cnt){sz=(cnt<110000000?cnt*2:cnt<400000000?cnt+cnt/4:cnt+cnt/8)+1024;t.reserve(sz);madvise((void*)(((u64)t.data()+4095)&~4095ull),sz*8-4096,MADV_HUGEPAGE);t.assign(sz,0);} void put(u64 key,int v){u64 i=slot(key);while(t[i])if(++i==sz)i=0;t[i]=key*1024+v;}
  void pre(u64 key)const{__builtin_prefetch(&t[slot(key)]);}
  int get(u64 key)const{u64 i=slot(key);while(t[i]){if(t[i]>>10==key)return t[i]&1023;if(++i==sz)i=0;}return -1;} } topB;
// Beam search on complete states. Each node carries the exact first-stage values of several orders (plain and mirrored),
// updated by one table bit per move. Promising nodes are finished by real walks, so every success is a real solution.
int mir(int c); bool symg; int targetg; atomic<unsigned long long> bcalls,bnodes,bwalks;
Board mirror(const Board&Y){ Board M; memset(&M,-1,sizeof M); M.b=mir(Y.b); for(int q=0;q<n*n;q++)if(Y.at[q]>=0){M.at[mir(q)]=mir(Y.at[q]);M.pos[mir(Y.at[q])]=mir(q);} return M; }
struct Node{ u64 ix[12]; short v[12]; unsigned char p[12]; unsigned char b; int sc; };
struct BeamSetup{ int s=0,nv=0,k=0; const Stage*S[12]; int wh[12]; int tl[12]; int64_t pw[12][12]; int cellid[12][64]; } bs_; // filled once
void beamsetup(){ auto&g=bs_; g.S[0]=&A;g.wh[0]=-1;g.s=1; for(size_t i=0;i<chains.size()&&g.s<6;i++){g.S[g.s]=chains[i][0];g.wh[g.s++]=i;} g.nv=symg?2*g.s:g.s; for(int i=g.s;i<g.nv;i++)g.S[i]=g.S[i-g.s];
  for(int t:A.tiles)g.tl[g.k++]=t; for(int t:B.tiles)g.tl[g.k++]=t;
  for(int i=0;i<g.nv;i++){ const Stage&Q=*g.S[i%g.s]; bool m=i>=g.s; for(int c=0;c<n*n;c++)g.cellid[i][c]=Q.id[m?mir(c):c]; for(int j=0;j<g.k;j++){ int t=m?mir(g.tl[j]):g.tl[j]; int64_t w=1; g.pw[i][j]=0; for(int z=Q.k-1;z>=0;z--){if(Q.tiles[z]==t)g.pw[i][j]=w;w*=Q.m;} } } }
int beam(const Board&Y,int width,int depth,int evals,unsigned&rng,int&dep){ bcalls++; const auto&G=bs_; const int nv=G.nv,k=G.k;
  Node r; r.b=Y.b; Board YM=mirror(Y); for(int j=0;j<k;j++)r.p[j]=Y.pos[G.tl[j]];
  for(int i=0;i<nv;i++){Board z=i<G.s?Y:YM; const Stage&g=*G.S[i]; int l=down(g,z,rng,0); r.v[i]=l+g.w[z.b]; r.ix[i]=0; for(int j=0;j<k;j++)r.ix[i]+=G.pw[i][j]*G.cellid[i][r.p[j]];}
  auto score=[&](Node&x){int a=9999,c=9999;for(int i=0;i<nv;i++){int y=x.v[i];if(y<a){c=a;a=y;}else if(y<c)c=y;} x.sc=a*4+c;};
  score(r); static thread_local vector<Node> cur,nx; static thread_local vector<u64> seen; size_t cap=1024; while(cap<(size_t)width*depth*5)cap*=2; if(seen.size()!=cap)seen.assign(cap,0); else fill(seen.begin(),seen.end(),0);
  auto fresh=[&](const Node&x){u64 h=x.b+1;for(int j=0;j<k;j++)h=h*64+x.p[j]; if(k>9){h=x.b+1;for(int j=0;j<k;j++){h=(h^x.p[j])*0x9E3779B97F4A7C15ull;h^=h>>32;}} u64 q=Top::mix(h)&(cap-1); while(seen[q]){if(seen[q]==h)return false;q=(q+1)&(cap-1);} seen[q]=h; return true;};
  fresh(r); cur.assign(1,r); int best=9999;
  for(int d=1;d<=depth;d++){ nx.clear();
    for(auto&x:cur)for(int j=0;j<A.nbc[x.b];j++){ int q=A.nb[x.b][j]; Node y=x; int t=-1; for(int z=0;z<k;z++)if(x.p[z]==q)t=z; if(t>=0)y.p[t]=x.b; y.b=q; if(!fresh(y))continue;
      for(int i=0;i<nv;i++){ const Stage&g=*G.S[i]; if(t>=0)y.ix[i]+=G.pw[i][t]*(G.cellid[i][x.b]-G.cellid[i][q]); } nx.push_back(y); }
    if(nx.empty())break; const bool ev=d%5==0||d==depth; bnodes+=nx.size();
    for(size_t u0=0;u0<nx.size();u0+=32){ size_t u1=min(nx.size(),u0+32); for(size_t u=u0;u<u1;u++)for(int i=0;i<nv;i++){const Stage&g=*G.S[i]; if(g.m<=32)__builtin_prefetch(&g.t32[nx[u].ix[i]]);else __builtin_prefetch(&g.t64[nx[u].ix[i]]);}
    for(size_t u=u0;u<u1;u++){ Node&y=nx[u]; for(int i=0;i<nv;i++){ const Stage&g=*G.S[i]; int nb=((g.m<=32?(u64)g.t32[y.ix[i]]:g.t64[y.ix[i]])>>G.cellid[i][y.b])&1; y.v[i]=(((y.v[i]-1)>>1)&1)==nb?y.v[i]-1:y.v[i]+1; } score(y); } }
    auto lt=[](const Node&a,const Node&b){return a.sc<b.sc;};
    if((int)nx.size()>width){nth_element(nx.begin(),nx.begin()+width,nx.end(),lt);nx.resize(width);} swap(cur,nx);
    if(!ev)continue; int ne=min(evals,(int)cur.size()); partial_sort(cur.begin(),cur.begin()+ne,cur.end(),lt);
    // promising nodes are finished by real walks, many at once; the best nodes of every order first
    static thread_local vector<Board> bd; bd.resize(64); vector<int> job[12]; for(int e=0;e<ne;e++){const Node&x=cur[e];int mn=9999;for(int i=0;i<nv;i++)mn=min(mn,(int)x.v[i]);for(int i=0;i<nv;i++)if(x.v[i]<=mn+4)job[i%G.s].push_back(e*16+i);}
    for(size_t p=0,any=1;any;p+=64){ any=0; for(int g=0;g<G.s;g++){ if(p>=job[g].size())continue; any=1; int m=min<size_t>(64,job[g].size()-p),l[64],tot[64]; Board*P[64];
        for(int q=0;q<m;q++){ const Node&x=cur[job[g][p+q]/16]; Board&z=bd[q]; memset(&z,-1,sizeof z);z.b=x.b;for(int j=0;j<k;j++){z.pos[G.tl[j]]=x.p[j];z.at[x.p[j]]=G.tl[j];} if(job[g][p+q]%16>=G.s){Board y=mirror(z);z=y;} P[q]=&z;tot[q]=d; }
        vector<const Stage*> ch; if(G.wh[g]<0)ch={&A,&B}; else ch.assign(chains[G.wh[g]].begin(),chains[G.wh[g]].end());
        for(auto S:ch){downmany(*S,P,m,l,rng);for(int q=0;q<m;q++)tot[q]+=l[q];} bwalks+=m;
        for(int q=0;q<m;q++){CHECK(A.home(P[q]->pos)&&B.home(P[q]->pos));best=min(best,tot[q]+B.w[P[q]->b]);} if(best<=targetg){dep=d;return best;} } }
  } return best; }
struct Walk{ int len,end; unsigned char fwd[64],back[64]; };
#ifndef KK
#define KK 64
#endif
const int K=KK,KX=24;
// Extra chains whose first stage uses only A tiles, so one walk serves every B placement; the rest is an exact byte table.
struct Extra{ Stage F; vector<int> rest; int id[64],m=0,base; uint8_t*y=0; }; vector<Extra*> ex;
int mir(int c){return c%n*n+c/n;}
atomic<unsigned long long> bt[4],nw,nl,T1,T2,T3;
static inline u64 now(){return u64(omp_get_wtime()*1e6);}
int main(int c,char**a){ CHECK(c==12); n=atoi(a[1]); auto fx=ints(a[2]),TA=ints(a[3]),TB=ints(a[6]); A.load(fx,TA,a[4],a[5]); auto fb=fx;fb.insert(fb.end(),TA.begin(),TA.end()); {const char*lb=getenv("LISTB"); if(lb)B.notable=true; B.load(fb,TB,a[7],a[8]);}
  if(getenv("CHAINS")){ ifstream f(getenv("CHAINS")); CHECK(f); string l; while(getline(f,l)){ vector<Stage*> ch; auto done=fx; stringstream ss(l); string x; while(getline(ss,x,';')){ vector<string> g; stringstream s2(x); string y; while(getline(s2,y,'|'))g.push_back(y); CHECK(g.size()==3);
        Stage*S=new Stage; auto T=ints(g[0].c_str()); S->load(done,T,g[1].c_str(),g[2].c_str()); done.insert(done.end(),T.begin(),T.end()); ch.push_back(S);} CHECK(done.size()==fx.size()+TA.size()+TB.size()); chains.push_back(ch);} }
  int target=atoi(a[9]),tries=atoi(a[10]); int minB=1<<30; bool sym=true; {auto z=fx;for(int&x:z)x=mir(x);sort(z.begin(),z.end());auto y=fx;sort(y.begin(),y.end());sym=z==y; z=TA;z.insert(z.end(),TB.begin(),TB.end());y=z;for(int&x:z)x=mir(x);sort(z.begin(),z.end());sort(y.begin(),y.end());sym&=z==y; for(int i=0;i<n*n;i++)sym&=B.w[i]==B.w[mir(i)]||B.id[i]<0;}
  if(getenv("EXTRA")){ ifstream f(getenv("EXTRA")); CHECK(f); string l; while(getline(f,l)){ vector<string> g; stringstream ss(l); string x; while(getline(ss,x,'|'))g.push_back(x); CHECK(g.size()==5);
      Extra*e=new Extra; auto T=ints(g[0].c_str()); e->F.load(fx,T,g[1].c_str(),g[2].c_str()); e->rest=ints(g[3].c_str()); for(int t:T)CHECK(find(TA.begin(),TA.end(),t)!=TA.end());
      for(int i=0;i<n*n;i++){e->id[i]=-1;if(find(fx.begin(),fx.end(),i)==fx.end()&&find(T.begin(),T.end(),i)==T.end())e->id[i]=e->m++;}
      {auto u=T;u.insert(u.end(),e->rest.begin(),e->rest.end());auto w=TA;w.insert(w.end(),TB.begin(),TB.end());sort(u.begin(),u.end());sort(w.begin(),w.end());CHECK(u==w);}
      u64 sz=e->m;for(size_t i=0;i<e->rest.size();i++)sz*=e->m; FILE*h=fopen(g[4].c_str(),"rb");CHECK(h);CHECK(fread(&e->base,4,1,h)==1);e->y=(uint8_t*)malloc(sz);CHECK(e->y&&fread(e->y,1,sz,h)==sz&&fgetc(h)==EOF);fclose(h);ex.push_back(e);} }
  symg=sym; targetg=target; beamsetup(); int bw=0,bd=0,be=0; if(getenv("BEAM"))CHECK(sscanf(getenv("BEAM"),"%d %d %d",&bw,&bd,&be)==3);
  if(getenv("LEFT")){ // only treat the complete states of an earlier left file: LEFT="file stride"
    char fn[300];int st;CHECK(sscanf(getenv("LEFT"),"%299s %d",fn,&st)==2); ifstream f(fn);CHECK(f);string l;vector<Board> L;int ln=0;
    while(getline(f,l)){auto x=ints(l.c_str());CHECK((int)x.size()==2+A.k+B.k); if(ln++%st)continue; Board y;memset(&y,-1,sizeof y);y.b=x[1];for(int i=0;i<A.k+B.k;i++){int t=i<A.k?A.tiles[i]:B.tiles[i-A.k];y.pos[t]=x[2+i];y.at[x[2+i]]=t;}L.push_back(y);}
    vector<int> was;{ifstream f2(fn);int l2=0;while(getline(f2,l))if(l2++%st==0)was.push_back(atoi(l.c_str()));} FILE*of=fopen(a[11],"w");CHECK(of);double t0=omp_get_wtime();int bad=0;vector<int> hist(600),dh(400);
    #pragma omp parallel for schedule(dynamic,1) reduction(+:bad)
    for(size_t i=0;i<L.size();i++){unsigned rng=i*77+5;int dep=0,v=beam(L[i],bw,bd,be,rng,dep);
      #pragma omp critical
      {v=min(v,was[i]);fprintf(of,"%d %d",v,L[i].b);for(int t:A.tiles)fprintf(of," %d",L[i].pos[t]);for(int t:B.tiles)fprintf(of," %d",L[i].pos[t]);fprintf(of,"\n");hist[min(v,599)]++; if(v<=target)dh[dep]++;} if(v>target)bad++;}
    fclose(of);printf("tested %zu, still above %d: %d, %.1f s, nodes %llu walks %llu\nresults:",L.size(),target,bad,omp_get_wtime()-t0,(unsigned long long)bnodes,(unsigned long long)bwalks); for(int i=0;i<600;i++)if(hist[i])printf(" %d:%d",i,hist[i]);
    printf("\ndepth of success, by tens:");for(int i=0;i<400;i+=10){int q=0;for(int j=i;j<i+10;j++)q+=dh[j];if(q)printf(" %d:%d",i,q);}puts("");return 0; }
  atomic<u64> ha(0),n1(0),nf(0),left(0),tr(0); FILE*lf=fopen(a[11],"w"); CHECK(lf); mutex mu;
  auto flip=[&](const Board&Y){Board M=Y; if(sym){memset(&M,-1,sizeof M);M.b=mir(Y.b);for(int q=0;q<n*n;q++)if(Y.at[q]>=0){M.at[mir(q)]=mir(Y.at[q]);M.pos[mir(Y.at[q])]=mir(q);}} return M;};
  // complete states (YS, mirror images MS): real solutions by the orders, then by beam search; what is still above the target goes to the left file
  auto solvegroup=[&](const vector<Board>&YS,const vector<Board>&MS,unsigned&rng){ static thread_local vector<Board> ZS;
    const int G=64,nc=(int)chains.size()+1; ZS.resize(G);
    for(size_t g0=0;g0<YS.size();g0+=G){ int m=min<size_t>(G,YS.size()-g0),bst[G]; vector<int> todo; for(int i=0;i<m;i++){todo.push_back(i);bst[i]=1<<30;}
      for(int t=0;t<tries&&todo.size();t++){ // every order, both ways round, then again with other ties and small detours
        int q=(t+(nc>1?2:0))%(2*nc),o=q/2-1,pre=t/(2*nc)<2?0:(t/(2*nc)-2)%10+1; Board*P[G]; int tot[G],l[G],c=todo.size();
        for(int i=0;i<c;i++){ Board&Z=ZS[i]; Z=(sym&&!(q&1))?MS[g0+todo[i]]:YS[g0+todo[i]]; for(int s=0;s<pre;s++){int e=A.nbc[Z.b];Z.go(A.nb[Z.b][((rng=rng*1664525u+1013904223u)>>16)%e]);} P[i]=&Z; tot[i]=pre; }
        vector<const Stage*> ch; if(o<0)ch={&A,&B}; else ch.assign(chains[o].begin(),chains[o].end());
        for(auto S:ch){downmany(*S,P,c,l,rng);for(int i=0;i<c;i++)tot[i]+=l[i];}
        vector<int> nxt; for(int i=0;i<c;i++){ CHECK(A.home(P[i]->pos)&&B.home(P[i]->pos)); int y=tot[i]+B.w[P[i]->b],w=todo[i]; bst[w]=min(bst[w],y); if(y<=target)win[t<2*nc?q:63]++; else nxt.push_back(w); tr++; } todo.swap(nxt); }
      for(int i:todo){ const Board&Y=YS[g0+i]; int best=bst[i];
      if(best>target&&bw){for(int st=0;st<4&&best>target;st++){int dep=0;static const int BW[4]={20,100,1000,10000},BD[4]={20,40,50,80},BE[4]={20,100,1000,10000};{double tb=omp_get_wtime();best=min(best,beam(Y,BW[st],BD[st],BE[st],rng,dep));bt[st]+=u64((omp_get_wtime()-tb)*1e6);}if(best<=target)bwin[st]++;}}
      if(best>target){left++;lock_guard<mutex>g(mu);fprintf(lf,"%d %d",best,Y.b);for(int t:A.tiles)fprintf(lf," %d",Y.pos[t]);for(int t:B.tiles)fprintf(lf," %d",Y.pos[t]);fprintf(lf,"\n");} }
    }
  };
  if(getenv("SOLVE")){ // only treat the complete states of a left file, read in pieces: SOLVE=file
    ifstream f(getenv("SOLVE"));CHECK(f); double t0=omp_get_wtime(); u64 in=0; bool more=true; while(more){ vector<string> L; string l; while(L.size()<1000000&&(more=(bool)getline(f,l)))L.push_back(l); in+=L.size();
      #pragma omp parallel for schedule(dynamic,1)
      for(size_t g=0;g<L.size();g+=4096){ unsigned rng=g*77+in*5+3; vector<Board> Y,M; for(size_t i=g;i<min(L.size(),g+4096);i++){ auto x=ints(L[i].c_str()); CHECK((int)x.size()==2+A.k+B.k); Board y;memset(&y,-1,sizeof y);y.b=x[1];
          for(int q=0;q<A.k+B.k;q++){int t=q<A.k?A.tiles[q]:B.tiles[q-A.k],p=x[2+q];CHECK(p>=0&&p<n*n&&p!=y.b&&y.at[p]<0);y.pos[t]=p;y.at[p]=t;} Y.push_back(y);M.push_back(flip(y)); }
        solvegroup(Y,M,rng); } }
    CHECK(f.eof()); CHECK(fclose(lf)==0); printf("SOLVE target %d: states read %llu, walks tried %llu, by beam %llu %llu %llu %llu, LEFT %llu, %.0f s, thread seconds in beams %.0f %.0f %.0f %.0f\n",target,(unsigned long long)in,(unsigned long long)tr,(unsigned long long)bwin[0],(unsigned long long)bwin[1],(unsigned long long)bwin[2],(unsigned long long)bwin[3],(unsigned long long)left,omp_get_wtime()-t0,bt[0]/1e6,bt[1]/1e6,bt[2]/1e6,bt[3]/1e6); return 0; }
  // bad B placements by empty cell
  int zmin=getenv("ZMIN")?atoi(getenv("ZMIN")):6; CHECK(zmin>0&&zmin<=K); // first walks tried when choosing the one with the fewest listed states
  int gain=getenv("GAIN")?atoi(getenv("GAIN")):0; // stop making walks when the last 32 removed less than this many percent of the states
  int topmin=getenv("TOPMIN")?atoi(getenv("TOPMIN")):0; // memory: only values from here on go in the lookup table; others found absent count as topmin-1
  CHECK(!getenv("LISTB")); vector<u64> bad[64]; vector<int> only=getenv("ENDS")?ints(getenv("ENDS")):vector<int>(); bool use[64]; for(int e=0;e<64;e++)use[e]=only.empty()||find(only.begin(),only.end(),e)!=only.end(); // ENDS: keep the lists of these end cells only (memory); walks ending elsewhere are then not used to list states
  // packed as in the .top file: value, empty cell, tiles
  {FILE*f=fopen((B.pre+".top").c_str(),"rb");CHECK(f);u64 cnt[64]={},ct=0;vector<u64> buf(1<<20);size_t g;while((g=fread(buf.data(),8,buf.size(),f))>0)for(size_t i=0;i<g;i++){u64 r=buf[i];cnt[B.cell[r>>10&63]]++;ct+=int(r&1023)>=topmin;}
    for(int e=0;e<64;e++)if(use[e])bad[e].reserve(cnt[e]);topB.init(ct);rewind(f);u64 ct2=0;while((g=fread(buf.data(),8,buf.size(),f))>0)for(size_t i=0;i<g;i++){u64 r=buf[i];int v=r&1023;if(v>=topmin){topB.put(r>>10,v);ct2++;}if(use[B.cell[r>>10&63]])bad[B.cell[r>>10&63]].push_back(r);minB=min(minB,v);}CHECK(ct2==ct);fclose(f);}
  #pragma omp parallel for schedule(dynamic,1)
  for(int e=0;e<64;e++)stable_sort(bad[e].begin(),bad[e].end(),[](u64 x,u64 y){return (x&1023)>(y&1023);});
  vector<u64> hard;{FILE*f=fopen((A.pre+".top").c_str(),"rb");CHECK(f);fseek(f,0,SEEK_END);u64 sz=ftell(f)/8;rewind(f);hard.resize(sz);CHECK(fread(hard.data(),8,sz,f)==sz);fclose(f);}
  if(getenv("CHUNK")){size_t q,o;CHECK(sscanf(getenv("CHUNK"),"%zu/%zu",&o,&q)==2);size_t j=0;for(size_t i=o;i<hard.size();i+=q)hard[j++]=hard[i];hard.resize(j);printf("chunk %zu of %zu\n",o,q);}
  int hardmin=getenv("HARDMIN")?atoi(getenv("HARDMIN")):target+1; vector<int> fullb=getenv("FULLBLANK")?ints(getenv("FULLBLANK")):vector<int>(); // empty cells for which every B state above 540 is listed
  auto dflt=[&](int e){return minB-1-(B.notable?(e/n+e%n)&1:0)-(find(fullb.begin(),fullb.end(),e)!=fullb.end()?2:0);}; // unlisted B states cost at most this
  int hardmax=getenv("HARDMAX")?atoi(getenv("HARDMAX")):1023; // leave out values above this (they get their own run)
  auto onlyb=getenv("ONLYBLANK")?ints(getenv("ONLYBLANK")):vector<int>();
  hard.erase(remove_if(hard.begin(),hard.end(),[&](u64 r){return int(r&1023)>hardmax||(onlyb.size()&&find(onlyb.begin(),onlyb.end(),A.cell[r>>10&63])==onlyb.end());}),hard.end());
  hard.erase(remove_if(hard.begin(),hard.end(),[&](u64 r){return int(r&1023)<hardmin;}),hard.end());
  if(getenv("SAMPLE")){size_t q=atoi(getenv("SAMPLE")),j=0;for(size_t i=0;i<hard.size();i+=q)hard[j++]=hard[i];hard.resize(j);printf("SAMPLED one in %zu\n",q);}
  fprintf(stderr,"hard A states %zu, listed B states from value %d, mirror %d\n",hard.size(),minB,sym);
  bool closed=sym;for(int x:TA)closed&=find(TA.begin(),TA.end(),mir(x))!=TA.end(); for(int i=0;i<n*n;i++)closed&=A.w[i]==A.w[mir(i)];
  double tstart=omp_get_wtime(); 
  #pragma omp parallel for schedule(dynamic,1)
  for(u64 h=0;h<hard.size();h++){ u64 r=hard[hard.size()-1-h];int v=r&1023;r>>=10; unsigned rng=h*2654435761u+7; Board X;memset(&X,-1,sizeof X);X.b=A.cell[r&63];r>>=6;for(int i=A.k-1;i>=0;i--){int p=A.cell[r%A.m];r/=A.m;X.pos[A.tiles[i]]=p;X.at[p]=A.tiles[i];}
    if(h%2000000==0)fprintf(stderr,"at %zu: listed %llu second look %llu left %llu\n",(size_t)h,(unsigned long long)n1,(unsigned long long)nf,(unsigned long long)left);
    Board S=X;
    if(closed){ bool skip=false; for(int i=0;i<A.k;i++){int p=S.pos[A.tiles[i]],q=mir(S.pos[mir(A.tiles[i])]); if(p!=q){skip=q<p;goto dec;}} skip=mir(S.b)<S.b; dec: if(skip)continue; }
    ha++; static thread_local vector<Walk> W; W.resize(K); int have=0;
    auto more=[&](){ Walk&w=W[have]; X=S; vector<int> seq; int pre=have<6?0:(have-6)%8+1;
      for(int s=0;s<pre;s++){int e=A.nbc[X.b];X.go(A.nb[X.b][((rng=rng*1664525u+1013904223u)>>16)%e]);seq.push_back(X.b);}
      int l=down(A,X,rng,&seq); CHECK(A.home(X.pos)); if(!pre)CHECK(l+A.w[X.b]==v); w.len=pre+l;w.end=X.b; CHECK((int)seq.size()==w.len);
      for(int i=0;i<n*n;i++)w.back[i]=i; int b=S.b;for(int q:seq){w.back[b]=w.back[q];b=q;} w.back[b]=S.b; for(int i=0;i<n*n;i++)w.fwd[w.back[i]]=i; have++; };
    auto listed=[&](const Walk&w)->size_t{ if(target-w.len<dflt(w.end)||!use[w.end])return ~0ull; auto&L=bad[w.end]; return partition_point(L.begin(),L.end(),[&](u64 y){return int(y&1023)>target-w.len;})-L.begin(); };
    int bj=0; size_t bestc=~0ull; for(int z=0;z<zmin||(bestc==~0ull&&z<K);z++){more();size_t q=listed(W[z]);if(q<bestc){bestc=q;bj=z;}if(!q)break;}
    if(getenv("SHOWENDS")){ vector<int> c(64,0); while(have<K)more(); for(int i=0;i<have;i++)if(W[i].len+A.w[W[i].end]==v)c[W[i].end]++; lock_guard<mutex>g(mu); printf("value %d empty %d tiles",v,S.b);for(int t:A.tiles)printf(" %d",S.pos[t]);printf(" ends:");for(int i=0;i<64;i++)if(c[i])printf(" %d(%d)",i,c[i]);puts("");continue; }
    if(bestc==~0ull)DIE("B list too short\n");
    const Walk BW=W[bj]; if(!bestc)continue; n1+=bestc; CHECK(ex.empty());
    // all listed states together, one byte per tile; each walk removes those it brings within the target
    static thread_local vector<u64> al; al.resize(bestc); for(size_t i=0;i<bestc;i++){u64 z=bad[BW.end][i]>>16,y=0;for(int j=B.k-1;j>=0;j--){y|=z%B.m<<8*j;z/=B.m;}al[i]=y;}
    auto filter=[&](const Walk&w){ int lim=target-w.len; if(lim<dflt(w.end)&&lim<topmin)return; if(lim<minB-1)return; u64 tb[8][64],mul=64; bool dfl=max(dflt(w.end),topmin-1)<=lim; const u64 e=B.id[w.end];
      for(int q=B.k-1;q>=0;q--){for(int d=0;d<B.m;d++){int c=B.id[w.fwd[BW.back[B.cell[d]]]];tb[q][d]=c<0?0:c*mul;}mul*=B.m;} // the cell of the empty square cannot occur
      const size_t N=al.size(); size_t o=0; const size_t BL=256; u64 ks[BL];
      for(size_t s0=0;s0<N;s0+=BL){ size_t m=min(BL,N-s0); for(size_t i=0;i<m;i++){u64 y=al[s0+i],k=e;for(int q=0;q<B.k;q++)k+=tb[q][y>>8*q&255];ks[i]=k;topB.pre(k);}
        for(size_t i=0;i<m;i++){int g=topB.get(ks[i]); if(!(g<0?dfl:g<=lim))al[o++]=al[s0+i];} }
      al.resize(o); };
    u64 z0=now();
    for(int from=0;from<K&&al.size();from+=32){ u64 z1=now(); size_t was=al.size(); while(have<min(K,from+32))more(); T1+=now()-z1; int ord[32],cnt=min(K-from,32); for(int j=0;j<cnt;j++)ord[j]=from+j; size_t lc[32]; for(int j=0;j<cnt;j++)lc[j]=listed(W[from+j]); stable_sort(ord,ord+cnt,[&](int x,int y){return lc[x-from]<lc[y-from];}); // walks that leave the fewest states first
      for(int j=0;j<cnt&&al.size();j++)if(ord[j]!=bj){nl+=al.size();filter(W[ord[j]]);} nw+=cnt; if((was-al.size())*100<(size_t)gain*was)break; }
    u64 z2=now();T2+=z2-z0; struct Tm{u64 a;~Tm(){T3+=now()-a;}} tm{z2};
    static thread_local vector<Board> YS,MS; 
    for(size_t a0=0;a0<al.size();a0+=4096){ YS.clear();MS.clear(); // small groups, to keep the memory small
    for(size_t ai=a0;ai<min(al.size(),a0+4096);ai++){ u64 y=al[ai]; unsigned char sp[8]; for(int j=0;j<B.k;j++)sp[j]=BW.back[B.cell[y>>8*j&255]];
      Board Y=S; for(int j=0;j<B.k;j++){int p=sp[j];CHECK(Y.at[p]<0&&p!=Y.b);Y.at[p]=B.tiles[j];Y.pos[B.tiles[j]]=p;}
      nf++; Board M=flip(Y);
      YS.push_back(Y);MS.push_back(M); }
    solvegroup(YS,MS,rng);
    }
    }
  printf("first-part walks %llu, lookups %llu\n",(unsigned long long)nw,(unsigned long long)nl); printf("thread seconds: filter %.0f of which making walks %.0f, solving %.0f\n",T2/1e6,T1/1e6,T3/1e6); printf("main loop %.0f s\n",omp_get_wtime()-tstart); if(bw)printf("cleared by beam search of width 20, 100, 1000, 10000: %llu %llu %llu %llu\n",(unsigned long long)bwin[0],(unsigned long long)bwin[1],(unsigned long long)bwin[2],(unsigned long long)bwin[3]); CHECK(fclose(lf)==0); printf("cleared by order (plain, mirrored; first is A then B), last = repeats:");for(int i=0;i<(int)chains.size()*2+2;i++)printf(" %llu",(unsigned long long)win[i]);printf(" | %llu\n",(unsigned long long)win[63]); printf("target %d: hard A states %zu (%llu after mirror), complete states carried back %llu, not cleared by other walks of the same order %llu, walks tried %llu, LEFT %llu\n",target,hard.size(),(unsigned long long)ha,(unsigned long long)n1,(unsigned long long)nf,(unsigned long long)tr,(unsigned long long)left);
}
