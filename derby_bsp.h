/* V22 game-only BSP-derived arena runtime. One shared mutable prop array. */
#pragma once
#include "derby_bsp_data.h"
static const DAData *da;
static float daHalfX(void){return da?da->hx*.125f:65.0f;}
static float daHalfZ(void){return da?da->hz*.125f:65.0f;}
static int daRound(void){return da&&da->round;}
/* Cache the cell boundaries and reciprocal sizes once, not per contact query. */
static short daGX[DA_GRID+1],daGZ[DA_GRID+1];
static float daIX[DA_GRID],daIZ[DA_GRID],daSX,daSZ;
/* V25: build one floor mesh per selected arena. No per-frame grid scans or divisions. */
typedef struct {short x0,z0,x1,z1; signed char y[4]; unsigned char mat;} DAFloor;
static DAFloor daFloor[DA_GRID*DA_GRID];
static unsigned short daFloorN;
static int daFlatCell(int i,int j,int h,int m){
    int k=j*(DA_GRID+1)+i;
    return da->mat[j*DA_GRID+i]==m && da->height[k]==h && da->height[k+1]==h && da->height[k+DA_GRID+1]==h && da->height[k+DA_GRID+2]==h;
}
static void daFloorBuild(void){
    unsigned char used[DA_GRID][DA_GRID]={{0}};int i,j,x,z,w,d,h,m,k;
    daFloorN=0;
    for(j=0;j<DA_GRID;j++)for(i=0;i<DA_GRID;i++){
        DAFloor *q;if(used[j][i])continue;
        k=j*(DA_GRID+1)+i;h=da->height[k];m=da->mat[j*DA_GRID+i];w=d=1;
        if(daFlatCell(i,j,h,m)){
            while(w<4&&i+w<DA_GRID&&!used[j][i+w]&&daFlatCell(i+w,j,h,m))w++;
            while(d<4&&j+d<DA_GRID){for(x=i;x<i+w;x++)if(used[j+d][x]||!daFlatCell(x,j+d,h,m))break;if(x<i+w)break;d++;}
        }
        for(z=j;z<j+d;z++)for(x=i;x<i+w;x++)used[z][x]=1;
        q=&daFloor[daFloorN++];q->x0=daGX[i];q->x1=daGX[i+w];q->z0=daGZ[j];q->z1=daGZ[j+d];q->mat=m;
        q->y[0]=da->height[k];q->y[1]=da->height[k+w];q->y[2]=da->height[(j+d)*(DA_GRID+1)+i+w];q->y[3]=da->height[(j+d)*(DA_GRID+1)+i];
    }
}
static int daFlat;
static void daGridInit(void){
    int i;daSX=DA_GRID/(2.0f*da->hx);daSZ=DA_GRID/(2.0f*da->hz);
    for(i=0;i<=DA_GRID;i++){daGX[i]=-da->hx+2*da->hx*i/DA_GRID;daGZ[i]=-da->hz+2*da->hz*i/DA_GRID;}
    for(i=0;i<DA_GRID;i++){daIX[i]=1.0f/(daGX[i+1]-daGX[i]);daIZ[i]=1.0f/(daGZ[i+1]-daGZ[i]);}
}
/* H=5*(.4u^2+.6u^3), zero grade where concrete meets dirt.
   Sampling the smooth surface avoids impulses at sector boundaries. */
