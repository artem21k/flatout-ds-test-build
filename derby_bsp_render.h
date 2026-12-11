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
static void daDrawFloor(void){
    int i;
    for(i=0;i<daFloorN;i++){
        const DAFloor *q=&daFloor[i];int x0=q->x0,x1=q->x1,z0=q->z0,z1=q->z1,m=q->mat;
        int y0=q->y[0],y1=q->y[1],y2=q->y[2],y3=q->y[3];
        int cx=(x0+x1)/16,cz=(z0+z1)/16,marg=(x1-x0+z1-z0)/16+6;
        int range=perfLevel>=2?60:84;
        if(iabs(cx-camXi)>range+marg||iabs(cz-camZi)>range+marg||!inView(cx,cz,marg))continue;
        daColor(m,255);
        daVert(m,0,0,x0,y0,z0);daVert(m,1,0,x1,y1,z0);daVert(m,1,1,x1,y2,z1);
        if(y0+y2==y1+y3)daVert(m,0,1,x0,y3,z1);
        else {daVert(m,1,1,x1,y2,z1);daVert(m,0,0,x0,y0,z0);daVert(m,1,1,x1,y2,z1);daVert(m,0,1,x0,y3,z1);daVert(m,0,1,x0,y3,z1);}
    }
}
/* Conservative per-face frustum rejection, includes entire face extent. */
static int daFaceVisible(const DATri *t){
    int k,x0=t->p[0],x1=x0,z0=t->p[2],z1=z0,x,z,m;
    for(k=1;k<4;k++){x=t->p[k*3];z=t->p[k*3+2];if(x<x0)x0=x;if(x>x1)x1=x;if(z<z0)z0=z;if(z>z1)z1=z;}
    x=(x0+x1)/16;z=(z0+z1)/16;m=(x1-x0+z1-z0)/16+4;
    return iabs(x-camXi)<=80+m&&iabs(z-camZi)<=80+m&&inView(x,z,m);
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
        const GSProp *p=&gsProps[i];const DAProp *src=&da->prop[i];int x=p->broken?(int)((p->x+p->dx)*8):src->x,z=p->broken?(int)((p->z+p->dz)*8):src->z,dx=iabs(x/8-camXi),dz=iabs(z/8-camZi),near=dx<=14&&dz<=14;
        int structural=p->kind==GS_POST&&p->group>0&&p->group<=GS_ROOFS&&!p->broken;
        int y,h=src->h,hx=src->hx,hz=src->hz,m=p->kind<sizeof mat?mat[p->kind]:5;
        if(!structural&&(dx>(perfLevel>=2?42:60)||dz>(perfLevel>=2?42:60)||!inView(x/8,z/8,5)))continue;
        if(structural){const GSRoof *r=&gsRoofs[p->group-1];if(!gsVisible(r->x,r->z,r->hx+r->hz))continue;near=1;}
        y=(int)(p->baseY*8);
        if(!p->broken&&p->kind==GS_POST&&da==&daData[5]&&src->h>=100)near=1;
        if(!p->broken&&p->kind==GS_GLASS){
            daColor(4,235);
            if(hx>=hz)daPropQuad(4,x-hx,y,z,x+hx,y,z,x+hx,y+h,z,x-hx,y+h,z);
            else daPropQuad(4,x,y,z-hz,x,y,z+hz,x,y+h,z+hz,x,y+h,z-hz);
            continue;
        }
        if(p->broken){if(!near)continue;y=(int)(gsBaseY(x*.125f,z*.125f)*8);h=2;hx=hx>1?hx:1;hz=hz>1?hz:1;}
        else if(structural){const GSRoof *r=&gsRoofs[p->group-1];h=(int)((gsBaseY(r->x,r->z)+r->h-p->baseY)*8);}
        daPropBox(x,z,y,hx,hz,h,m,near);
        if(!p->broken&&near&&p->kind==GS_LAMP)daPropBox(x+5,z,y+h-2,7,2,2,11,1);
        if(!p->broken&&near&&(p->kind==GS_SIGN||p->kind==GS_BILLBOARD))daPropBox(x,z,y+h-8,hx+5,1,8,14,1);
    }
    glEnd();glPopMatrix(1);
}
/* V28: the 3 flat arenas use concrete; Bowl fences sit at the crest, never in front of the banking. */
static int daEdgeVisible(int x0,int z0,int x1,int z1){
    int x=(x0+x1)/16,z=(z0+z1)/16,m=(iabs(x1-x0)+iabs(z1-z0))/16+4;
    return iabs(x-camXi)<=70+m&&iabs(z-camZi)<=70+m&&inView(x,z,m);
}
static void daConcreteSegment(int x0,int z0,int x1,int z1){
    if(!daEdgeVisible(x0,z0,x1,z1))return;
    daColor(5,235);daPropQuad(5,x0,0,z0,x1,0,z1,x1,26,z1,x0,26,z0);
}
static void daDrawFence(void){
    int i;
    if(daRound())return;
    for(i=0;i<6;i++){
        int x0=-da->hx+2*da->hx*i/6,x1=-da->hx+2*da->hx*(i+1)/6,z0=-da->hz+2*da->hz*i/6,z1=-da->hz+2*da->hz*(i+1)/6;
        daConcreteSegment(x0,-da->hz,x1,-da->hz);daConcreteSegment(x0,da->hz,x1,da->hz);
        daConcreteSegment(-da->hx,z0,-da->hx,z1);daConcreteSegment(da->hx,z0,da->hx,z1);
    }
}
/* Reuse the exact Harvest chain-link atlas, no new VRAM. Fixed collision is daBoundary. */
static void daDrawBowlMesh(void){
    int i,k,u0,u1,vb,vt;
    static const short cx[25]={256,247,222,181,128,66,0,-66,-128,-181,-222,-247,-256,-247,-222,-181,-128,-66,0,66,128,181,222,247,256};
    static const short cz[25]={0,66,128,181,222,247,256,247,222,181,128,66,0,-66,-128,-181,-222,-247,-256,-247,-222,-181,-128,-66,0};
    if(!daRound()||fmTexId<0)return;
    glBindTexture(0,fmTexId);curTex=-2;fmUV(FL_MET,0,&u0,&u1,&vb,&vt);
    glPushMatrix();mtxS(inttof32(32),inttof32(32),inttof32(32));glBegin(QUADS_MODE);glColor3b(255,255,255);
    for(i=0;i<24;i++){
        int x0=da->hx*cx[i]/256,z0=da->hz*cz[i]/256,x1=da->hx*cx[i+1]/256,z1=da->hz*cz[i+1]/256;
        if(!daEdgeVisible(x0,z0,x1,z1))continue;
        for(k=0;k<3;k++){
            int a=x0+(x1-x0)*k/3,b=z0+(z1-z0)*k/3,c=x0+(x1-x0)*(k+1)/3,d=z0+(z1-z0)*(k+1)/3;
            int y0=(int)(daHeight(a*.125f,b*.125f)*8),y1=(int)(daHeight(c*.125f,d*.125f)*8);
            tv(u0,vb,a*16,y0*16,b*16);tv(u1,vb,c*16,y1*16,d*16);
            tv(u1,vt,c*16,(y1+20)*16,d*16);tv(u0,vt,a*16,(y0+20)*16,b*16);
        }
    }
    glEnd();glPopMatrix(1);curTex=-1;
}
static void daDrawArena(void){
    int i,k;
    if(!da)return;
    useTex(daTexOn?TX_ROAD_DIRT:TX_WHITE);
    glPushMatrix();mtxS(inttof32(32),inttof32(32),inttof32(32));glBegin(QUADS_MODE);
    daDrawFloor();
    daDrawFence();
    /* Whole static shells are bounded at generation time. No partial-building budget. */
    for(i=0;i<da->nt;i++){
        const DATri *t=&da->tri[i];
        if(!daFaceVisible(t))continue;
        daColor(t->mat,218);
        for(k=0;k<4;k++)daVert(t->mat,(k==1||k==2),(k>=2),t->p[k*3],t->p[k*3+1],t->p[k*3+2]);
    }
    glEnd();glPopMatrix(1);
    daDrawBowlMesh();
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
