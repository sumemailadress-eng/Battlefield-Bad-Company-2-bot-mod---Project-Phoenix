/* One motion sample per world object, shared by all crews. No target is
   acquired from this cache. It predicts crossings and friendly fire. */
typedef struct RoadUser {
    uint32_t key,life;
    int team,hull;
    float p[3],v[3],radius;
    double at;
} RoadUser;
#define ROAD_CAP (MAX_VEH+BC2_OBSERVER_UNITS)
static RoadUser road[2][ROAD_CAP];
static int roadPage,roadN;
static double roadTime;
static void motion_sample(RoadUser *m,const RoadUser *prev,const float *p,double now)
{
    double dt=prev?now-prev->at:0;
    memcpy(m->p,p,12);m->at=now;
    memset(m->v,0,sizeof m->v);
    if(dt<0.04 || dt>0.42 || prev->team!=m->team || prev->life!=m->life ||
       dist3(p,prev->p)>(m->hull?65:12)*dt) return;
    for(int k=0;k<3;k++)m->v[k]=0.72f*(p[k]-prev->p[k])/(float)dt+0.28f*prev->v[k];
}
static void sample_traffic(double now)
{
    static unsigned level;
    if(level!=g_world.levelSerial || now<roadTime){
        level=g_world.levelSerial;roadN=0;roadTime=-1;
    }
    if(now-roadTime<0.105)return;
    roadTime=now;
    int next=1-roadPage,n=0;
    for(int i=0;i<g_world.obs.count+g_world.vehCount && n<ROAD_CAP;i++){
        RoadUser *m=&road[next][n],*last=NULL;
        float pos[3];
        if(i<g_world.obs.count){
            const BC2ObservedPlayer *o=&g_world.obs.players[i];
            if(!o->pointer || !o->team || o->entry || !o->soldierValid || !o->transformValid || o->health<=0) continue;
            m->key=o->pointer;m->life=o->id;m->team=o->team;m->radius=0.62f;m->hull=0;
            memcpy(pos,o->position,12);pos[1]+=1.05f;
        }else{
            const VehicleInfo *v=&g_world.veh[i-g_world.obs.count];
            if(v->kind==VK_EMPLACE || v->kind==VK_FIXED || !v->entity)continue;
            int team=0;
            for(int s=0;s<v->seats && !team;s++){
                uint32_t occupant=eng_vehicle_occupant(v->entity,s);
                if(occupant)team=player_team(occupant);
            }
            VehicleInfo live;
            if(!team || !world_vehicle_read(v->entity,&live)) continue;
            m->key=v->entity;m->life=v->data;m->team=team;m->hull=1;
            m->radius=v->kind==VK_HELI?3.8f:veh_tracked(v->name)?3.1f:2.2f;
            memcpy(pos,live.pos,12);pos[1]+=1.25f;
        }
        for(int j=0;j<roadN;j++)if(road[roadPage][j].key==m->key && road[roadPage][j].hull==m->hull){
            last=&road[roadPage][j];break;
        }
        motion_sample(m,last,pos,now);n++;
    }
    roadN=n;roadPage=next;
}

/* Relative motion along each axis. A conflict requires overlapping times
   in the lane, ahead of the bumper and on the same road deck. */
static int axis_window(float p,float v,float lo,float hi,float *begin,float *end)
{
    if(fabsf(v)<0.001f)return p>=lo && p<=hi;
    float a=(lo-p)/v,b=(hi-p)/v;
    *begin=fmaxf(*begin,fminf(a,b)); *end=fminf(*end,fmaxf(a,b));
    return *begin<=*end;
}
static float crossing_time(float ahead,float side,float y,float forward,float lateral,float vy,
                           float speed,float length,float width,float radius,float horizon)
{
    if(ahead<=0 || ahead>55 || fabsf(y)>4.0f)return 99;
    float first=0,last=horizon;
    if(!axis_window(ahead,forward-speed,0.1f,length+radius+1.1f,&first,&last) ||
       !axis_window(side,lateral,-width-radius-0.45f,width+radius+0.45f,&first,&last) ||
       !axis_window(y,vy,-2.3f,2.3f,&first,&last))return 99;
    return first;
}
/* A stopped driver can ask a friendly bot to clear its lane. Keep the
   destination on that soldier's own side and do not push a human player. */
