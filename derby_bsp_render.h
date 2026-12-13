/* Draw only one arena and reuse the road texture slot, no extra texture allocation. */
#pragma once
#include "derby_bsp_art.h"
static int daTexOn;
static void daTexture(int active){
    int id[]={TX_ROAD_DIRT,TX_PILLAR,TX_WALL};
    int m=mapId<2?mapId:mapId==6?2:mapId==9?4:3;
    const unsigned short *src[]={daAtlas,daSurfaces+m*1024,daMarket};
    if(!active&&!daTexOn)return;
    u32 old=vramSetPrimaryBanks(VRAM_A_LCD,VRAM_B_LCD,VRAM_C_LCD,VRAM_D_LCD);
    for(int i=0;i<3;i++){
        int t=id[i],size=texDefs[t].w*texDefs[t].h*2;
        const void *p=active?src[i]:texDefs[t].data;
        DC_FlushRange(p,size);dmaCopy(p,glGetTexturePointer(texId[t]),size);
    }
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
static void daFloorV(int x,int y,int z){tv(x*8,z*8,x*16,y*16,z*16);}
static const short cx[49]={4096,4061,3956,3784,3547,3250,2896,2493,2048,1567,1060,535,0,-535,-1060,-1567,-2048,-2493,-2896,-3250,-3547,-3784,-3956,-4061,-4096,-4061,-3956,-3784,-3547,-3250,-2896,-2493,-2048,-1567,-1060,-535,0,535,1060,1567,2048,2493,2896,3250,3547,3784,3956,4061,4096};
static const short cz[49]={0,535,1060,1567,2048,2493,2896,3250,3547,3784,3956,4061,4096,4061,3956,3784,3547,3250,2896,2493,2048,1567,1060,535,0,-535,-1060,-1567,-2048,-2493,-2896,-3250,-3547,-3784,-3956,-4061,-4096,-4061,-3956,-3784,-3547,-3250,-2896,-2493,-2048,-1567,-1060,-535,0};
static void daBanks(void){
    static const short radius[]={392,420,446,469,489,505,520};
    static const unsigned char height[]={0,1,5,11,20,29,40};
    useTex(TX_SAND);glBegin(QUADS_MODE);
    for(int i=0;i<48;i++){
        if(!inView(cx[i]*57/4096,cz[i]*57/4096,16))continue;
        for(int k=0;k<6;k++){
            int light=255-8*k;
            glColor3b(light-12,light-2,255);
            for(int j=0;j<4;j++){
                int a=i+(j==1||j==2),n=k+(j>=2);
                int r=radius[n];
                tv(a==i?0:1024,(r-392)*16,cx[a]*r/256,height[n]*16+2,cz[a]*r/256);
            }
        }
    }
    glEnd();
}
static void daDrawFloor(void){
    int i;
    for(i=0;i<daFloorN;i++){
        const DAFloor *q=&daFloor[i];int x0=q->x0,x1=q->x1,z0=q->z0,z1=q->z1,m=q->mat;
        int y0=q->y[0],y1=q->y[1],y2=q->y[2],y3=q->y[3];
        int cx=(x0+x1)/16,cz=(z0+z1)/16,marg=(x1-x0+z1-z0)/16+6;
        int range=136;
        if(iabs(cx-camXi)>range+marg||iabs(cz-camZi)>range+marg||!inView(cx,cz,marg))continue;
        if(mapId==8){
            int light=228+(y0+y1+y2+y3)/6;
            glColor3b(light,light,light-5);
        }else if(daRound()&&m==4)glColor3b(177,185,182);
        else if(mapId==0&&m==0)glColor3b(210,198,180);
        
        else glColor3b(255,255,255);
        daFloorV(x0,y0,z0);daFloorV(x1,y1,z0);daFloorV(x1,y2,z1);
        if(y0+y2==y1+y3)daFloorV(x0,y3,z1);
        else {daFloorV(x1,y2,z1);daFloorV(x0,y0,z0);daFloorV(x1,y2,z1);daFloorV(x0,y3,z1);daFloorV(x0,y3,z1);}
    }
}
/* Conservative per-face frustum rejection, includes entire face extent. */
static int daFaceVisible(const DATri *t){
    int k,x0=t->p[0],x1=x0,z0=t->p[2],z1=z0,x,z,m;
    for(k=1;k<4;k++){x=t->p[k*3];z=t->p[k*3+2];if(x<x0)x0=x;if(x>x1)x1=x;if(z<z0)z0=z;if(z>z1)z1=z;}
    x=(x0+x1)/16;z=(z0+z1)/16;m=(x1-x0+z1-z0)/16+4;
    return iabs(x-camXi)<=151+m&&iabs(z-camZi)<=151+m&&inView(x,z,m);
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
        if(!structural&&p->kind!=GS_GLASS&&(dx>(perfLevel>=2?42:60)||dz>(perfLevel>=2?42:60)||!inView(x/8,z/8,5)))continue;
        if(structural){const GSRoof *r=&gsRoofs[p->group-1];if(!inView((int)r->x,(int)r->z,(int)(r->hx+r->hz+4)))continue;near=1;}
        y=(int)(p->baseY*8);
        if(!p->broken&&p->kind==GS_POST){
            if(da==&daData[5]&&src->h>=100)near=1;
            if(mapId==0&&p->group<=3)m=8;
            else m=5;
        }
        if(p->kind==GS_RAIL&&!p->broken){near=dx<26&&dz<26;m=5;}
        if(!p->broken&&p->kind==GS_GLASS){
            daColor(4,235);
            if(hx>=hz)daPropQuad(4,x-hx,y,z,x+hx,y,z,x+hx,y+h,z,x-hx,y+h,z);
            else daPropQuad(4,x,y,z-hz,x,y,z+hz,x,y+h,z+hz,x,y+h,z-hz);
            continue;
        }
        if(p->broken){if(!near)continue;y=(int)(gsBaseY(x*.125f,z*.125f)*8);h=2;hx=hx>1?hx:1;hz=hz>1?hz:1;}
        else if(structural){const GSRoof *r=&gsRoofs[p->group-1];h=(int)((gsBaseY(r->x,r->z)+r->h-p->baseY)*8);}
        daPropBox(x,z,y,hx,hz,h,m,near);
        if(!p->broken&&near&&p->kind==GS_PUMP)daPropBox(x,z,y+h,hx+1,hz+1,2,11,1);
        if(!p->broken&&near&&p->kind==GS_CART)daPropBox(x,z,y+h,hx+1,hz+1,1,8,1);
        if(!p->broken&&near&&p->kind==GS_LAMP)daPropBox(x+5,z,y+h-2,7,2,2,11,1);
        if(!p->broken&&near&&(p->kind==GS_SIGN||p->kind==GS_BILLBOARD))daPropBox(x,z,y+h-8,hx+5,1,8,14,1);
    }
    glEnd();glPopMatrix(1);
}
/* V28: the 3 flat arenas use concrete; Bowl fences sit at the crest, never in front of the banking. */
static int daEdgeVisible(int x0,int z0,int x1,int z1){
    int x=(x0+x1)/16,z=(z0+z1)/16,m=(iabs(x1-x0)+iabs(z1-z0))/16+4;
    return iabs(x-camXi)<=124+m&&iabs(z-camZi)<=124+m&&inView(x,z,m);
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
    if(!daRound()||fmTexId<0)return;
    glPushMatrix();mtxS(inttof32(32),inttof32(32),inttof32(32));
    for(k=0;k<2;k++){
        if(!k)useTex(TX_WHITE);
        else {glBindTexture(0,fmTexId);curTex=-2;fmUV(FL_MET,0,&u0,&u1,&vb,&vt);}
        glBegin(QUADS_MODE);
        for(i=0;i<48;i++){
            int x0=cx[i]*520/256,z0=cz[i]*520/256,x1=cx[i+1]*520/256,z1=cz[i+1]*520/256;
            if(!daEdgeVisible(x0/16,z0/16,x1/16,z1/16))continue;
            if(!k){
                for(int t=0;t<3;t++){
                    int a=x0+(x1-x0)*t/3,b=z0+(z1-z0)*t/3,c=x0+(x1-x0)*(t+1)/3,d=z0+(z1-z0)*(t+1)/3;
                    if((i+t)&1)glColor3b(156,66,42);else glColor3b(214,184,91);
                    tv(8,8,a,633,b);tv(8,8,c,633,d);tv(8,8,c,724,d);tv(8,8,a,724,b);
                }
            }else{
                glColor3b(235,223,201);
                tv(u0,vb,x0,724,z0);tv(u1,vb,x1,724,z1);
                tv(u1,vt,x1,1024,z1);tv(u0,vt,x0,1024,z0);
            }
        }
        if(!k)glEnd();
    }
    glEnd();glPopMatrix(1);curTex=-1;
}
/* World coordinates in eighths of a metre, identical to the collision grid. */
static void daMark(int x,int z,int w,int d,int r,int g,int b){
    if(!inView(x/8,z/8,(w+d)/8+2))return;
    glColor3b(r,g,b);
    tv(0,0,x*16,6,z*16);tv(0,0,(x+w)*16,6,z*16);
    tv(0,0,(x+w)*16,6,(z+d)*16);tv(0,0,x*16,6,(z+d)*16);
}
static void daDetails(void){
    if(daRound())return;
    useTex(TX_WHITE);glBegin(QUADS_MODE);
    if(gsMall){
        for(int a=-1;a<=1;a+=2)for(int i=-380;i<=340;i+=48)daMark(a<0?-433:308,i,125,3,226,211,162);
        for(int i=-355;i<=300;i+=78)daMark(-2,i,4,34,222,186,82);
        for(int i=-70;i<=70;i+=20)daMark(i,337,11,42,221,217,191);
    }else if(mapId==0){
        for(int i=0;i<3;i++){
            int x=da->roof[i].x;
            for(int a=-1;a<=1;a+=2)daMark(x+44*a,296,3,182,233,202,122);
        }
    }else{
        for(int i=-480;i<480;i+=120)daMark(i,-478,65,5,236,172,51);
        for(int i=-384;i<410;i+=96)daMark(-545,i,5,49,236,172,51);
    }
    glEnd();
    if(!gsMall)return;
    /* Single American Market frontage. Upper sign split along original texture seams. */
    useTex(TX_WALL);glBegin(QUADS_MODE);glColor3b(255,255,255);
    /* BSP frontage panels use (0..128), (18..61), (8..96) in that order.
       Two signs, one on each side of the recessed entrance. */
    const int edge[]={0,105,140,212};
    for(int side=-1;side<=1;side+=2)for(int j=0;j<3;j++){
        int x=side*176+106-edge[j],x1=side*176+106-edge[j+1],v=160*j+8;
        tv(8,v,x*16,72*16,415*16);tv(1016,v,x1*16,72*16,415*16);
        tv(1016,v+144,x1*16,42*16,415*16);tv(8,v+144,x*16,42*16,415*16);
    }
    glEnd();
}
static void daDrawArena(void){
    int i,k;
    if(!da)return;
    useTex(daTexOn?TX_ROAD_DIRT:TX_WHITE);
    glPushMatrix();mtxS(inttof32(32),inttof32(32),inttof32(32));useTex(TX_PILLAR);glBegin(QUADS_MODE);
    daDrawFloor();glEnd();
    if(daRound())daBanks();
    daDetails();useTex(TX_ROAD_DIRT);glBegin(QUADS_MODE);
    daDrawFence();
    /* Whole static shells are bounded at generation time. No partial-building budget. */
    for(i=0;i<da->nt;i++){
        const DATri *t=&da->tri[i];
        if(!daFaceVisible(t))continue;
        if(daRound()&&t->mat==7){
            daColor(7,250);
            for(k=0;k<4;k++)daVert(7,k==1||k==2,k>=2,t->p[k*3],t->p[k*3+1],t->p[k*3+2]);
            continue;
        }
        daColor(t->mat,246);
        for(k=0;k<4;k++)daVert(t->mat,(k==1||k==2),(k<2),t->p[k*3],t->p[k*3+1],t->p[k*3+2]);
    }
    glEnd();glPopMatrix(1);
    daDrawBowlMesh();
    daDrawPropsBatch();
    gsBudget=256;
    for(i=0;i<da->nr&&i<GS_ROOFS;i++){
        GSRoof *r=&gsRoofs[i];float y=r->h-(r->h-.22f)*r->fall*r->fall;
        if(!inView((int)r->x,(int)r->z,(int)(r->hx+r->hz+4)))continue;
        y+=gsBaseY(r->x,r->z);
        gsPropYOffset=0;
        if(r->red)gsFuelRoof(r->x,y,r->z,r->hx,r->hz);
        else if(gsMall){gsBox(r->x,y,r->z,r->hx,.13f,r->hz,133,156,158,TX_WHITE);}
        else gsMetalRoof(r->x,y,r->z,r->hx,r->hz,.55f);
        gsPropYOffset=0;
    }
    /* Props are already drawn in the shared batch above. */
}
