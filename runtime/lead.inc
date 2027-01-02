/* Solve for time of impact with constant target velocity. Reject
   implausible jumps between samples and avoid tracking across respawns. */
static void at_motion_sample(float *vel,const float *pos,const float *prev,float dt,int air){
    float limit=air?90.f:50.f, v[3],sq=0;
    if(dt<=0 || dt>.6f){memset(vel,0,12);return;}
    for(int j=0;j<3;j++){v[j]=(pos[j]-prev[j])/dt; sq+=v[j]*v[j];}
    if(!(sq<=limit*limit)){memset(vel,0,12);return;}
    for(int j=0;j<3;j++) vel[j]=sq<.16f?0:.3f*vel[j]+.7f*v[j];
}
static float intercept_time(const float *eye,const float *pos,const float *vel,float speed){
    float a=speed*speed,rv=0,r2=0;
    for(int j=0;j<3;j++){
        float r=pos[j]-eye[j];a-=vel[j]*vel[j];rv+=r*vel[j];r2+=r*r;
    }
    if(!(a>1))return 0;
    return fminf(3.f,(rv+sqrtf(rv*rv+a*r2))/a);
}