static void ask_for_space(Bot *driver,const RoadUser *m,float side,float heading,float halfW)
{
    Bot *walker=bot_of_player(m->key);
    if(!walker || walker==driver || walker->team!=driver->team || walker->state!=BS_ALIVE ||
       walker->vehicle || walker->vehRole || walker->tac.yieldAgain>roadTime ||
       walker->reviveP || walker->shelter || walker->repairVeh || walker->swimHave) return;
    walker->tac.yieldAgain=roadTime+1.1;
    float step=fmaxf(1.4f,halfW+1.85f-fabsf(side));
    for(int i=0;i<2;i++){
        if(i && fabsf(side)>0.45f)break;
        float sign=side<0?-1:1;
        if(i)sign=-sign;
        float h=heading+sign*PI*0.5f;
        float wish[3]={walker->pos[0]+step*sinf(h),walker->pos[1],walker->pos[2]+step*cosf(h)},pt[3];
        if(!walk_heading(walker->pos,h,step) || !navg_snap(wish,pt) || dist2d(wish,pt)>0.65f ||
           fabsf(pt[1]-walker->pos[1])>1 || !navg_direct_foot(walker->pos,pt) ||
           occupied_cover(walker,pt,roadTime))continue;
        int freeSpace=1;
        for(int j=0;j<roadN;j++){
            const RoadUser *o=&road[roadPage][j];
            if(o->key==m->key || o->key==driver->vehicle)continue;
            if(dist2d(pt,o->p)<o->radius+1) {freeSpace=0;break;}
        }
        if(!freeSpace)continue;
        memcpy(walker->tac.yieldSpot,pt,12);
        walker->tac.yieldUntil=roadTime+1.45;
        walker->tac.yieldAgain=roadTime+2.5;
        break;
    }
}
static int friendly_crossing(Bot *b,const VehicleInfo *vi,float heading,float speed,float halfW,float halfL,int backing)
{
    float x=sinf(heading),z=cosf(heading);
    float horizon=backing?1.35f:fminf(2.3f,0.95f+speed*0.08f);
    for(int j=0;j<roadN;j++){
        const RoadUser *m=&road[roadPage][j];
        if(m->key==b->player || m->key==vi->entity || m->team!=b->team) continue;
        float dx=m->p[0]-vi->pos[0],dz=m->p[2]-vi->pos[2];
        float side=dx*z-dz*x,lat=m->v[0]*z-m->v[2]*x,fwd=m->v[0]*x+m->v[2]*z;
        /* Existing convoy logic handles leaders, queues and parked hulls.
           Only predict a moving vehicle entering from another lane. */
        if(!backing && m->hull && (fabsf(lat)<1.1f || side*lat>=0 || fabsf(side)<halfW+m->radius))continue;
        if(!backing && !m->hull && fwd>speed+0.5f && fabsf(lat)<0.6f)continue;
        float t=crossing_time(dx*x+dz*z,side,m->p[1]-vi->pos[1]-1.1f,fwd,lat,m->v[1],
                              speed,halfL,halfW,m->radius,horizon);
        if(t<horizon){
            if(!m->hull && hypotf(m->v[0],m->v[2])<1.1f && speed<5)
                ask_for_space(b,m,side,heading,halfW);
            return 1;
        }
    }
    return 0;
}

