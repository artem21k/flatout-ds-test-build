#ifndef GASSTATION_H
#define GASSTATION_H
/* V11: game-only destructible arena. World units are fictional. */
#define GS_MAX 240
#define GS_ROOFS 7
#define GS_FX 8
#define GS_HALF 65.0f
enum { GS_CONE,GS_TIRE,GS_CART,GS_CRATE,GS_PUMP,GS_POST,GS_SIGN,GS_RAIL,GS_LAMP,GS_GLASS,GS_BILLBOARD,GS_SHELTER,GS_BUSH,GS_BOOTH,GS_BARREL };
typedef struct {float x,z,hx,hz,h,dx,dz,vx,vz; unsigned char kind,group,broken; float baseY;} GSProp;
typedef struct {float x,z,hx,hz,h,fall; int red,down;} GSRoof;
typedef struct {float x,z,y; int tick;} GSFx;
static float gsBaseY(float x,float z){
#ifdef DA_BSP_ENABLED
    return daHeight(x,z);
#else
    (void)x;(void)z;return 0;
#endif
}
static GSProp gsProps[GS_MAX]; static int gsN;
static int gsMall;
#if defined(DA_BSP_ENABLED)
#define GS_CELL 8
#define GS_WORDS ((GS_MAX+31)/32)
static unsigned int gsGrid[GS_CELL*GS_CELL][GS_WORDS];
static int gsGridReady;
static float gsGridScale;
static int gsCell(float v){int x=(int)((v+arenaH)*gsGridScale);return x<0?0:x>=GS_CELL?GS_CELL-1:x;}
static void gsGridBuild(void){
    int i,x,z;memset(gsGrid,0,sizeof gsGrid);gsGridScale=GS_CELL/(2.0f*arenaH);
    for(i=0;i<gsN;i++){
        const GSProp *p=&gsProps[i];int x0=gsCell(p->x-p->hx-4.0f),x1=gsCell(p->x+p->hx+4.0f),z0=gsCell(p->z-p->hz-4.0f),z1=gsCell(p->z+p->hz+4.0f);
        for(z=z0;z<=z1;z++)for(x=x0;x<=x1;x++)gsGrid[z*GS_CELL+x][i>>5]|=1u<<(i&31);
    }gsGridReady=1;
}
#endif
static GSRoof gsRoofs[GS_ROOFS]; static GSFx gsFx[GS_FX]; static int gsNext;
static void gsAdd(int kind,float x,float z,float hx,float hz,float h,int group){
    if(gsN>=GS_MAX)return;
#ifdef DA_BSP_ENABLED
    gsGridReady=0;
#endif
    gsProps[gsN++]=(GSProp){x,z,hx,hz,h,0,0,0,0,(unsigned char)kind,(unsigned char)group,0,gsBaseY(x,z)};
}
static void gsRoof(int i,float x,float z,float hx,float hz,float h,int red,int alongX){
    int j,k; gsRoofs[i]=(GSRoof){x,z,hx,hz,h,0,red,0};
    for(j=-1;j<=1;j++)for(k=-1;k<=1;k+=2){
        float px=x+(alongX?j*(hx-1.3f):k*(hx-1.3f));
        float pz=z+(alongX?k*(hz-1.0f):j*(hz-1.3f));
        gsAdd(GS_POST,px,pz,0.23f,0.23f,h,i+1);
    }
}
static void gsBuild(void){
    int i,j; gsMall=0; arenaH=GS_HALF; nobs=0; gsN=gsNext=0;
    memset(gsProps,0,sizeof gsProps);memset(gsFx,0,sizeof gsFx);memset(gsRoofs,0,sizeof gsRoofs);
    /* Three red-striped open shelters at the paved end, four industrial awnings. */
    gsRoof(0,-30,-43,12,3.7f,5.0f,1,1);
    gsRoof(1,-30,-31,12,3.7f,5.0f,1,1);
    gsRoof(2,-30,-19,12,3.7f,5.0f,1,1);
    gsRoof(3,0,-58,28,5.2f,7,0,1);
    gsRoof(4,58,-21,5.2f,22,7,0,0);
    gsRoof(5,58,27,5.2f,22,7,0,0);
    gsRoof(6,7,58,28,5.2f,7,0,1);
    for(i=0;i<3;i++)for(j=-1;j<=1;j++)gsAdd(GS_PUMP,-30+j*7,-43+i*12,0.65f,0.40f,1.6f,i+1);
    for(i=0;i<3;i++)for(j=-1;j<=1;j+=2)gsAdd(GS_RAIL,-30+j*10,-43+i*12,0.4f,0.45f,0.9f,0);
    for(i=0;i<12;i++)gsAdd(GS_CONE,-44+i*7,12,0.30f,0.30f,0.7f,0);
    for(i=0;i<10;i++)gsAdd(GS_CONE,44,-43+i*8,0.30f,0.30f,0.7f,0);
    for(i=0;i<5;i++)gsAdd(GS_CART,49,-42+i*19,1.25f,0.65f,0.8f,0);
    for(i=0;i<6;i++)gsAdd(GS_TIRE,-54,-48+i*17,0.65f,0.65f,0.65f,0);
    for(i=0;i<6;i++)gsAdd(GS_CRATE,-15+i*8,48,0.65f,0.65f,0.9f,0);
    for(i=0;i<4;i++)gsAdd(GS_LAMP,-48+i*32,-8,0.22f,0.22f,6.5f,0);
    gsAdd(GS_SIGN,-55,-49,0.4f,0.4f,5.8f,0);gsAdd(GS_SIGN,40,-54,0.4f,0.4f,5.8f,0);
    for(i=0;i<6;i++)gsAdd(GS_RAIL,-59,0+i*7,0.35f,2.8f,0.9f,0);
}
static float gsSpawnRadius(float a,float initial){
    int i;float r;for(r=initial;r>=20;r-=3.0f){
        float x=sinf(a)*r,z=-cosf(a)*r;int clear=1;
        for(i=0;i<gsN;i++)if(fabsf(x-gsProps[i].x)<gsProps[i].hx+2.2f&&fabsf(z-gsProps[i].z)<gsProps[i].hz+2.2f){clear=0;break;}
        if(clear)return r;
    }return initial;
}
static void gsBurst(float x,float z,float y){
    GSFx *f=&gsFx[gsNext];gsNext=(gsNext+1)%GS_FX;*f=(GSFx){x,z,y,42};
    /* Purely cosmetic arcade effect; no physical combustion model. */
    spawnPart(PT_BLACK,x,y,z,0,2,0,1.2f);
    spawnPart(PT_BLACK,x+0.7f,y,z-0.4f,0,1.8f,0,1.0f);
}
static void gsBreak(GSProp *p,float vx,float vz){
    p->broken=1;p->vx=vx*0.28f;p->vz=vz*0.28f;
    if(p->kind==GS_PUMP)gsBurst(p->x,p->z,p->baseY+1.2f);
    if(p->kind==GS_POST&&p->group>0&&p->group<=GS_ROOFS){
        GSRoof *r=&gsRoofs[p->group-1];int i;
        if(!r->down){r->down=1;if(r->red)gsBurst(r->x,r->z,gsBaseY(r->x,r->z)+2.8f);
            for(i=0;i<gsN;i++)if(gsProps[i].kind==GS_POST&&gsProps[i].group==p->group){gsProps[i].broken=1;gsProps[i].vx=vx*.12f;gsProps[i].vz=vz*.12f;}
        }
    }
}
static void gsCollideOne(Car *c,GSProp *p){
    float dx,dz,speed,loss;
    if(p->broken)return;
    dx=c->x-p->x;dz=c->z-p->z;
    if(fabsf(dx)>p->hx+c->cr||fabsf(dz)>p->hz+c->cr)return;
    if(c->y>p->baseY+p->h+0.8f||c->y+1.1f<p->baseY)return;
    speed=c->vx*c->vx+c->vz*c->vz;
    if(speed<0.30f)return;
    loss=p->kind==GS_GLASS?0.97f:p->kind==GS_BUSH?0.985f:p->kind==GS_SHELTER?0.94f:p->kind==GS_CONE?0.99f:p->kind==GS_CRATE?0.97f:p->kind==GS_POST?0.77f:p->kind==GS_PUMP?0.84f:0.90f;
    gsBreak(p,c->vx,c->vz);c->vx*=loss;c->vz*=loss;
    if(c->isPlayer&&p->kind>=GS_PUMP)shake=clampf(shake+0.12f,0,0.7f);
}
static void gsCollide(Car *c){
    int i;if(!c->alive)return;
#ifdef DA_BSP_ENABLED
    if(gsGridReady&&c->cr<=4.0f){
        const unsigned int *row=gsGrid[gsCell(c->z)*GS_CELL+gsCell(c->x)];
        for(i=0;i<GS_WORDS;i++){
            unsigned int bits=row[i];
            while(bits){int b=__builtin_ctz(bits),idx=(i<<5)+b;bits&=bits-1u;if(idx<gsN)gsCollideOne(c,&gsProps[idx]);}
        }return;
    }
#endif
    for(i=0;i<gsN;i++)gsCollideOne(c,&gsProps[i]);
}
static void gsUpdate(void){
    int i;for(i=0;i<gsN;i++)if(gsProps[i].broken){GSProp *p=&gsProps[i];if(fabsf(p->vx)+fabsf(p->vz)<.015f){p->vx=p->vz=0;continue;}p->dx=clampf(p->dx+p->vx*DT,-4,4);p->dz=clampf(p->dz+p->vz*DT,-4,4);p->vx*=0.88f;p->vz*=0.88f;}
    for(i=0;i<GS_ROOFS;i++)if(gsRoofs[i].down)gsRoofs[i].fall=clampf(gsRoofs[i].fall+DT*1.7f,0,1);
    for(i=0;i<GS_FX;i++)if(gsFx[i].tick>0)gsFx[i].tick--;
}
/* Drawing section is included separately, after the engine's box renderer. */
#endif
