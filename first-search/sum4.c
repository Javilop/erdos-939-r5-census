// find a<b<c<d all in list (5-full), a+b+c=d, gcd(a,b,c)=1, d<=B. Heap-merge of sorted pair sums and sorted differences.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
typedef long long ll;
typedef struct {ll v; int i,j;} E;
static ll *A; static int n;
static void push(E*h,int*sz,E e){int k=(*sz)++;h[k]=e;while(k>0){int p=(k-1)/2;if(h[p].v<=h[k].v)break;E t=h[p];h[p]=h[k];h[k]=t;k=p;}}
static E pop(E*h,int*sz){E r=h[0];h[0]=h[--(*sz)];int k=0;for(;;){int l=2*k+1,rr=l+1,m=k;if(l<*sz&&h[l].v<h[m].v)m=l;if(rr<*sz&&h[rr].v<h[m].v)m=rr;if(m==k)break;E t=h[m];h[m]=h[k];h[k]=t;k=m;}return r;}
static ll g(ll a,ll b){while(b){ll t=a%b;a=b;b=t;}return a;}
int main(int argc,char**argv){
  FILE*f=fopen(argv[1],"r"); ll B=atoll(argv[2]); A=malloc(sizeof(ll)*200000); n=0; while(fscanf(f,"%lld",&A[n])==1){if(A[n]<=B)n++;} fclose(f);
  E*hs=malloc(sizeof(E)*n),*hd=malloc(sizeof(E)*n); int ss=0,sd=0;
  for(int i=0;i+1<n;i++){ if(A[i]+A[i+1]<=B) push(hs,&ss,(E){A[i]+A[i+1],i,i+1}); push(hd,&sd,(E){A[i+1]-A[i],i,i+1}); }
  // buffers for groups
  int cap=1<<16; E*gs=malloc(sizeof(E)*cap),*gd=malloc(sizeof(E)*cap); long long found=0, matches=0;
  while(ss>0&&sd>0){
    ll vs=hs[0].v, vd=hd[0].v;
    if(vs<vd){E e=pop(hs,&ss); if(e.j+1<n && A[e.i]+A[e.j+1]<=B) push(hs,&ss,(E){A[e.i]+A[e.j+1],e.i,e.j+1}); continue;}
    if(vd<vs){E e=pop(hd,&sd); if(e.j+1<n && A[e.j+1]<=B) push(hd,&sd,(E){A[e.j+1]-A[e.i],e.i,e.j+1}); continue;}
    ll t=vs; int ns=0,nd=0;
    while(ss>0&&hs[0].v==t){E e=pop(hs,&ss); if(ns<cap)gs[ns++]=e; if(e.j+1<n && A[e.i]+A[e.j+1]<=B) push(hs,&ss,(E){A[e.i]+A[e.j+1],e.i,e.j+1});}
    while(sd>0&&hd[0].v==t){E e=pop(hd,&sd); if(nd<cap)gd[nd++]=e; if(e.j+1<n && A[e.j+1]<=B) push(hd,&sd,(E){A[e.j+1]-A[e.i],e.i,e.j+1});}
    for(int x=0;x<ns;x++)for(int y=0;y<nd;y++){
      ll a=A[gs[x].i],b=A[gs[x].j],c=A[gd[y].i],d=A[gd[y].j];
      matches++;
      if(!(b<c))continue;
      if(g(g(a,b),c)!=1)continue;
      found++; printf("%lld + %lld + %lld = %lld\n",a,b,c,d); fflush(stdout);
    }
  }
  fprintf(stderr,"n=%d matches=%lld primitive=%lld\n",n,matches,found);
}