/* Closest approach between a round and a moving ally, plus the final blast. */
static int unsafe_shot(const RoadUser *m,const float *from,const float *impact,float flight,float splash)
{
    float a[3],d[3],dot=0,n=0;
    for(int k=0;k<3;k++){
        a[k]=m->p[k]-from[k];
        d[k]=impact[k]-from[k]-m->v[k]*flight;
        dot+=a[k]*d[k];n+=d[k]*d[k];
    }
    float t=fminf(1,fmaxf(0,dot/fmaxf(n,0.001f))),miss=0,blast=0;
    for(int k=0;k<3;k++){
        float delta=a[k]-t*d[k],end=a[k]-d[k];
        miss+=delta*delta;blast+=end*end;
    }
    float margin=m->radius+0.4f;
    return miss<margin*margin || (splash>0 && blast<(splash+m->radius)*(splash+m->radius));
}
static int crew_clear(Bot *b,const float *from,const float *impact,float flight,float splash)
{
    for(int i=0;i<roadN;i++){
        const RoadUser *m=&road[roadPage][i];
        if(m->team!=b->team || m->key==b->player || m->key==b->vehicle)continue;
        if(unsafe_shot(m,from,impact,fminf(1.6f,flight),splash))return 0;
    }
    return 1;
}

/* Penalize targets too low for a driver's gun. Prefer a stable firing
   solution, but let a close anti-tank threat interrupt it. */
static float crew_score(float d,int driver,int antiTank,int firing,int held,int covered)
{
    float score=d;
    if(driver && d<12)score+=(12-d)*4.0f;
    if(antiTank && d<95)score*=0.53f;
    if(firing)score*=0.62f;
    if(held)score*=0.76f;
    if(covered && !antiTank && !firing)score=score*1.35f+8;
    return score;
}
static int aiming_at_hull(const BC2ObservedPlayer *p,const float *pos)
{
    Bot *enemy=p->isAI?bot_of_player(p->pointer):NULL;
    float h=heading_to(p->position,pos);
    if(enemy)return enemy->lastShotAt>0 && roadTime-enemy->lastShotAt<0.35 &&
        fabsf(wrap_pi(heading_from_yaw(enemy->yaw)-h))<0.24f;
    return p->inputValid && bc2_observed_action(p,BC2_EiaFire)>0.5f &&
        p->forward[0]*sinf(h)+p->forward[2]*cosf(h)>0.96f;
}
static int crew_commitment(Bot *b,int flag)
{
    int n=0;
    for(int i=0;i<MAX_BOTS;i++){
        Bot *o=&g_bots[i];
        if(o==b || !o->used || o->team!=b->team || o->state!=BS_ALIVE ||
           o->vehRole!=VR_DRIVER || !o->vehicle || o->vehicle==b->vehicle)continue;
        int assigned=o->tankOrderUntil>roadTime && o->tankOrderFlag>=0?o->tankOrderFlag:o->aFlag;
        if(assigned!=flag)continue;
        const VehicleInfo *v=veh_info(o->vehicle);
        if(v && v->kind==VK_GROUND)n+=veh_armoured(v->name)?2:1;
    }
    return n;
}
static float dispatch_cost(float distance,int neutral,int enemies,int allies,int committed)
{
    /* Contested objectives can use a second crew. Quiet objectives should
       not absorb every available tank. Count infantry already on site. */
    float crowd=fmaxf(0,committed-(enemies>=3?2:0));
    return distance-(neutral?45:0)+crowd*48+fminf(6,allies)*5-fminf(5,enemies)*13;
}

/* Flight path checks use the direction of travel, including sideways drift.
   Start outside the aircraft. Use the shortest clear distance across the rotor span. */
