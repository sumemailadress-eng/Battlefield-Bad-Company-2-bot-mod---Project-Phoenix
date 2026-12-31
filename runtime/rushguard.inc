#include "rushdata.inc"
#include <time.h>
static const struct Layout *areaLayout;
static int sector,restricted;
static unsigned stageEpoch, observedLevel;
static const struct Layout *lookup_layout(const char *name) {
 for(unsigned i=0;i<sizeof layouts/sizeof layouts[0];i++)
   if(!strcmp(name,layouts[i].name))return layouts+i;
 return NULL;
}
int rn_sector_at(const float *p,int *letter){
 const struct Layout *l=lookup_layout(g_world.levelName);if(!l)return 0;
 for(int k=l->f;k<l->F;k++){
    const struct Marker *m=markers+k;
    if(hypotf(p[0]-m->x,p[2]-m->z)<4 && fabsf(p[1]-m->y)<5){
      if(letter)*letter=m->sub;return m->stage;
    }
 }
 return 0;
}
static int current_sector(void){
 int s=0;
 for(int i=0;i<g_world.cpCount;i++){
    int k=g_world.cps[i].isObj?rn_sector_at(g_world.cps[i].pos,NULL):0;
    if(!k||(s&&k!=s))return 0;s=k;
 }
 return s;
}
unsigned rn_epoch(void){return stageEpoch;}
int rn_restricted(void){return restricted;}
static int within(int team,float x,float z){
 if(!restricted)return 1;
 if(!areaLayout||!sector||team<1||team>2)return 0;
 for(int i=areaLayout->z;i<areaLayout->Z;i++){
    const struct Zone *g=zones+i;
    if(g->stage!=sector||(g->team&&g->team!=team))continue;
    int yes=0;const struct Vertex *p=vertices+g->first;
    for(int j=0,k=g->n-1;j<g->n;k=j++)
        if((p[j].z>z)!=(p[k].z>z)&&x<p[j].x+(p[k].x-p[j].x)*(z-p[j].z)/(p[k].z-p[j].z))yes^=1;
    if(yes)return 1;
 }
 return 0;
}
/* Split at every polygon crossing. A chord across a concave boundary is not a legal shortcut. */
int rn_leg(int team,const float *a,const float *b){
 if(!restricted)return 1;
 if(!within(team,a[0],a[2])||!within(team,b[0],b[2]))return 0;
 float dx=b[0]-a[0],dz=b[2]-a[2],cuts[128]={0,1};int n=2;
 for(int i=areaLayout->z;i<areaLayout->Z;i++){
    const struct Zone *g=zones+i;if(g->stage!=sector||(g->team&&team!=g->team))continue;
    const struct Vertex *p=vertices+g->first;
    for(int j=0,k=g->n-1;j<g->n;k=j++){
        float ex=p[j].x-p[k].x,ez=p[j].z-p[k].z,D=dx*ez-dz*ex;
        if(fabsf(D)<1e-7f)continue;
        float x=p[k].x-a[0],z=p[k].z-a[2],t=(x*ez-z*ex)/D,u=(x*dz-z*dx)/D;
        if(t<=0||t>=1||u<0||u>1)continue;
        if(n>=128)return 0;int h=n++;while(h&&cuts[h-1]>t){cuts[h]=cuts[h-1];h--;}cuts[h]=t;
    }
 }
 for(int i=1;i<n;i++){
    float t=(cuts[i]+cuts[i-1])*.5f;
    if(!within(team,a[0]+t*dx,a[2]+t*dz))return 0;
 }
 return 1;
}
int rn_prefix(int team,const float *from,const float *pts,int n){
 if(!restricted)return n;
 for(int i=0;i<n;i++){const float *p=pts+i*3;if(!rn_leg(team,from,p))return i;from=p;}
 return n;
}
static void stage_filter(void){
 if(!restricted)return;
 if(!areaLayout||!sector){g_vn=0;return;}
 int w=0;
 for(int i=0;i<g_vn;i++){
    unsigned hash=2166136261u;
    for(int k=0;k<g_v[i].n;k++)for(int j=0;j<3;j++)
      hash=(hash^(unsigned)(int)roundf(g_v[i].pts[k][j]*10))*16777619u;
    int s=0;
    for(int k=areaLayout->r;k<areaLayout->R;k++)if(signatures[k].hash==hash){s=signatures[k].stage;break;}
    if(s&&s!=sector)continue;
    if(w!=i)g_v[w]=g_v[i];w++;
 }
 g_vn=w;
}
typedef struct {float p[3];int s,team,hits;long long last;} Trouble;
static Trouble trouble[96];static int troubleN;
static void read_trouble(void){
 char path[1200];troubleN=0;if(!file_path(".roadmemory",path,sizeof path))return;
 FILE *f=fopen(path,"r");if(!f)return;
 Trouble t;while(troubleN<96&&fscanf(f,"%d%d%f%f%f%d%lld",&t.s,&t.team,&t.p[0],&t.p[1],&t.p[2],&t.hits,&t.last)==7)
   if(t.hits>0&&t.hits<=8&&time(NULL)-t.last<604800)trouble[troubleN++]=t;
 fclose(f);
}
void rn_stall(int team,const float *p){
 if(!g_key[0]||!within(team,p[0],p[2]))return;
 long long now=time(NULL);int k=0,old=0;
 for(;k<troubleN;k++){
    Trouble *t=trouble+k;if(t->last<trouble[old].last)old=k;
    if(t->s==sector&&t->team==team&&d2(p,t->p)<9&&fabsf(p[1]-t->p[1])<3)break;
 }
 if(k==troubleN){
    if(k==96)k=old;else troubleN++;
    Trouble *t=trouble+k;memcpy(t->p,p,12);t->s=sector;t->team=team;t->hits=0;t->last=0;
 }
 Trouble *t=trouble+k;if(now-t->last<15)return;
 if(t->hits<8)t->hits++;t->last=now;
 rt_log("route feedback: stage %d team %d at %.1f %.1f %.1f failures %d",sector,team,p[0],p[1],p[2],t->hits);
 char path[1200];if(!file_path(".roadmemory",path,sizeof path))return;
 FILE *f=fopen(path,"w");if(!f)return;
 for(int i=0;i<troubleN;i++){t=trouble+i;fprintf(f,"%d %d %.2f %.2f %.2f %d %lld\n",t->s,t->team,t->p[0],t->p[1],t->p[2],t->hits,t->last);}
 fclose(f);
}
static float avoidance(int team,const float *p){
 float extra=0;for(int i=0;i<troubleN;i++){
    Trouble *t=trouble+i;
    if(t->hits<2||team!=t->team||t->s!=sector||fabsf(t->p[1]-p[1])>=3)continue;
    float dist=d2(t->p,p);
    if(dist<14)extra+=t->hits*(14-dist)*.25f;
 }
 return extra;
}
