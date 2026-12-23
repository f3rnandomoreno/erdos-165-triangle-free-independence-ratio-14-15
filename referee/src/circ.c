/* Referee's circulant scan: all triangle-free circulants C_n(D), D = S u -S, S subset {1..n/2}, nonempty or empty.
   One representative per multiplier orbit (S -> uS, u unit mod n), lexicographically minimal bitmask.
   For each n: minimum of rho = alpha*Z/S exactly; prunes with Theorem 6 (rho >= 1 + alpha/n) against the
   best found so far for that n (dense sets first).  64-bit masks, n <= 63. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned __int128 u128;
static int n; static uint64_t adj[64];
static int pc(uint64_t x){return __builtin_popcountll(x);}

static int best_a;
static void mis(uint64_t U, int cur){
  if(!U){ if(cur>best_a) best_a=cur; return; }
  if(cur+pc(U)<=best_a) return;
  int bv=-1,bd=-1; uint64_t W=U;
  while(W){int v=__builtin_ctzll(W); W&=W-1; int d=pc(adj[v]&U); if(d>bd){bd=d;bv=v;}}
  if(bd==0){ if(cur+pc(U)>best_a) best_a=cur+pc(U); return; }
  /* include bv or exclude bv */
  mis(U&~(1ull<<bv)&~adj[bv],cur+1);
  mis(U&~(1ull<<bv),cur);
}
static int alpha_vt(void){ /* vertex-transitive: some max independent set contains 0 */
  best_a=0; uint64_t all = (n==64)?~0ull:((1ull<<n)-1);
  mis(all&~1ull&~adj[0],1); return best_a;
}
typedef struct{uint64_t Z,S;}zs;
static zs zsrec(uint64_t U){
  zs r; int bv=-1,bd=-1; uint64_t W=U;
  while(W){int v=__builtin_ctzll(W); W&=W-1; int d=pc(adj[v]&U); if(d>bd){bd=d;bv=v;}}
  if(bd<=0){int k=pc(U); r.Z=1ull<<k; r.S=k?((uint64_t)k<<(k-1)):0; return r;}
  zs a=zsrec(U&~(1ull<<bv)), b=zsrec(U&~(1ull<<bv)&~adj[bv]);
  r.Z=a.Z+b.Z; r.S=a.S+b.S+b.Z; return r;
}
static int gcdi(int a,int b){while(b){int t=a%b;a=b;b=t;}return a;}
static uint64_t gcd64(uint64_t a,uint64_t b){while(b){uint64_t t=a%b;a=b;b=t;}return a;}

int main(int argc,char**argv){
  int n0=atoi(argv[1]), n1=atoi(argv[2]);
  u128 gnum=0,gden=0; int gn=0; uint64_t gS=0;
  for(n=n0;n<=n1;n++){
    int h=n/2; int units[64],nu=0; for(int u=1;u<n;u++) if(gcdi(u,n)==1) units[nu++]=u;
    uint64_t bnum=0,bden=0,bS=0; int ba=0; uint64_t bZ=0,bSS=0; long cnt=0,evald=0,ties=0;
    /* enumerate S as bitmask over {1..h}, bit (s-1) */
    uint64_t lim=1ull<<h;
    /* order: by decreasing popcount for better pruning */
    for(int deg=h; deg>=0; deg--){
     for(uint64_t m=0;m<lim;m++){
      if(pc(m)!=deg) continue;
      /* D as set of residues */
      uint64_t D=0; for(int s=1;s<=h;s++) if(m>>(s-1)&1){ D|=1ull<<s; D|=1ull<<((n-s)%n); }
      /* triangle-free: no x,y in D with x+y in D */
      int tri=0;
      for(int x=1;x<n&&!tri;x++) if(D>>x&1) for(int y=x;y<n;y++) if(D>>y&1){ if(D>>((x+y)%n)&1){tri=1;break;} }
      if(tri) continue;
      /* canonical under units */
      int canon=1;
      for(int k=0;k<nu&&canon;k++){ int u=units[k]; uint64_t m2=0;
        for(int s=1;s<=h;s++) if(m>>(s-1)&1){ int t=(u*s)%n; if(t>h) t=n-t; m2|=1ull<<(t-1);} if(m2<m) canon=0; }
      if(!canon) continue;
      cnt++;
      for(int i=0;i<n;i++){ uint64_t r=0; for(int x=1;x<n;x++) if(D>>x&1) r|=1ull<<((i+x)%n); adj[i]=r; }
      int a = (D==0)? n : alpha_vt();
      if(D==0) a=n;
      /* Theorem 6 prune: rho >= (n+a)/n ; skip if (n+a)/n > bnum/bden */
      if(bden && (u128)(n+a)*bden > (u128)bnum*n) continue;
      evald++;
      uint64_t all=(1ull<<n)-1; zs r = zsrec(all);
      uint64_t num=(uint64_t)a*r.Z, den=r.S;
      if(!bden || (u128)num*bden < (u128)bnum*den){ bnum=num;bden=den;bS=m;ba=a;bZ=r.Z;bSS=r.S;ties=1;}
      else if((u128)num*bden == (u128)bnum*den) ties++;
     }
    }
    uint64_t g=gcd64(bnum,bden);
    printf("n=%d sets=%ld evaluated=%ld min_rho=%llu/%llu=%.6f alpha=%d Z=%llu S=%llu ties=%ld conn={",n,cnt,evald,
      (unsigned long long)(bnum/g),(unsigned long long)(bden/g),(double)bnum/bden,ba,(unsigned long long)bZ,(unsigned long long)bSS,ties);
    int first=1; for(int s=1;s<=h;s++) if(bS>>(s-1)&1){printf(first?"%d":",%d",s);first=0;} printf("}\n"); fflush(stdout);
    if(!gden || (u128)bnum/g*gden > 0){ if(!gden || (u128)(bnum/g)*gden < gnum*(u128)(bden/g)){gnum=bnum/g;gden=bden/g;gn=n;gS=bS;} }
  }
  printf("GLOBAL min %llu/%llu at n=%d\n",(unsigned long long)gnum,(unsigned long long)gden,gn);
  return 0;
}
