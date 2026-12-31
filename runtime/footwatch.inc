/* Observe displacement, independent of where the soldier aims. */
typedef struct FootWatch {
    double first,last;
    float start[3],prev[3],heading,length,turn,absTurn;
    int flag,steps,sign,flips;
} FootWatch;
static int foot_sample(FootWatch *w,double now,int flag,const float *pos)
{
    if(!w->steps || now-w->last>0.65 || now<w->last || flag!=w->flag || dist2d(pos,w->prev)>4){
        *w=(FootWatch){.steps=1,.first=now,.last=now,.flag=flag};
        memcpy(w->start,pos,12); memcpy(w->prev,pos,12);return 0;
    }
    if(now-w->last<0.22)return 0;
    float d=dist2d(pos,w->prev);
    if(d>=0.35f){
        float h=heading_to(w->prev,pos);
        if(w->steps>1){
            float a=wrap_pi(h-w->heading);
            w->turn+=a;w->absTurn+=fabsf(a);
            if(fabsf(a)>0.5f){
                int sign=a>0?1:-1;
                if(w->sign && sign!=w->sign)w->flips++;
                w->sign=sign;
            }
        }
        w->steps++;w->heading=h;w->length+=d;memcpy(w->prev,pos,12);
    }
    w->last=now;
    if(now-w->first<4)return 0;
    float net=dist2d(w->start,pos);
    w->steps=0;
    if(w->length<5)return 1;
    if(net<w->length*.42f && fabsf(w->turn)>4.7f)return 2;
    if(net<w->length*.87f && w->flips>=4 && w->absTurn>4)return 3;
    return 1;
}
static FootWatch footWatch[MAX_BOTS];
static unsigned footWindows,footLoops,footWeaves;
static void watch_travel(Bot *b,double now)
{
    FootWatch *w=&footWatch[b-g_bots];
    if(!b->haveGoal || b->target || b->vehRole || b->swimHave || b->atOn ||
       b->reviveP || now<b->grenadeHold || dist2d(b->pos,b->goal)<6){
        w->steps=0;return;
    }
    int sample=foot_sample(w,now,b->aFlag,b->pos);
    if(!sample || w->length<5)return;
    footWindows++;
    if(sample==2) footLoops++;
    if(sample==3) footWeaves++;
    if(sample>1 && footLoops+footWeaves<=5)
        rt_log("footwatch: possible %s %s at %.1f %.1f %.1f travelled %.1f net %.1f, stuck %d",
            sample==2?"loop":"zigzag",b->name,b->pos[0],b->pos[1],b->pos[2],
            w->length,dist2d(w->start,b->pos),b->stuckCount);
}
