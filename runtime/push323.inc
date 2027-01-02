/* A disappearing vehicle is only a hint. Require low contact, an open
   upper corridor, supported tracks, and no replacement vehicle or allies. */
static int debris_push(Bot *b,const VehicleInfo *v,float h,double now){
    if(now<b->pushRetry && now>=b->pushUntil)return 0;
    float x=sinf(h),z=cosf(h),w,l;
    veh_size(v->name,&w,&l);
    int debrisNearby=0;
    for(int i=0;i<32;i++){
        LostHull *r=&debris[i];
        if(!r->at || r->level!=g_world.levelSerial || now-r->at>40 || now-r->at<.4)continue;
        float dx=r->p[0]-v->pos[0],dz=r->p[2]-v->pos[2],d=x*dx+z*dz;
        if(d>1 && d<l+5 && fabsf(dx*z-dz*x)<w+1 && fabsf(r->p[1]-v->pos[1])<2){debrisNearby=1;break;}
    }
    if(!debrisNearby || friendly_crossing(b,v,h,6,w,l,0))return 0;
    if(now<b->pushCheck)return now<b->pushUntil;
    b->pushCheck=now+.15;
    int underway=now<b->pushUntil;
    double until=b->pushUntil;
    b->pushUntil=0;
    float nose[3]={v->pos[0]+x*l,v->pos[1],v->pos[2]+z*l};
    float end[3]={nose[0]+x*4,nose[1],nose[2]+z*4};
    if(!rn_leg(b->team,v->pos,end) || !navg_drive_line_ok(v->pos,end) ||
       veh_other_near(nose,v->entity,w+2) || veh_other_near(end,v->entity,w+2) ||
       !tracks_supported(v->pos,nose,w) || !tracks_supported(nose,end,w))return 0;
    int low=0;
    for(int k=-3;k<=3;k++){
        float side=w*k/3;
        float a[3]={nose[0]+side*z-x,nose[1]+1.55f,nose[2]-side*x-z};
        float e[3]={a[0]+5*x,a[1],a[2]+5*z},p[3],n[3];
        if(eng_ray(a,e,p,n))return 0;
        a[1]-=1;e[1]-=1;
        if(!low && eng_ray(a,e,p,n) && n[1]<.65f)low=1;
    }
    if(!low)return 0;
    if(!underway){until=now+2.1;b->pushRetry=now+10;rt_log("armour: %s pushing low debris",v->name);}
    b->pushUntil=until;return 1;
}
/* Continue a road through an entrance only where a full hull fits. */
static int extend_road(Bot *b,const VehicleInfo *v,const CapturePoint *cp,double now){
    if(!cp->isObj || cp->owner==b->team || b->pathLen<2 || b->pathLen>=MAX_PATH_PTS ||
       now<b->extendCheck || dist2d(v->pos,cp->pos)<23)return 0;
    b->extendCheck=now+1;
    float *tail=b->path+3*(b->pathLen-1),w,l;
    veh_size(v->name,&w,&l);
    if(dist2d(tail,tail-3)<1)return 0;
    float h=heading_to(tail-3,tail);
    float end[3]={tail[0]+12*sinf(h),tail[1],tail[2]+12*cosf(h)};
    end[1]=navg_ground_at(end[0],end[2]);
    if(!isfinite(end[1]) || fabsf(end[1]-tail[1])>4 ||
       dist2d(end,cp->pos)>dist2d(tail,cp->pos)-3 ||
       !rn_leg(b->team,tail,end) || !navg_drive_line_ok(tail,end) ||
       !tracks_supported(tail,end,w) || !body_clear(tail,end,w,NULL,0) ||
       veh_other_near(end,v->entity,w+1))return 0;
    memcpy(tail+3,end,12);b->pathLen++;b->pastEnd=0;b->vehParkAt=0;
    rt_log("vehicles: %s continuing road toward %s",v->name,cp->name);return 1;
}
