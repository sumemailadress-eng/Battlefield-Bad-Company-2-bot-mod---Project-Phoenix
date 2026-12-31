/* At a route end, try another live objective. With a single objective,
   change position along recently driven ground, then resume normal routing. */
static int tank_relief(Bot *b,const VehicleInfo *vi,int f,double now)
{
    const CapturePoint *cp=&g_world.cps[f];
    int assault=cp->isObj && cp->owner!=b->team;
    int busy=b->hqHold || b->gateWait || b->trafEnt || b->bypassN || now<b->gateLease ||
        now<b->escUntil || now<b->reverseUntil || now<b->tankOrderUntil ||
        now<b->reliefAgain || b->pathPending || ordered_flag(b)>=0;
    int capture=!cp->isObj && cp->owner!=b->team && dist2d(vi->pos,cp->pos)<cp->radius*.7f;
    if(!tank_departure(now-b->tankStillAt,assault,busy,capture))return 0;
    b->reliefAgain=now+3;
    if(cp->owner!=b->team && !cp->armed && !infantry_can_capture(b,f,now))return 0;
    int next=veh_next_flag(b,vi->pos,f,1);
    if(next>=0 && next!=f && !g_world.cps[next].locked &&
       (!cp->isObj || (g_world.cps[next].isObj && !cp->armed &&
         (g_world.cps[next].owner==b->team)==(cp->owner==b->team))) &&
       dist2d(vi->pos,g_world.cps[next].pos)>30){
        int role=g_world.cps[next].owner==b->team?OBJ_PATROL:OBJ_ATTACK;
        assign(b,next,role,now);
        b->tankOrderFlag=next;b->tankOrderUntil=now+15;
        b->tankAdvanceUntil=now+10;b->hullUntil=0;b->chaseTarget=0;
        b->vehProgressAt=b->tankStillAt=now;b->vehProgressDist=1e30f;
        b->vehZoneAt=b->vehParkAt=b->pathAt=0;
        b->pathLen=b->pathIdx=b->pathStrict=b->pastEnd=0;
        memcpy(b->pathFrom,vi->pos,12);
        rt_log("armour: %s leaves %s to support %s",vi->name,cp->name,g_world.cps[next].name);
        return 1;
    }
    const DriveCalib *dc=calib_for(vi->data,0);
    if(!dc || dc->ok<=0 || b->vTrailVeh!=vi->entity)return 0;
    float hd=vi->heading+(dc->fwdSign<0?PI:0);
    for(int i=b->vTrailN-1;i>=0;i--){
        const float *pt=b->vTrail[i];
        float d=dist2d(vi->pos,pt);
        if(d<8 || d>16 || fabsf(wrap_pi(heading_to(vi->pos,pt)-hd-PI))>.22f ||
           !rn_leg(b->team,vi->pos,pt) || !can_reverse(b,vi,hd,now))continue;
        memcpy(b->reliefTo,pt,12);b->reliefUntil=now+3.5;b->reliefAgain=now+16;
        b->hullUntil=0;
        rt_log("armour: %s shifts firing position along its route near %s",vi->name,cp->name);
        return 1;
    }
    return 0;
}
static int tank_backstep(Bot *b,const VehicleInfo *vi,double now)
{
    if(!b->reliefUntil)return 0;
    const DriveCalib *dc=calib_for(vi->data,0);
    float hd=vi->heading+(dc && dc->fwdSign<0?PI:0);
    if(dc && dc->ok>0 && now<b->reliefUntil && ordered_flag(b)<0 &&
       !b->gateWait && !b->hqHold && !b->trafEnt && !b->bypassN &&
       dist2d(vi->pos,b->reliefTo)>3 &&
       fabsf(wrap_pi(heading_to(vi->pos,b->reliefTo)-hd-PI))<.38f &&
       rn_leg(b->team,vi->pos,b->reliefTo) && can_reverse(b,vi,hd,now)){
        b->levels[BC2_EiaThrottle]=-.48f;b->levels[dc->steerAction]=0;
        b->vehProgressAt=now;return 1;
    }
    b->reliefUntil=0;b->tankStillAt=now;b->tankAdvanceUntil=now+7;
    b->vehParkAt=0;b->pathAt=0;
    return 0;
}
