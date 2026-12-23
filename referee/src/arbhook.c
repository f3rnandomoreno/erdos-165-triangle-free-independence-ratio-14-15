/* Referee hooks for geng: OUTPROC arbout, SUMMARY arbsum, optional PRUNE arbprune (if ARB_PRUNE).
   Env AK = K (graphs with alpha > K are counted but not evaluated; with ARB_PRUNE they are pruned).
   Env ALLZS=1 : evaluate Z,S for every graph regardless of K (for Theorem 6 checks on small n). */
#define MAXN WORDSIZE
#include "gtools.h"
#include "core.h"
#include <stdlib.h>

static int K=-1, allzs=0;
static void initK(void){ if(K<0){ const char *e=getenv("AK"); K = e? atoi(e):99; const char *z=getenv("ALLZS"); allzs = z? atoi(z):0; } }

static void load(graph *g, int n){
  memset(A_adj,0,sizeof A_adj);
  for(int i=0;i<n;i++) for(int j=0;j<n;j++) if(ISELEMENT(GRAPHROW(g,i,1),j)) A_adj[i]|=1u<<j;
}

#ifdef ARB_PRUNE
int arbprune(graph *g, int n, int maxn){
  initK();
  if(n<=K) return 0;
  load(g,n);
  return alpha_rec((n==32)?0xffffffffu:((1u<<n)-1)) > K;
}
#endif

void arbout(FILE *f, graph *g, int n){
  initK();
  load(g,n);
  ST_total++;
  if(has_triangle(n)) { ST_tri++; }
  uint32_t U=(1u<<n)-1;
  int a=alpha_rec(U);
  if(a>K && !allzs){ ST_skipped++; ST[a].cnt++; return; }
  zsa_t r=zsa_rec(U);
  if(r.a!=a){ fprintf(stderr,"alpha mismatch!\n"); exit(3); }
  record(n,r);
}

void arbsum(nauty_counter nout, double cpu){
  /* Packaged version: the CPU time goes to stderr and the statistics to stdout, so that stdout is
     reproducible.  (In the referee's original run everything went to stderr; see ../out/.) */
  fprintf(stderr,"cpu=%.2f\n",cpu);
  fprintf(stdout,"geng nout=%llu K=%d\n",(unsigned long long)nout,K);
  print_stats(stdout);
  fflush(stdout);
}
