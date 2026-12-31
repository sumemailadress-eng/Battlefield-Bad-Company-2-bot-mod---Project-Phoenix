/* Physical progress survives goal changes, planner waits and spacing orders. */
typedef struct LightJam {
    uint32_t vehicle;
    unsigned epoch;
    double since,backUntil,backAt;
    float origin[3],backFrom[3];
    int tried;
} LightJam;
static LightJam lightJams[MAX_BOTS];
static int light_jam(Bot *b,const VehicleInfo *v,double now,int active)
{
    LightJam *j=&lightJams[b-g_bots];
    if(v->kind!=VK_GROUND || veh_armoured(v->name) || veh_aa(v->name))return 0;
    if(j->vehicle!=v->entity || j->epoch!=rn_epoch() || now<j->since ||
       dist2d(v->pos,j->origin)>7 || !g_world.cpCount){
        *j=(LightJam){.vehicle=v->entity,.epoch=rn_epoch(),.since=now};
        memcpy(j->origin,v->pos,12);return 0;
    }
    double age=now-j->since;
    int queue=b->hqHold || b->gateWait || now<b->gateLease;
    if(age<5 || (queue && age<18))return 0;
    const DriveCalib *dc=calib_for(v->data,0);
    float h=v->heading+(dc && dc->fwdSign<0?PI:0);
    if(active && !queue && !j->tried && age<10 && dc && dc->ok>0 &&
       now>=b->reverseUntil && fabsf(b->vFwd)<1.5f){
        j->tried=1;j->backUntil=now+2.4;j->backAt=now;
        memcpy(j->backFrom,v->pos,12);
    }
    if(j->backUntil){
        float end[3]={v->pos[0]-sinf(h)*4,v->pos[1],v->pos[2]-cosf(h)*4};
        if(active && !queue && now<j->backUntil && dist2d(j->backFrom,v->pos)<4 &&
           rn_leg(b->team,v->pos,end) && can_reverse(b,v,h,now)){
            if(j->backAt==now)rt_log("light recovery: %s reverses %s after %.1fs",b->name,v->name,age);
            veh_hold(b,dc);b->levels[dc->steerAction]=0;
            b->levels[BC2_EiaThrottle]=fabsf(b->vFwd)<3.0f?-.58f:0;
            return 1;
        }
        j->backUntil=0;
        if(active && dist2d(v->pos,j->backFrom)>1.0f){
            rn_vehicle_jam(j->backFrom,2,now);rn_stall(b->team,j->backFrom);
            nav_cancel_path((int)(b-g_bots)+64);
            b->pathLen=b->pathPending=b->pathStrict=b->pathIdx=b->bypassN=b->pastEnd=0;
            b->tankOrderUntil=b->pathAt=b->laneUntil=b->escUntil=b->reverseUntil=0;
            memcpy(b->pathFrom,v->pos,12);
        }
    }
    if(age<(queue?18:active?12:6) || fabsf(b->vFwd)>1.5f)return 0;
    veh_hold(b,dc);
    veh_ban(v->entity,now,60);
    vehicle_leave(b,now,"light vehicle pinned - continuing on foot");
    if(!b->vehicle){
        b->vehCheckAt=now+20;b->tankOrderUntil=b->vehWaitUntil=0;
        b->pathLen=b->pathIdx=b->pathPending=b->pathStrict=b->bypassN=b->haveGoal=0;
        b->pathAt=b->detourUntil=b->recoverUntil=0;
    }
    return 1;
}
