#include "nav.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
float pts[][3]={{93,69,-172},{84,69,-179},{73,74,134},{87,75,128},{87,71,-9},{-24,78,39},{-44,80,-116}};
float gap(NavGrid*g,int i,int j){float p[3]; nav_node_pos(g,i,p);return hypotf(p[0]-pts[j][0],p[2]-pts[j][2])+fabsf(p[1]-pts[j][1]);}
int main(int argc,char**argv){NavGrid*g=nav_load(argv[1]);if(!g)return 1;int n=g->w*g->h*6,c;unsigned char*m=nav_drive_mask(g,&c);printf("%d drive\n",c);
for(int j=0;j<4;j++){int a=-1,*q=calloc(n,4),*v=calloc(n,4);for(int i=0;i<n;i++)if(m[i]&&(a<0||gap(g,i,j)<gap(g,a,j)))a=i;
q[0]=a;v[a]=1;int t=1;for(int k=0;k<t;k++)for(int d=0;d<8;d++){int b=nav_drive_step(g,q[k],d);if(b>=0&&m[b]&&!v[b]&&!nav_link_bad(g,q[k],b,d)){v[b]=1;q[t++]=b;}}
printf("spawn%d snap %.1f reachable %d",j,gap(g,a,j),t);for(int z=4;z<7;z++){float best=999;for(int k=0;k<t;k++)best=fminf(best,gap(g,q[k],z));printf(" %.1f",best);}puts("");}}
