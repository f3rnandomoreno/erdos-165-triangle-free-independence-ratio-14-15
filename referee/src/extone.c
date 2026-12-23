/* Referee: read graph6 parents (n<=20) from stdin; for every independent set N of each parent H
   (including empty), evaluate G = H + v with N(v)=N (no isomorph rejection). Records min rho per alpha(G). */
#include "core.h"
#include <stdlib.h>
static uint64_t Zt[1<<20], St[1<<20]; static uint8_t At[1<<20], It[1<<20];
int main(void){
  char line[256]; int n; uint64_t parents=0, ext=0;
  while(fgets(line,sizeof line,stdin)){
    size_t L=strlen(line); while(L&&(line[L-1]=='\n'||line[L-1]=='\r')) line[--L]=0;
    if(!L) continue; if(g6_decode(line,&n)) return 2; parents++;
    if(has_triangle(n)){ fprintf(stderr,"parent has triangle\n"); return 3; }
    uint32_t all=(1u<<n)-1;
    Zt[0]=1; St[0]=0; At[0]=0; It[0]=1;
    for(uint32_t U=1;U<=all;U++){ int v=__builtin_ctz(U); uint32_t U1=U&(U-1), U2=U1&~A_adj[v];
      Zt[U]=Zt[U1]+Zt[U2]; St[U]=St[U1]+St[U2]+Zt[U2]; At[U]= At[U1]>1+At[U2]?At[U1]:1+At[U2];
      It[U]= It[U1] && !(A_adj[v]&U1); }
    uint32_t save[32]; memcpy(save,A_adj,sizeof save);
    for(uint32_t N=0;N<=all;N++){ if(!It[N]) continue; ext++;
      uint32_t R=all&~N; zsa_t r; r.Z=Zt[all]+Zt[R]; r.S=St[all]+St[R]+Zt[R]; r.a= At[all]>1+At[R]?At[all]:1+At[R];
      /* build child adjacency only to encode witnesses when needed: record() encodes from A_adj */
      memcpy(A_adj,save,sizeof save); A_adj[n]=N; for(int u=0;u<n;u++) if(N>>u&1) A_adj[u]|=1u<<n;
      record(n+1,r);
    }
    memcpy(A_adj,save,sizeof save);
  }
  printf("parents=%llu extensions=%llu\n",(unsigned long long)parents,(unsigned long long)ext);
  print_stats(stdout); return 0;
}
