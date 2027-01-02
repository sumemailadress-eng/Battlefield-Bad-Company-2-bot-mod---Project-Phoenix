/* A mount may report the barrel along X, Y or Z. Evaluate all three on
   each existing pose. No assumption that the fastest part is the gun. */
typedef struct ElevSample {float p[4],yaw;unsigned phases;} ElevSample;
static ElevSample elev[TUR_CAND_MAX][3];
static void elev_sample(uint32_t veh,const VehicleInfo *vi,int phase){
    if(!phase)memset(elev,0,sizeof elev);
    for(int i=0;i<S.nc;i++){
        TurPath path=S.cand[i].path;
        float m[16];
        if(!tur_matrix(veh,&path,vi,m))continue;
        for(int j=0;j<3;j++){
            ElevSample *e=&elev[i][j];float yaw,p;
            rel_of(m+4*((j+2)%3),path.local,vi,&yaw,&p);
            if(!phase)e->yaw=yaw;
            if(fabsf(p)>.72f || cosf(yaw-e->yaw)<.992f)continue;
            e->p[phase]=p;e->phases|=1u<<phase;
        }
    }
}
static float elev_score(const ElevSample *e){
    if(e->phases!=15)return -1;
    float quiet=fabsf(e->p[1]-e->p[0]);
    float up=e->p[2]-e->p[1],down=e->p[3]-e->p[2];
    if(quiet>.016f || up*down>=0 || fabsf(up)<.017f || fabsf(down)<.017f)return -1;
    return fminf(.12f,fminf(fabsf(up),fabsf(down)))-quiet*2;
}
/* Retry in reverse order if the first push started at a mechanical stop. */
int tur_elevation(uint32_t veh,const VehicleInfo *vi,int phase,float dir,TurPath *out,float *sign){
    elev_sample(veh,vi,phase);
    if(phase!=3)return 0;
    float best=-1;int found=0;
    for(int i=0;i<S.nc;i++)for(int j=0;j<3;j++){
        ElevSample *e=&elev[i][j];float score=elev_score(e);
        if(score<0)continue;
        if(!j)score+=.006f;
        if(!S.cand[i].path.local)score+=.004f;
        if(score<=best)continue;
        best=score;*out=S.cand[i].path;out->row=j;
        *sign=(e->p[2]-e->p[1])*dir>0?1.f:-1.f;
        found=1;
    }
    return found;
}
