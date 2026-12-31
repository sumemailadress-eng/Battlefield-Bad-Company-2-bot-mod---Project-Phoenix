/* Roof is a heuristic. Check two points so a single narrow beam is insufficient. */
static int frag_ceiling(const float *target)
{
    for(int i=0;i<2;i++){
        float a[3]={target[0]+(i?0.42f:-0.42f),target[1]+1.6f,target[2]};
        float c[3]={a[0],a[1]+4.6f,a[2]},hit[3],normal[3];
        if(!eng_ray(a,c,hit,normal) || fabsf(normal[1])<0.55f)return 0;
    }
    return 1;
}
/* Approximate low trajectory, including a margin above the arc at lintels. */
static int frag_pitch(const float *eye,const float *target,float *pitch)
{
    float range=dist2d(eye,target), rise=target[1]+0.35f-eye[1];
    const float gravity=9.81f, v2=20.f*20.f;
    float discriminant=v2*v2-gravity*(gravity*range*range+2*v2*rise);
    if(range<1 || discriminant<=0)return 0;
    float slope=(v2-sqrtf(discriminant))/(gravity*range);
    *pitch=atanf(slope);
    float prev[3]={eye[0],eye[1]+0.12f,eye[2]},hit[3],normal[3];
    for(int i=1;i<=12;i++){
        float t=i/12.f,x=t*range;
        float pt[3]={eye[0]+(target[0]-eye[0])*t,
            eye[1]+x*slope-gravity*x*x*(1+slope*slope)/(2*v2)+0.12f,
            eye[2]+(target[2]-eye[2])*t};
        if(eng_ray(prev,pt,hit,normal))return 0;
        memcpy(prev,pt,12);
    }
    return 1;
}
static void try_frag(Bot *b,double now,const float *eye,const float *contact,int assault)
{
    if(now<b->fragProbe || now<b->grenadeAt || now-b->targetSince<0.50 || !blast_clear(b,contact))return;
    b->fragProbe=now+0.4;
    int room=frag_ceiling(contact);
    if(now-b->targetSince<(room?(assault?0.50:0.95):1.20))return;
    static double last[5];static float point[5][3];
    int t=b->team;
    if(t<1 || t>4)return;
    if(now>=last[t] && now-last[t]<4 && dist3(point[t],contact)<9)return;
    float pitch;
    if(!frag_pitch(eye,contact,&pitch))return;
    last[t]=now;memcpy(point[t],contact,12);
    b->fragPitch=pitch*g_cfg.pitchSign;
    b->fragYaw=yaw_from_heading(heading_to(eye,contact));
    b->heldUntil[BC2_EiaThrowGrenade]=now+0.35;
    b->grenadeHold=now+0.6;
    b->grenadeAt=now+randr(14,30);b->burstUntil=0;b->pauseUntil=now+1.2;
    if(room)rt_log("grenade: %s requested indoor throw at %.1f %.1f %.1f (%s)",
        b->name,contact[0],contact[1],contact[2],assault?"attacker":"contact");
}
