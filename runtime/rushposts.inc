/* One small search per tick, shared across the team. Use grounded positions
   including street-level interiors, which upper-floor overwatch excludes. */
typedef struct RushPost {
    double retry,check;
    int active,flag;
    unsigned epoch;
    float look[3],objective[3];
} RushPost;
static RushPost posts[MAX_BOTS];
static double postBudgetAt;
static int post_free(Bot *b,const float *p)
{
    for(int i=0;i<MAX_BOTS;i++){
        Bot *o=&g_bots[i];
        if(o==b || !o->used || o->state!=BS_ALIVE || o->team!=b->team || o->vehRole)continue;
        const float *q=o->owOn?o->owSpot:o->haveGoal?o->goal:o->pos;
        if(fabsf(q[1]-p[1])<2.3f && dist2d(q,p)<6)return 0;
    }
    return 1;
}
static void rush_post(Bot *b,const CapturePoint *cp,double now)
{
    int id=(int)(b-g_bots);
    RushPost *post=posts+id;
    int defend=cp && cp->isObj && !cp->locked && cp->owner==b->team &&
        !b->vehRole && (b->aRole==OBJ_GUARD || b->aRole==OBJ_DEFEND);
    int urgent=defend && (cp->armed || (cp->enemyNearAt>0 && now-cp->enemyNearAt<5));
    if(post->active){
        int drop=!defend || urgent || !b->owOn || now>=b->owUntil ||
            b->aFlag!=post->flag || rn_epoch()!=post->epoch ||
            dist3(cp->pos,post->objective)>2 || b->stuckCount>=3;
        if(!drop && now>=post->check){
            post->check=now+2;
            float eye[3]={b->owSpot[0],b->owSpot[1]+1.5f,b->owSpot[2]};
            drop=!los_clear(eye,post->look,.6f) || !rn_leg(b->team,b->owSpot,b->owSpot);
        }
        if(!drop)return;
        post->active=0;post->retry=now+3;
        if(b->owOn){b->owOn=0;b->pathLen=b->pathPending=0;b->pathAt=0;}
    }
    if(!defend || urgent || b->owOn || now<post->retry || !navg_ready() ||
       (now<postBudgetAt && postBudgetAt-now<1) || b->target || b->stuckCount>=2)return;
    postBudgetAt=now+.08;post->retry=now+randr(2,4);
    /* Leave two mobile guards at each intact crate for a fast response. */
    int mobile=0;
    for(int i=0;i<MAX_BOTS;i++){
        Bot *o=&g_bots[i];
        if(o!=b && o->used && o->state==BS_ALIVE && o->team==b->team &&
           !o->vehRole && o->aFlag==b->aFlag && !o->owOn)mobile++;
    }
    if(mobile<2)return;
    float spawn[3],base=0;
    if(team_spawn_near(3-b->team,cp->pos,spawn))base=heading_to(cp->pos,spawn);
    float best=-1e6f,chosen[3],watch[3];int inside=0;
    for(int k=0;k<12;k++){
        float h=base+randr(-2.5f,2.5f),r=randr(8,29);
        float want[3]={cp->pos[0]+sinf(h)*r,cp->pos[1]+(k%3==1?3.3f:k%3==2?-2.f:0),cp->pos[2]+cosf(h)*r};
        float p[3],hit[3],n[3];
        if(!navg_snap(want,p) || dist2d(want,p)>4 || dist2d(p,cp->pos)<7 ||
           !rn_leg(b->team,p,p) || !post_free(b,p) || perch_failure(p,now,0) || !navg_main_area(p))continue;
        float eye[3]={p[0],p[1]+1.5f,p[2]},top[3]={p[0],p[1]+5.5f,p[2]};
        int roof=eng_ray(eye,top,hit,n) && fabsf(n[1])>.55f;
        for(int j=0;j<4;j++){
            float lane=base+(j==1?.58f:j==2?-.58f:0),d=j==3?0:18;
            float lanePt[3]={cp->pos[0]+sinf(lane)*d,cp->pos[1],cp->pos[2]+cosf(lane)*d},aim[3];
            if(j==3)memcpy(aim,cp->pos,12);
            else if(!navg_snap(lanePt,aim) || dist2d(lanePt,aim)>5)continue;
            aim[1]+=1.25f;
            if(dist2d(p,aim)<6 || !los_clear(eye,aim,.5f))continue;
            float low[3]={p[0],p[1]+.72f,p[2]};
            int cover=eng_ray(low,aim,hit,n) && dist2d(p,hit)<3.5f && fabsf(n[1])<.65f;
            float score=5*roof+4*cover+(j!=3)*2-.05f*dist2d(p,b->pos)-learn_danger(p);
            if(score>best){best=score;inside=roof;memcpy(chosen,p,12);memcpy(watch,aim,12);}
        }
    }
    if(best<=-1e6f)return;
    post->active=1;post->flag=b->aFlag;post->epoch=rn_epoch();post->check=now+2;
    memcpy(post->objective,cp->pos,12);memcpy(post->look,watch,12);
    b->owOn=1;b->owCounted=0;b->owUntil=now+randr(25,42);memcpy(b->owSpot,chosen,12);
    b->pathLen=b->pathPending=0;b->pathAt=b->detourUntil=0;
    rt_log("defence: %s covers %s from %s at %.1f %.1f %.1f",b->name,cp->name,
           inside?"under a roof":"a spread position",chosen[0],chosen[1],chosen[2]);
}
