/* Referee: read graph6 lines from stdin, check triangle-free, compute alpha, Z, S, stats per alpha.
   Also checks Theorem 6 and the unreviewed inequality 289*mu < n + 208*alpha (counts violations). */
#include "core.h"
#include <stdlib.h>
static uint64_t viol289=0;
int main(int argc,char**argv){
  char line[256]; int n=0; uint64_t lines=0;
  while(fgets(line,sizeof line,stdin)){
    size_t L=strlen(line); while(L&&(line[L-1]=='\n'||line[L-1]=='\r')) line[--L]=0;
    if(!L||line[0]=='>') continue;
    if(g6_decode(line,&n)){fprintf(stderr,"bad g6\n");return 2;}
    lines++; ST_total++;
    if(has_triangle(n)) ST_tri++;
    zsa_t r=zsa_rec((1u<<n)-1);
    if(r.a!=alpha_rec((1u<<n)-1)){fprintf(stderr,"alpha mismatch\n");return 3;}
    /* 289 S/Z < n + 208 a  <=> 289 S < (n+208a) Z */
    if(!((unsigned __int128)289*r.S < (unsigned __int128)(n+208*r.a)*r.Z)) viol289++;
    record(n,r);
  }
  printf("lines=%llu n(last)=%d viol289=%llu\n",(unsigned long long)lines,n,(unsigned long long)viol289);
  print_stats(stdout);
  return 0;
}
