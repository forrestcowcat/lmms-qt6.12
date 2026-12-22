/* Qt port 1.3.0.05, requested by Forrest Cowcat: test tool, not part of LMMS. Loads one LADSPA module from two builds
   (old, new), runs every plugin in it with the same input (default controls, then two sets of random ones) and
   compares every output value bit for bit. Build: gcc -O1 -D_DEFAULT_SOURCE -I include ladspa_compare.c -ldl -lm */
/* loads a LADSPA module twice (old, new) and compares every plugin's outputs bit for bit */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "ladspa.h"
#define N 256
#define BLOCKS 200
static unsigned long seed;
static float rnd(void){ seed = seed*1103515245u+12345u; return ((seed>>8)&0xffff)/32768.0f-1.0f; }
static LADSPA_Data defval(const LADSPA_PortRangeHint *h, int mode){
  LADSPA_PortRangeHintDescriptor d=h->HintDescriptor; float lo=h->LowerBound, hi=h->UpperBound;
  int bl=LADSPA_IS_HINT_BOUNDED_BELOW(d), bh=LADSPA_IS_HINT_BOUNDED_ABOVE(d);
  if (mode>0 && bl && bh){ float t=(float)((seed=seed*69069u+1)>>16&0xffff)/65535.0f; float v=lo+(hi-lo)*t; if(LADSPA_IS_HINT_INTEGER(d)||LADSPA_IS_HINT_TOGGLED(d)) v=floorf(v+0.5f); return v; }
  if (LADSPA_IS_HINT_DEFAULT_0(d)) return 0; if (LADSPA_IS_HINT_DEFAULT_1(d)) return 1;
  if (LADSPA_IS_HINT_DEFAULT_100(d)) return 100; if (LADSPA_IS_HINT_DEFAULT_440(d)) return 440;
  if (LADSPA_IS_HINT_DEFAULT_MINIMUM(d)) return lo; if (LADSPA_IS_HINT_DEFAULT_MAXIMUM(d)) return hi;
  if (LADSPA_IS_HINT_DEFAULT_LOW(d)) return LADSPA_IS_HINT_LOGARITHMIC(d)&&lo>0? expf(logf(lo)*0.75f+logf(hi)*0.25f): lo*0.75f+hi*0.25f;
  if (LADSPA_IS_HINT_DEFAULT_MIDDLE(d)) return LADSPA_IS_HINT_LOGARITHMIC(d)&&lo>0? expf(logf(lo)*0.5f+logf(hi)*0.5f): lo*0.5f+hi*0.5f;
  if (LADSPA_IS_HINT_DEFAULT_HIGH(d)) return LADSPA_IS_HINT_LOGARITHMIC(d)&&lo>0? expf(logf(lo)*0.25f+logf(hi)*0.75f): lo*0.25f+hi*0.75f;
  if (bl&&bh) return (lo+hi)/2; if (bl) return lo; if (bh) return hi; return 0;
}
/* runs plugin; returns a malloc'd buffer with all output port data of all blocks */
static float *runit(const LADSPA_Descriptor *D, int mode, size_t *len){
  unsigned long np=D->PortCount; LADSPA_Handle h=D->instantiate(D,44100); if(!h){*len=0;return NULL;}
  float **bufs=calloc(np,sizeof(float*)); size_t outs=0;
  seed=12345+mode*777; srand(1); srandom(1);
  for(unsigned long p=0;p<np;p++){ bufs[p]=calloc(N,sizeof(float)); D->connect_port(h,p,bufs[p]);
    if(LADSPA_IS_PORT_CONTROL(D->PortDescriptors[p])&&LADSPA_IS_PORT_INPUT(D->PortDescriptors[p])) bufs[p][0]=defval(&D->PortRangeHints[p],mode);
    if(LADSPA_IS_PORT_OUTPUT(D->PortDescriptors[p])) outs+= LADSPA_IS_PORT_AUDIO(D->PortDescriptors[p])?N:1; }
  if(D->activate) D->activate(h);
  float *res=malloc(sizeof(float)*outs*BLOCKS+1); size_t k=0; double ph=0;
  for(int b=0;b<BLOCKS;b++){
    for(unsigned long p=0;p<np;p++) if(LADSPA_IS_PORT_AUDIO(D->PortDescriptors[p])&&LADSPA_IS_PORT_INPUT(D->PortDescriptors[p]))
      for(int i=0;i<N;i++){ ph+=0.031; bufs[p][i]=0.5f*sinf((float)ph)+0.3f*rnd()+(b>100?0.0f:0.4f*sinf((float)ph*0.013f)); }
    D->run(h,N);
    for(unsigned long p=0;p<np;p++) if(LADSPA_IS_PORT_OUTPUT(D->PortDescriptors[p])){
      size_t n=LADSPA_IS_PORT_AUDIO(D->PortDescriptors[p])?N:1; memcpy(res+k,bufs[p],n*sizeof(float)); k+=n; }
  }
  if(D->deactivate) D->deactivate(h); D->cleanup(h);
  for(unsigned long p=0;p<np;p++) free(bufs[p]); free(bufs); *len=k; return res;
}
int main(int argc,char**argv){
  int bad=0,tot=0;
  void *a=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL), *b=dlopen(argv[2],RTLD_NOW|RTLD_LOCAL);
  if(!a||!b){printf("dlopen fail %s\n",dlerror());return 2;}
  LADSPA_Descriptor_Function fa=(LADSPA_Descriptor_Function)dlsym(a,"ladspa_descriptor"), fb=(LADSPA_Descriptor_Function)dlsym(b,"ladspa_descriptor");
  for(unsigned long i=0;;i++){ const LADSPA_Descriptor *A=fa(i),*B=fb(i); if(!A||!B){ if(A||B) printf("descriptor count differs\n"); break; }
    if(strcmp(A->Label,B->Label)||strcmp(A->Name,B->Name)||A->PortCount!=B->PortCount){printf("descriptor %lu differs\n",i);bad++;continue;}
    for(unsigned long p=0;p<A->PortCount;p++){ const LADSPA_PortRangeHint *x=&A->PortRangeHints[p],*y=&B->PortRangeHints[p];
      if(x->HintDescriptor!=y->HintDescriptor||memcmp(&x->LowerBound,&y->LowerBound,4)||memcmp(&x->UpperBound,&y->UpperBound,4)||strcmp(A->PortNames[p],B->PortNames[p])) {printf("  %s: port %lu hints/name differ\n",A->Label,p);bad++;} }
    for(int mode=0;mode<3;mode++){ size_t la,lb; float *ra=runit(A,mode,&la),*rb=runit(B,mode,&lb); tot++;
      if(la!=lb||memcmp(ra,rb,la*sizeof(float))){ size_t nd=0; for(size_t j=0;j<la&&j<lb;j++) if(memcmp(ra+j,rb+j,4)) nd++; {double mx=0,mr=0; for(size_t j=0;j<la;j++){double d=fabs((double)ra[j]-rb[j]); if(d>mx)mx=d; double r=d/(fabs(ra[j])+1e-9); if(r>mr)mr=r;} printf("  %s mode %d: %zu of %zu values differ, max abs %g, max rel %g\n",A->Label,mode,nd,la,mx,mr);} bad++; }
      free(ra); free(rb); }
  }
  printf("%s: %d runs, %d differences\n",argv[2],tot,bad); return bad!=0;
}
