/* Draw only one arena and reuse the road texture slot, no extra texture allocation. */
#pragma once
#include "derby_bsp_art.h"
static int daTexOn;
static void daTexture(int active){
    u32 old;void *dst;
    if(daTexOn==active)return;
    if(texDefs[TX_ROAD_DIRT].w!=64||texDefs[TX_ROAD_DIRT].h!=64||!texId[TX_ROAD_DIRT])return;
    dst=glGetTexturePointer(texId[TX_ROAD_DIRT]);if(!dst)return;
    DC_FlushRange(active?daAtlas:texDefs[TX_ROAD_DIRT].data,8192);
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
    /* The complete floor stays visible; no range-dependent missing cells. */
    (void)x;(void)z;(void)range;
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
/* Lightweight arena props. One matrix/batch, camera-facing LOD at distance.
 * All nearby collision objects remain visible; structural supports are never budget-cut. */
static void daPropQuad(int m,int x0,int y0,int z0,int x1,int y1,int z1,int x2,int y2,int z2,int x3,int y3,int z3){
    daVert(m,0,1,x0,y0,z0);daVert(m,1,1,x1,y1,z1);daVert(m,1,0,x2,y2,z2);daVert(m,0,0,x3,y3,z3);
}
static void daPropBox(int x,int z,int y,int hx,int hz,int h,int m,int near){
    int xx,zz;
    if(hx<1)hx=1;if(hz<1)hz=1;if(h<1)h=1;
    xx=(camXi*8>=x)?x+hx:x-hx;zz=(camZi*8>=z)?z+hz:z-hz;
    daColor(m,238);
    if(near){
        daPropQuad(m,x-hx,y,zz,x+hx,y,zz,x+hx,y+h,zz,x-hx,y+h,zz);
        daColor(m,200);daPropQuad(m,xx,y,z-hz,xx,y,z+hz,xx,y+h,z+hz,xx,y+h,z-hz);
        daColor(m,255);daPropQuad(m,x-hx,y+h,z-hz,x+hx,y+h,z-hz,x+hx,y+h,z+hz,x-hx,y+h,z+hz);
    }else{
        int w=hx>hz?hx:hz,dx=(w*camRxi)>>12,dz=(w*camRzi)>>12;
        daPropQuad(m,x-dx,y,z-dz,x+dx,y,z+dz,x+dx,y+h,z+dz,x-dx,y+h,z-dz);
    }
}
static void daDrawPropsBatch(void){
    int i;static const unsigned char mat[]={11,1,8,7,10,8,11,8,8,4,14,8,2,12,7};
    useTex(daTexOn?TX_ROAD_DIRT:TX_WHITE);glPushMatrix();mtxS(inttof32(32),inttof32(32),inttof32(32));glBegin(QUADS_MODE);
    for(i=0;i<gsN;i++){
        const GSProp *p=&gsProps[i];int x=(int)((p->x+p->dx)*8),z=(int)((p->z+p->dz)*8),dx=iabs(x/8-camXi),dz=iabs(z/8-camZi),near=dx<=24&&dz<=24;
        int structural=p->kind==GS_POST&&p->group>0&&p->group<=GS_ROOFS&&!p->broken;
        int y,h=(int)(p->h*8),hx=(int)(p->hx*8),hz=(int)(p->hz*8),m=p->kind<sizeof mat?mat[p->kind]:5;
        if(!structural&&(dx>72||dz>72||!inView(x/8,z/8,5)))continue;
        if(structural){const GSRoof *r=&gsRoofs[p->group-1];if(!gsVisible(r->x,r->z,r->hx+r->hz))continue;near=1;}
        y=(int)(p->baseY*8);
        if(p->broken){if(!near)continue;y=(int)(gsBaseY(x*.125f,z*.125f)*8);h=2;hx=hx>1?hx:1;hz=hz>1?hz:1;}
        else if(structural){const GSRoof *r=&gsRoofs[p->group-1];h=(int)((gsBaseY(r->x,r->z)+r->h-p->baseY)*8);}
        daPropBox(x,z,y,hx,hz,h,m,near);
        if(!p->broken&&near&&p->kind==GS_LAMP)daPropBox(x+5,z,y+h-2,7,2,2,11,1);
        if(!p->broken&&near&&(p->kind==GS_SIGN||p->kind==GS_BILLBOARD))daPropBox(x,z,y+h-8,hx+5,1,8,14,1);
    }
    glEnd();glPopMatrix(1);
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
    /* Whole static shells are bounded at generation time. No partial-building budget. */
    for(i=0;i<da->nt;i++){
        const DATri *t=&da->tri[i];
        daColor(t->mat,218);
        for(k=0;k<4;k++)daVert(t->mat,(k==1||k==2),(k>=2),t->p[k*3],t->p[k*3+1],t->p[k*3+2]);
    }
    glEnd();glPopMatrix(1);
    daDrawPropsBatch();
    gsBudget=256;
    for(i=0;i<da->nr&&i<GS_ROOFS;i++){
        GSRoof *r=&gsRoofs[i];float y=r->h*(1-r->fall)+.35f*r->fall;
        if(!gsVisible(r->x,r->z,r->hx+r->hz))continue;
        y+=gsBaseY(r->x,r->z);
        gsPropYOffset=0;
        if(r->red)gsFuelRoof(r->x,y,r->z,r->hx,r->hz);
        else if(gsMall){gsBox(r->x,y,r->z,r->hx,.13f,r->hz,133,156,158,TX_WHITE);}
        else gsMetalRoof(r->x,y,r->z,r->hx,r->hz,.55f);
        gsPropYOffset=0;
    }
    /* Props are already drawn in the shared batch above. */
}
