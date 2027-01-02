/* Shared by the squad population. Keep distinct weapon and range bins.
   Matched kills per firing window are a proxy, not per-bullet hits. */
#define MARK_MAX 512
typedef struct {
    char key[96];int band;
    unsigned n[5],wins[5],add[5],credit[5];
} Mark;
static Mark marks[MARK_MAX];
static int markCount,markInit,markDirty;
static double markNext;
static char markFile[1200];
static int mark_band(float d){return d<35?0:d<85?1:d<150?2:d<230?3:4;}
static int mark_find(const char *key,int band){
    if(!key[0] || band<0 || band>4)return -1;
    for(int i=0;i<markCount;i++)if(marks[i].band==band && !strcmp(key,marks[i].key))return i;
    if(markCount==MARK_MAX)return -1;
    Mark *m=&marks[markCount];snprintf(m->key,sizeof m->key,"%s",key);m->band=band;
    return markCount++;
}
static void mark_load(void){
    if(markInit)return;
    markInit=1;rt_nav_cache_path("weapon-practice",markFile,sizeof markFile);
    char *dot=strrchr(markFile,'.');if(!dot){markFile[0]=0;return;}
    strcpy(dot,".txt");
    FILE *fp=fopen(markFile,"r");if(!fp)return;
    char line[180],key[96];int band,k;unsigned n,w;
    while(fgets(line,sizeof line,fp)){
        if(sscanf(line,"%95s%d%d%u%u",key,&band,&k,&n,&w)!=5 || k<0 || k>=5 || n>100000 || w>100000)continue;
        int i=mark_find(key,band);if(i<0)continue;
        Mark *m=&marks[i];if(m->n[k]>10000000 || m->wins[k]+w>m->n[k]+n)continue;
        m->n[k]+=n;m->wins[k]+=w;
    }
    fclose(fp);rt_log("practice: loaded %d weapon/range profiles",markCount);
}
static void mark_save(double now,int force){
    if(!markDirty || (!force && now<markNext))return;
    markNext=now+25;
    FILE *fp=fopen(markFile,"a");if(!fp)return;
    for(int i=0;i<markCount;i++)for(int k=0;k<5;k++){
        Mark *m=&marks[i];
        if(m->add[k]||m->credit[k])fprintf(fp,"%s %d %d %u %u\n",m->key,m->band,k,m->add[k],m->credit[k]);
    }
    if(fclose(fp))return;
    for(int i=0;i<markCount;i++){memset(marks[i].add,0,sizeof marks[i].add);memset(marks[i].credit,0,sizeof marks[i].credit);}
    markDirty=0;
}
static int mark_pick(const Mark *m,float roll){
    /* Compare each variant with the default. Continue occasional trials. */
    if(!m || m->n[0]<12)return 0;
    int best=0,probe=1;
    float base=(m->wins[0]+1.f)/(m->n[0]+10.f),score=base+.015f;
    for(int k=1;k<5;k++){
        if(m->n[k]<m->n[probe])probe=k;
        float rate=(m->wins[k]+base*20)/(m->n[k]+20);
        if(m->n[k]>=16 && m->wins[k]>=3 && rate>score){best=k;score=rate;}
    }
    if(roll<.1f)return 0;
    if(roll<(m->n[probe]<16?.48f:.20f))return probe;
    return best;
}
static int scoped_weapon(const char *key){
    if(strstr(key,"_sni_"))return 1;
    if(strstr(key,"M249") || strstr(key,"M240"))return 0;
    static const char *names[]={"M24","M95","GOL","SV98","SV_98","SVD","VSS","QBU","M21","M40","M82","SVU","M_95"};
    for(unsigned i=0;i<sizeof names/sizeof *names;i++)if(strstr(key,names[i]))return 1;
    return 0;
}
static void firearm_aim(Bot *b,const float *eye,float *pt,float d,double now,uint32_t target){
    int slot=b->combatSlot==1;
    int scoped=!slot && b->scoped;
    int idx=mark_find(b->gunKey[slot],mark_band(d));
    if(idx!=b->aimProfile || b->aimEnemy!=target || now>=b->aimUntil){
        b->aimProfile=idx;b->aimEnemy=target;b->aimUntil=now+2.0;
        b->aimVariant=idx>=0?mark_pick(&marks[idx],rt_randf()):0;
    }
    /* Speeds are estimates. Vary flight time and vertical compensation independently. */
    float velocity=slot?350.f:scoped?600.f:550.f;
    int k=b->aimVariant;
    float lead=k==1?.82f:k==2?1.18f:1.f,drop=k==3?.78f:k==4?1.22f:1.f;
    float v[3]={b->svVel[0],0,b->svVel[2]};
    if(!(v[0]*v[0]+v[2]*v[2]<144.f))v[0]=v[2]=0;
    float flight=intercept_time(eye,pt,v,velocity);
    pt[0]+=v[0]*(flight*lead+.05f);pt[2]+=v[2]*(flight*lead+.05f);
    pt[1]+=4.905f*flight*flight*drop;
}
static void mark_fire(Bot *b,int group,float d,uint32_t target){
    b->practiceCredit=0;
    if(group>4 || b->flame || b->vehicle || !b->visible || target!=b->aimEnemy || b->aimProfile<0 || b->aimProfile>=markCount)return;
    int slot=group==4;
    Mark *m=&marks[b->aimProfile];
    if(m->band!=mark_band(d) || strcmp(m->key,b->gunKey[slot]) || eng_soldier_weapon(b->soldier)!=slot)return;
    int k=b->aimVariant;
    m->n[k]++;m->add[k]++;markDirty=1;
    b->practiceCredit=b->aimProfile+1;b->practiceVariant=k;
}
static void mark_kill(Bot *b){
    if(!b->practiceCredit || b->vehicle)return;
    Mark *m=&marks[b->practiceCredit-1];b->practiceCredit=0;
    int k=b->practiceVariant;
    m->wins[k]++;m->credit[k]++;markDirty=1;
    rt_log("practice: %s band %d adjustment %d credit %u/%u",m->key,m->band,k,m->wins[k],m->n[k]);
}
