/* V22 game-only BSP-derived arena runtime. One shared mutable prop array. */
#pragma once
#include "derby_bsp_data.h"
static const DAData *da;
static float daHalfX(void){return da?da->hx*.125f:65.0f;}
static float daHalfZ(void){return da?da->hz*.125f:65.0f;}
static int daRound(void){return da&&da->round;}
static float daHeight(float x,float z){
    int i,j;float u,v,h0,h1,h2,h3;
    if(!da)return 0;
    u=clampf((x/daHalfX()+1)*(.5f*DA_GRID),0,DA_GRID-.0001f);
    v=clampf((z/daHalfZ()+1)*(.5f*DA_GRID),0,DA_GRID-.0001f);
    i=(int)u;j=(int)v;
    {int a=-da->hx+2*da->hx*i/DA_GRID,b=-da->hx+2*da->hx*(i+1)/DA_GRID;
     int c=-da->hz+2*da->hz*j/DA_GRID,d=-da->hz+2*da->hz*(j+1)/DA_GRID;
     if(x*8<a&&i>0){--i;b=a;a=-da->hx+2*da->hx*i/DA_GRID;}
     else if(x*8>b&&i<DA_GRID-1){++i;a=b;b=-da->hx+2*da->hx*(i+1)/DA_GRID;}
     if(z*8<c&&j>0){--j;d=c;c=-da->hz+2*da->hz*j/DA_GRID;}
     else if(z*8>d&&j<DA_GRID-1){++j;c=d;d=-da->hz+2*da->hz*(j+1)/DA_GRID;}
     u=clampf((x*8-a)/(b-a),0,1);v=clampf((z*8-c)/(d-c),0,1);
    }
    h0=da->height[j*(DA_GRID+1)+i]*.125f;h1=da->height[j*(DA_GRID+1)+i+1]*.125f;
    h2=da->height[(j+1)*(DA_GRID+1)+i+1]*.125f;h3=da->height[(j+1)*(DA_GRID+1)+i]*.125f;
    return u>=v?h0+(h1-h0)*u+(h2-h1)*v:h0+(h3-h0)*v+(h2-h3)*u;
}
static int daNearEdge(float x,float z,float margin){
    if(daRound()){float r=daHalfX()-margin;return x*x+z*z>r*r;}
    return fabsf(x)>daHalfX()-margin || fabsf(z)>daHalfZ()-margin;
}
static void daBuild(int map){
    int i,slot=map<2?map:map-4;
    if(slot<0||slot>=DA_COUNT)slot=0;
    da=&daData[slot];gsMall=slot==1;arenaH=fmaxf(daHalfX(),daHalfZ());nobs=0;gsN=gsNext=0;
    memset(gsProps,0,sizeof gsProps);memset(gsRoofs,0,sizeof gsRoofs);memset(gsFx,0,sizeof gsFx);
    for(i=0;i<da->nr&&i<GS_ROOFS;i++){
        const DARoof *r=&da->roof[i];gsRoofs[i]=(GSRoof){r->x*.125f,r->z*.125f,r->hx*.125f,r->hz*.125f,r->h*.125f,0,r->red,0};
    }
    for(i=0;i<da->np;i++){
        const DAProp *p=&da->prop[i];
        gsAdd(p->kind,p->x*.125f,p->z*.125f,fmaxf(.125f,p->hx*.125f),fmaxf(.125f,p->hz*.125f),p->h*.125f,p->group);
    }
}
static void daSpawn(Car *c,int k){
    const DASpawn *p=&da->spawn[k&7];float x=p->x*.125f,z=p->z*.125f;
    /* The BSP player starts include some points outside the simplified boundary. */
    if(daRound()){float r=daHalfX()-3.0f,d=sqrtf(x*x+z*z);if(d>r){x*=r/d;z*=r/d;}}
    else {x=clampf(x,-daHalfX()+3.0f,daHalfX()-3.0f);z=clampf(z,-daHalfZ()+3.0f,daHalfZ()-3.0f);}
    initCar(c,k,x,z,p->angle*.001f);c->y=c->gy=c->gyPrev=daHeight(x,z);c->gyInit=1;
}
static void daWallHit(Car *c,float nx,float nz){
    float vn=c->vx*nx+c->vz*nz;
    if(vn<0){c->vx-=1.22f*vn*nx;c->vz-=1.22f*vn*nz;hitSrc=SRC_WALL;hitFx(c,fmaxf(0,(-vn-4)*.30f),-nx,-nz);}
}
static void daBoundary(Car *c){
    if(!da||!c->alive)return;
    float x=daHalfX()-c->cr,z=daHalfZ()-c->cr;
    if(daRound()){
        float d2=c->x*c->x+c->z*c->z;if(d2>x*x){float d=sqrtf(d2),nx=c->x/d,nz=c->z/d;c->x=nx*x;c->z=nz*x;daWallHit(c,-nx,-nz);}
    }else{
        if(c->x>x){c->x=x;daWallHit(c,-1,0);}else if(c->x< -x){c->x=-x;daWallHit(c,1,0);}
        if(c->z>z){c->z=z;daWallHit(c,0,-1);}else if(c->z< -z){c->z=-z;daWallHit(c,0,1);}
    }
}
static void daCollide(Car *c){
    int i;if(!da||!c->alive)return;
    for(i=0;i<da->nw;i++){
        const DAWall *p=&da->wall[i];float x=p->x0*.125f,z=p->z0*.125f,x1=p->x1*.125f,z1=p->z1*.125f,dx=x1-x,dz=z1-z;
        float t,l=dx*dx+dz*dz,px,pz,d2,d,nx,nz;
        if(c->y+1.1f<p->y0*.125f||c->y>p->y1*.125f||l<.01f)continue;
        if(c->x<fminf(x,x1)-c->cr||c->x>fmaxf(x,x1)+c->cr||c->z<fminf(z,z1)-c->cr||c->z>fmaxf(z,z1)+c->cr)continue;
        t=clampf(((c->x-x)*dx+(c->z-z)*dz)/l,0,1);px=c->x-x-t*dx;pz=c->z-z-t*dz;d2=px*px+pz*pz;
        if(d2>=c->cr*c->cr)continue;
        if(d2<.00001f){d=0;nx=-dz/sqrtf(l);nz=dx/sqrtf(l);if(c->vx*nx+c->vz*nz>0){nx=-nx;nz=-nz;}}
        else{d=sqrtf(d2);nx=px/d;nz=pz/d;}
        c->x+=nx*(c->cr-d+.015f);c->z+=nz*(c->cr-d+.015f);daWallHit(c,nx,nz);
    }
    daBoundary(c);
}
