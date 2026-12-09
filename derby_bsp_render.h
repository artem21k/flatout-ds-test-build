/* Draw only one arena and reuse the road texture slot, no extra texture allocation. */
#pragma once
#include "derby_bsp_art.h"
static int daTexOn;
static void daTexture(int active){
    u32 old;void *dst;
    if(daTexOn==active)return;
    if(texDefs[TX_ROAD_DIRT].w!=64||texDefs[TX_ROAD_DIRT].h!=64||!texId[TX_ROAD_DIRT])return;
    dst=glGetTexturePointer(texId[TX_ROAD_DIRT]);if(!dst)return;
    old=vramSetPrimaryBanks(VRAM_A_LCD,VRAM_B_LCD,VRAM_C_LCD,VRAM_D_LCD);
    dmaCopy(active?daAtlas:texDefs[TX_ROAD_DIRT].data,dst,8192);
    vramRestorePrimaryBanks(old);curTex=-1;daTexOn=active;
}
static const unsigned char daFlatCol[16][3]={{164,147,116},{116,116,112},{103,139,65},{171,126,69},{112,144,164},{169,161,146},{99,91,85},{161,138,110},{126,108,90},{165,167,162},{126,78,55},{222,191,76},{176,158,135},{141,142,131},{144,98,63},{143,142,130}};
static void daColor(int m,int shade){
    if(daTexOn)glColor3b(shade,shade,shade);
    else glColor3b(daFlatCol[m][0]*shade/255,daFlatCol[m][1]*shade/255,daFlatCol[m][2]*shade/255);
}
static void daVert(int m,int u,int v,int x,int y,int z){
    if(daTexOn)tv((m&3)*256+8+u*240,(m>>2)*256+8+v*240,x*16,y*16,z*16);
    else tv(8,8,x*16,y*16,z*16);
}
static int daGroundPatch(int i,int j,int step,int range){
    int x0=-da->hx+2*da->hx*i/DA_GRID,x1=-da->hx+2*da->hx*(i+step)/DA_GRID;
    int z0=-da->hz+2*da->hz*j/DA_GRID,z1=-da->hz+2*da->hz*(j+step)/DA_GRID;
    int x=(x0+x1)/16,z=(z0+z1)/16,h=j*(DA_GRID+1)+i;
    int y0=da->height[h],y1=da->height[h+step],y2=da->height[h+step*(DA_GRID+2)],y3=da->height[h+step*(DA_GRID+1)];
    int m=da->mat[j*DA_GRID+i];
    if(iabs(x-camXi)>range||iabs(z-camZi)>range||!inView(x,z,step*10))return 0;
    if(daRound()&&x*x+z*z>(daHalfX()+step*5)*(daHalfX()+step*5))return 0;
    daColor(m,255);
    if(y0+y2==y1+y3){daVert(m,0,0,x0,y0,z0);daVert(m,1,0,x1,y1,z0);daVert(m,1,1,x1,y2,z1);daVert(m,0,1,x0,y3,z1);return 1;}
    daVert(m,0,0,x0,y0,z0);daVert(m,1,0,x1,y1,z0);daVert(m,1,1,x1,y2,z1);daVert(m,1,1,x1,y2,z1);
    daVert(m,0,0,x0,y0,z0);daVert(m,1,1,x1,y2,z1);daVert(m,0,1,x0,y3,z1);daVert(m,0,1,x0,y3,z1);return 2;
}
static int daCanMerge(int i,int j){
    int a,b,h=da->height[j*(DA_GRID+1)+i],m=da->mat[j*DA_GRID+i];
    /* Exact flat/same-material 2x2 patch only; shared edge has no crack. */
    for(b=0;b<3;b++)for(a=0;a<3;a++)if(da->height[(j+b)*(DA_GRID+1)+i+a]!=h)return 0;
    for(b=0;b<2;b++)for(a=0;a<2;a++)if(da->mat[(j+b)*DA_GRID+i+a]!=m)return 0;
    return 1;
}
static void daDrawArena(void){
    int i,j,k,a,b,budget,ground=0,range=perfLevel>=2?58:78;
    if(!da)return;
    useTex(daTexOn?TX_ROAD_DIRT:TX_WHITE);
    glPushMatrix();mtxS(inttof32(32),inttof32(32),inttof32(32));glBegin(QUADS_MODE);
    for(j=0;j<DA_GRID;j+=2)for(i=0;i<DA_GRID;i+=2){
        if(daCanMerge(i,j))ground+=daGroundPatch(i,j,2,range+8);
        else for(b=0;b<2;b++)for(a=0;a<2;a++)ground+=daGroundPatch(i+a,j+b,1,range);
    }
    /* Keep the foreground terrain first, limit static geometry according to load. */
    budget=perfLevel>=2?145:230;
    if(budget>470-ground)budget=470-ground;
    if(budget<40)budget=40;
    for(i=0;i<da->nt&&budget>0;i++){
        const DATri *t=&da->tri[i];int x=(t->p[0]+t->p[3]+t->p[6])/24,z=(t->p[2]+t->p[5]+t->p[8])/24;
        int span=(iabs(t->p[0]-t->p[3])+iabs(t->p[0]-t->p[6])+iabs(t->p[2]-t->p[5])+iabs(t->p[2]-t->p[8]))/8;
        if(iabs(x-camXi)>range+span||iabs(z-camZi)>range+span||!inView(x,z,span+8))continue;
        daColor(t->mat,218);--budget;
        for(k=0;k<3;k++)daVert(t->mat,k==1,k==2,t->p[k*3],t->p[k*3+1],t->p[k*3+2]);
        daVert(t->mat,0,1,t->p[6],t->p[7],t->p[8]);
    }
    glEnd();glPopMatrix(1);
    gsBudget=90-perfLevel*8;
    for(i=0;i<da->nr&&i<GS_ROOFS;i++){
        GSRoof *r=&gsRoofs[i];float y=r->h*(1-r->fall)+.35f*r->fall;
        if(!gsVisible(r->x,r->z,r->hx+r->hz))continue;
        if(r->red)gsFuelRoof(r->x,y,r->z,r->hx,r->hz);
        else if(gsMall){gsPropYOffset=daHeight(r->x,r->z);gsBox(r->x,y,r->z,r->hx,.13f,r->hz,133,156,158,TX_WHITE);gsPropYOffset=0;}
        else gsMetalRoof(r->x,y,r->z,r->hx,r->hz,.55f);
    }
    gsPropBudget=160;gsDrawProps();
}
