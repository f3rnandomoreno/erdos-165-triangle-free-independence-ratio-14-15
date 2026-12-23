/* Referee's own evaluator core (written independently of the candidate's code).
   Vertices 0..n-1, adjacency as uint32 masks adj[i] with bit j set iff ij is an edge.
   Computes alpha, Z = P(1), S = P'(1) exactly (64-bit). */
#ifndef ARB_CORE_H
#define ARB_CORE_H
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct { uint64_t Z, S; int a; } zsa_t;

static int A_adjn; static uint32_t A_adj[32];

static int pc(uint32_t x){ return __builtin_popcount(x); }

/* alpha restricted to U, simple branch on max-degree vertex */
static int alpha_rec(uint32_t U){
  if(!U) return 0;
  int best=-1, bd=-1; uint32_t W=U;
  while(W){ int v=__builtin_ctz(W); W&=W-1; int d=pc(A_adj[v]&U); if(d>bd){bd=d;best=v;} }
  if(bd==0) return pc(U);
  if(bd==1){ /* every component is K1 or K2: alpha = |U| - #edges */
    int e=0; W=U; while(W){int v=__builtin_ctz(W); W&=W-1; e+=pc(A_adj[v]&U);} return pc(U)-e/2; }
  int v=best;
  int a1=alpha_rec(U & ~(1u<<v));
  int a2=1+alpha_rec(U & ~(1u<<v) & ~A_adj[v]);
  return a1>a2?a1:a2;
}

static zsa_t zsa_rec(uint32_t U){
  zsa_t r;
  int best=-1, bd=-1; uint32_t W=U;
  while(W){ int v=__builtin_ctz(W); W&=W-1; int d=pc(A_adj[v]&U); if(d>bd){bd=d;best=v;} }
  if(bd<=0){ int k=pc(U); r.Z=(uint64_t)1<<k; r.S= k? (uint64_t)k<<(k-1) : 0; r.a=k; return r; }
  int v=best;
  zsa_t r1=zsa_rec(U & ~(1u<<v));
  zsa_t r2=zsa_rec(U & ~(1u<<v) & ~A_adj[v]);
  r.Z=r1.Z+r2.Z; r.S=r1.S+r2.S+r2.Z; r.a = r1.a > r2.a+1 ? r1.a : r2.a+1;
  return r;
}

static int has_triangle(int n){
  for(int i=0;i<n;i++){ uint32_t W=A_adj[i] & ~((2u<<i)-1); while(W){int j=__builtin_ctz(W); W&=W-1; if(A_adj[i]&A_adj[j]) return 1;} }
  return 0;
}

static int g6_decode(const char *s, int *np){
  int n=s[0]-63; if(n<0||n>31) return -1; *np=n; memset(A_adj,0,sizeof A_adj);
  int k=0; const char *p=s+1; int bits=0, cur=0;
  for(int j=1;j<n;j++) for(int i=0;i<j;i++){
    if(bits==0){ cur=*p++ - 63; if(cur<0||cur>63) return -1; bits=6; }
    bits--; if((cur>>bits)&1){ A_adj[i]|=1u<<j; A_adj[j]|=1u<<i; }
    k++;
  }
  A_adjn=n; return 0;
}

static void g6_encode(int n, char *out){
  int p=0; out[p++]=(char)(n+63); int bits=0, cur=0;
  for(int j=1;j<n;j++) for(int i=0;i<j;i++){
    cur=(cur<<1) | ((A_adj[i]>>j)&1); bits++;
    if(bits==6){ out[p++]=(char)(cur+63); bits=0; cur=0; }
  }
  if(bits){ cur<<= (6-bits); out[p++]=(char)(cur+63); }
  out[p]=0;
}

static uint64_t gcd64(uint64_t a, uint64_t b){ while(b){uint64_t t=a%b;a=b;b=t;} return a; }

/* statistics per alpha */
#define MAXA 32
#define MAXW 8
typedef struct { uint64_t cnt; uint64_t num, den; uint64_t ties; char w[MAXW][40]; } stat_t;
static stat_t ST[MAXA];
static uint64_t ST_total=0, ST_skipped=0, ST_tri=0, ST_thm6viol=0;

/* rho = a*Z/S ; record */
static void record(int n, zsa_t r){
  stat_t *t=&ST[r.a];
  uint64_t num=(uint64_t)r.a*r.Z, den=r.S;
  t->cnt++;
  /* Theorem 6 check: a*Z/S >= 1 + a/n  <=>  a*Z*n >= S*(n+a) */
  if((unsigned __int128)num*n < (unsigned __int128)den*(n+r.a)) ST_thm6viol++;
  if(t->den==0 || (unsigned __int128)num*t->den < (unsigned __int128)t->num*den){
    t->num=num; t->den=den; t->ties=1; g6_encode(n,t->w[0]);
  } else if((unsigned __int128)num*t->den == (unsigned __int128)t->num*den){
    if(t->ties<MAXW) g6_encode(n,t->w[t->ties]);
    t->ties++;
  }
}

static void print_stats(FILE *f){
  fprintf(f,"total_seen=%llu skipped(alpha>K)=%llu triangle_found=%llu thm6_violations=%llu\n",
    (unsigned long long)ST_total,(unsigned long long)ST_skipped,(unsigned long long)ST_tri,(unsigned long long)ST_thm6viol);
  int bi=-1;
  for(int a=0;a<MAXA;a++){ stat_t *t=&ST[a]; if(!t->cnt) continue;
    if(t->den==0){ fprintf(f,"alpha=%d classes=%llu (not evaluated)\n",a,(unsigned long long)t->cnt); continue; }
    uint64_t g=gcd64(t->num,t->den);
    fprintf(f,"alpha=%d classes=%llu min_rho=%llu/%llu (%.9f) ties=%llu",a,(unsigned long long)t->cnt,
      (unsigned long long)(t->num/g),(unsigned long long)(t->den/g),(double)t->num/t->den,(unsigned long long)t->ties);
    for(unsigned k=0;k<t->ties && k<MAXW;k++) fprintf(f," %s",t->w[k]);
    fprintf(f,"\n");
    if(bi<0 || (unsigned __int128)t->num*ST[bi].den < (unsigned __int128)ST[bi].num*t->den) bi=a;
  }
  if(bi>=0){ uint64_t g=gcd64(ST[bi].num,ST[bi].den);
    fprintf(f,"OVERALL min_rho=%llu/%llu at alpha=%d\n",(unsigned long long)(ST[bi].num/g),(unsigned long long)(ST[bi].den/g),bi); }
}
#endif