static float daGradeY(float r){
    float u=clampf((r-49)*.0625f,0,1);
    return u*u*(2+3*u);
}
static float daHeight(float x,float z){
    int i,j,k;float u,v,h0,h1,h2,h3;
    if(!da||daFlat)return 0;
    x*=8.0f;z*=8.0f;
    if(daRound()&&x*x+z*z>392*392)return daGradeY(sqrtf(x*x+z*z)*.125f);
    i=(int)clampf((x+da->hx)*daSX,0,DA_GRID-1);j=(int)clampf((z+da->hz)*daSZ,0,DA_GRID-1);
    if(i>0&&x<daGX[i])--i;else if(i<DA_GRID-1&&x>daGX[i+1])++i;
    if(j>0&&z<daGZ[j])--j;else if(j<DA_GRID-1&&z>daGZ[j+1])++j;
    u=clampf((x-daGX[i])*daIX[i],0,1);v=clampf((z-daGZ[j])*daIZ[j],0,1);
    k=j*(DA_GRID+1)+i;h0=da->height[k];h1=da->height[k+1];h2=da->height[k+DA_GRID+2];h3=da->height[k+DA_GRID+1];
    return .125f*(u>=v?h0+(h1-h0)*u+(h2-h1)*v:h0+(h3-h0)*v+(h2-h3)*u);
}
static int daNearEdge(float x,float z,float margin){
    if(daRound()){float r=daHalfX()-margin;return x*x+z*z>r*r;}
    return fabsf(x)>daHalfX()-margin || fabsf(z)>daHalfZ()-margin;
}
static void daBuild(int map){
    int i,slot=map<2?map:map-4;
    if(slot<0||slot>=DA_COUNT)slot=0;
    da=&daData[slot];daGridInit();daFlat=(slot==0||slot==1||slot==5);daFloorBuild();gsMall=slot==1;arenaH=fmaxf(daHalfX(),daHalfZ());nobs=0;gsN=gsNext=0;
    memset(gsProps,0,sizeof gsProps);memset(gsRoofs,0,sizeof gsRoofs);memset(gsFx,0,sizeof gsFx);
    for(i=0;i<da->nr&&i<GS_ROOFS;i++){
        const DARoof *r=&da->roof[i];gsRoofs[i]=(GSRoof){r->x*.125f,r->z*.125f,r->hx*.125f,r->hz*.125f,r->h*.125f,0,r->red,0};
    }
    for(i=0;i<da->np;i++){
        const DAProp *p=&da->prop[i];
        gsAdd(p->kind,p->x*.125f,p->z*.125f,fmaxf(.125f,p->hx*.125f),fmaxf(.125f,p->hz*.125f),p->h*.125f,p->group);
    }
    gsGridBuild();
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
        float rr=c->x*c->x+c->z*c->z;if(rr>x*x){float r=sqrtf(rr),nx=c->x/r,nz=c->z/r;c->x*=x/r;c->z*=x/r;daWallHit(c,-nx,-nz);}
    }else{
        if(c->x>x){c->x=x;daWallHit(c,-1,0);}else if(c->x< -x){c->x=-x;daWallHit(c,1,0);}
        if(c->z>z){c->z=z;daWallHit(c,0,-1);}else if(c->z< -z){c->z=-z;daWallHit(c,0,1);}
    }
}
static void daCollide(Car *c){
    int i,ix,iz,iy,rr;if(!da||!c->alive)return;
    ix=(int)(c->x*8);iz=(int)(c->z*8);iy=(int)(c->y*8);rr=(int)(c->cr*8)+2;
    for(i=0;i<da->nw;i++){
        const DAWall *p=&da->wall[i];
        if((ix<p->x0-rr&&ix<p->x1-rr)||(ix>p->x0+rr&&ix>p->x1+rr)||(iz<p->z0-rr&&iz<p->z1-rr)||(iz>p->z0+rr&&iz>p->z1+rr)||iy+10<p->y0||iy>p->y1+1)continue;
        float x=p->x0*.125f,z=p->z0*.125f,x1=p->x1*.125f,z1=p->z1*.125f,dx=x1-x,dz=z1-z;
        float t,l=dx*dx+dz*dz,px,pz,d2,d,nx,nz;
        if(c->y+1.1f<p->y0*.125f||c->y>p->y1*.125f||l<.01f)continue;
        if(c->x<fminf(x,x1)-c->cr||c->x>fmaxf(x,x1)+c->cr||c->z<fminf(z,z1)-c->cr||c->z>fmaxf(z,z1)+c->cr)continue;
        t=clampf(((c->x-x)*dx+(c->z-z)*dz)/l,0,1);px=c->x-x-t*dx;pz=c->z-z-t*dz;d2=px*px+pz*pz;
        if(d2>=c->cr*c->cr)continue;
        if(d2<.00001f){d=0;nx=-dz/sqrtf(l);nz=dx/sqrtf(l);if(c->vx*nx+c->vz*nz>0){nx=-nx;nz=-nz;}}
        else{d=sqrtf(d2);nx=px/d;nz=pz/d;}
        c->x+=nx*(c->cr-d+.015f);c->z+=nz*(c->cr-d+.015f);ix=(int)(c->x*8);iz=(int)(c->z*8);daWallHit(c,nx,nz);
    }
    daBoundary(c);
}