static float flight_lane(const VehicleInfo *vi,float h,float reach,float fall)
{
    float dx=sinf(h),dz=cosf(h),freePath=reach;
    for(int k=-1;k<=1;k++){
        float x=vi->pos[0]+k*dz*3.5f,z=vi->pos[2]-k*dx*3.5f;
        float a[3]={x+dx*7,vi->pos[1]-2,z+dz*7};
        float end[3]={x+dx*reach,vi->pos[1]-fall-5,z+dz*reach},hit[3],normal[3];
        if(eng_ray(a,end,hit,normal))freePath=fminf(freePath,dist2d(vi->pos,hit));
    }
    return freePath;
}
static float exit_value(float clearance,float margin)
{
    return clearance+fminf(0,margin)*2.0f+fminf(15,fmaxf(0,margin))*0.3f;
}
static float escape_heading(const VehicleInfo *vi,float heading)
{
    float best=-1e9f,choice=heading;
    for(int side=-1;side<=1;side+=2){
        float h=heading+side*0.91f;
        float x=vi->pos[0]+85*sinf(h),z=vi->pos[2]+85*cosf(h);
        float margin=g_world.boundsValid?fminf(fminf(x-g_world.boundsMin[0],g_world.boundsMax[0]-x),
                                                fminf(z-g_world.boundsMin[2],g_world.boundsMax[2]-z)):0;
        float value=exit_value(flight_lane(vi,h,85,0),margin);
        if(value>best){best=value;choice=h;}
    }
    return choice;
}
static int flight_guard(Bot *b,const VehicleInfo *vi,double now,float vx,float vz,float vy,float heading)
{
    if(now>=b->tac.flightCheck){
        b->tac.flightCheck=now+0.18;
        float speed=hypotf(vx,vz);
        float direction=speed>5?atan2f(vx,vz):heading;
        float reach=fminf(95,fmaxf(28,speed*2.5f));
        float fall=fminf(22,fmaxf(0,-vy*2.0f));
        if(flight_lane(vi,direction,reach,fall)<reach-0.2f){
            if(now>=b->tac.pullUpUntil){
                b->tac.turnAway=escape_heading(vi,direction);
                if(g_cfg.verbose)rt_log("pilot: %s obstacle ahead, climbing",b->name);
            }
            b->tac.pullUpUntil=now+0.8;
        }
    }
    return now<b->tac.pullUpUntil;
}
#ifdef PHX_HARNESS
int crew_regression(void)
{
    RoadUser m={0},old={0};
    float from[3]={0,1,0},end[3]={0,1,100};
    m.p[0]=4;m.p[1]=1;m.p[2]=50;m.v[0]=-8;m.radius=0.65f;
    if(!unsafe_shot(&m,from,end,1,0))return 1;
    if(unsafe_shot(&m,from,end,0.1f,0))return 2;
    m.p[2]=98;m.v[0]=0;
    if(unsafe_shot(&m,from,end,1,0) || !unsafe_shot(&m,from,end,1,6))return 3;
    if(crossing_time(15,10,0,0,-10,0,15,3,2,2,2)>1)return 4;
    if(crossing_time(15,10,0,0,10,0,15,3,2,2,2)<2)return 5;
    if(crossing_time(15,10,6,0,-10,0,15,3,2,2,2)<2)return 6;
    if(crossing_time(6,0,0,0,0,0,3,3.8f,2,0.6f,1.35f)>1)return 7;
    if(crossing_time(10,8,0,0,-2,0,15,3,2,2,2)<2)return 8;
    if(crew_score(40,0,1,1,0,0)>=crew_score(22,0,0,0,0,0))return 9;
    if(crew_score(20,0,0,0,0,1)<=crew_score(25,0,0,0,0,0))return 10;
    if(crew_score(5,1,0,0,0,0)<=crew_score(18,1,0,0,0,0))return 11;
    if(dispatch_cost(100,0,0,1,2)<=dispatch_cost(150,0,0,0,0))return 12;
    if(dispatch_cost(150,0,4,0,2)>=dispatch_cost(125,0,0,0,0))return 13;
    if(exit_value(80,-20)>=exit_value(60,10) || exit_value(10,20)>=exit_value(60,0))return 14;
    old.at=1;motion_sample(&m,&old,end,1.1);
    if(m.v[2]!=0)return 15;
    old.p[2]=99;old.p[1]=1;motion_sample(&m,&old,end,1.1);
    if(m.v[2]<7 || m.v[2]>8)return 16;
    old.life=1;motion_sample(&m,&old,end,1.1);
    if(m.v[2]!=0)return 17;
    puts("17 crew checks passed: lead safety, crossing times, target selection, dispatch, flight exits and stale observations.");
    return 0;
}
#endif
