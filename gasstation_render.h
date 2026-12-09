#ifndef GASSTATION_RENDER_H
#define GASSTATION_RENDER_H
#include "gasstation_art.h"
#include "roof_metal.h"
static int gsBlastTex=-1,gsMetalTex=-1,gsConcreteTex=-1,gsBudget;
static void gsInitTex(void){
    glGenTextures(1,&gsBlastTex);glBindTexture(0,gsBlastTex);
    if(!glTexImage2D(0,0,GL_RGBA,szlog(16),szlog(16),0,TEXGEN_TEXCOORD,gsBlastPixels))gsBlastTex=-1;
    glGenTextures(1,&gsMetalTex);glBindTexture(0,gsMetalTex);
    if(!glTexImage2D(0,0,GL_RGBA,szlog(16),szlog(16),0,TEXGEN_TEXCOORD,gsMetalPixels))gsMetalTex=-1;
    glGenTextures(1,&gsConcreteTex);glBindTexture(0,gsConcreteTex);
    if(!glTexImage2D(0,0,GL_RGBA,szlog(16),szlog(16),0,TEXGEN_TEXCOORD|GL_TEXTURE_WRAP_S|GL_TEXTURE_WRAP_T,gsConcretePixels))gsConcreteTex=-1;
    curTex=-1;
}
#define GS_CONCRETE (-15)
static void gsUseSurface(int tex){
    if(tex==GS_CONCRETE){if(gsConcreteTex>=0){glBindTexture(0,gsConcreteTex);curTex=-1;}else useTex(TX_WHITE);}
    else useTex(tex);
}
static int gsVisible(float x,float z,float margin){return fabsf(x-camXi)<100+margin && fabsf(z-camZi)<100+margin && inView((int)x,(int)z,(int)margin);}
static float gsPropYOffset;
static int gsPropBudget=240;
static void gsBox(float x,float y,float z,float hx,float hy,float hz,int r,int g,int b,int tex){
    if(hx<=0||hy<=0||hz<=0||gsBudget<5)return;
    gsBudget-=5;
    gsUseSurface(tex);glPushMatrix();mtxT(floattof32(x),floattof32(y+gsPropYOffset),floattof32(z));mtxS(floattof32(hx),floattof32(hy),floattof32(hz));
    unitBoxTex(r,g,b,UV(16),UV(16),UV(16));glPopMatrix(1);
}
static void gsQuad(float x,float z,float hx,float hz,float y,int r,int g,int b,int tex){
    if(gsBudget<1)return;
    gsBudget--;
    gsUseSurface(tex);glPushMatrix();mtxT(floattof32(x),floattof32(y),floattof32(z));mtxS(floattof32(hx),inttof32(1),floattof32(hz));
    glBegin(QUADS_MODE);glColor3b(r,g,b);tv(0,0,-4096,0,-4096);tv(1024,0,4096,0,-4096);tv(1024,1024,4096,0,4096);tv(0,1024,-4096,0,4096);glEnd();glPopMatrix(1);
}
/* V15: one continuous metal roof, with no stacked coplanar faces.
   Both roof slopes share the ridge; the underside is visible from the yard. */
static void gsRoofV(int u,int v,int x,int y,int z){tv(u,v,x,y,z);}
static void gsMetalRoof(float x,float y,float z,float hx,float hz,float rise){
    if(gsBudget<5)return;gsBudget-=5;
    glPushMatrix();mtxT(floattof32(x),floattof32(y),floattof32(z));mtxS(floattof32(hx),floattof32(rise),floattof32(hz));
    if(gsMetalTex>=0){glBindTexture(0,gsMetalTex);curTex=-1;}else useTex(TX_WHITE);
    glBegin(QUADS_MODE);glColor3b(211,207,195);
    /* ridge along the longer axis, UVs remain within the metal tile */
    if(hx>=hz){
      gsRoofV(0,0,-4096,0,-4096);gsRoofV(252,0,4096,0,-4096);gsRoofV(252,252,4096,4096,0);gsRoofV(0,252,-4096,4096,0);
      glColor3b(178,175,163);gsRoofV(0,0,-4096,4096,0);gsRoofV(252,0,4096,4096,0);gsRoofV(252,252,4096,0,4096);gsRoofV(0,252,-4096,0,4096);
      glColor3b(144,141,130);for(int a=-1;a<=1;a+=2){gsRoofV(0,252,a*4096,0,-4096);gsRoofV(252,252,a*4096,0,4096);gsRoofV(128,0,a*4096,4096,0);gsRoofV(128,0,a*4096,4096,0);}
    }else{
      gsRoofV(0,0,-4096,0,-4096);gsRoofV(252,0,-4096,0,4096);gsRoofV(252,252,0,4096,4096);gsRoofV(0,252,0,4096,-4096);
      glColor3b(178,175,163);gsRoofV(0,0,0,4096,-4096);gsRoofV(252,0,0,4096,4096);gsRoofV(252,252,4096,0,4096);gsRoofV(0,252,4096,0,-4096);
      glColor3b(144,141,130);for(int a=-1;a<=1;a+=2){gsRoofV(0,252,-4096,0,a*4096);gsRoofV(252,252,4096,0,a*4096);gsRoofV(128,0,0,4096,a*4096);gsRoofV(128,0,0,4096,a*4096);}
    }glEnd();useTex(TX_WHITE);glBegin(QUADS_MODE);glColor3b(86,85,78);
    tv(8,8,-4096,-12,-4096);tv(8,8,4096,-12,-4096);tv(8,8,4096,-12,4096);tv(8,8,-4096,-12,4096);glEnd();glPopMatrix(1);
}
/* Fuel canopy: red and cream bands occupy adjacent, never overlapping, intervals. */
static void gsFuelRoof(float x,float y,float z,float hx,float hz){
    if(gsBudget<14)return;gsBudget-=14;useTex(TX_WHITE);
    glPushMatrix();mtxT(floattof32(x),floattof32(y),floattof32(z));mtxS(floattof32(hx),inttof32(1),floattof32(hz));glBegin(QUADS_MODE);
    for(int k=0;k<3;k++){int a=k==0?0:k==1?614:983,b=k==0?614:k==1?983:1638;
        glColor3b(k==1?229:160,k==1?224:45,k==1?209:38);
        for(int t=-1;t<=1;t+=2){tv(8,8,-4096,a,t*4096);tv(8,8,4096,a,t*4096);tv(8,8,4096,b,t*4096);tv(8,8,-4096,b,t*4096);
        tv(8,8,t*4096,a,-4096);tv(8,8,t*4096,a,4096);tv(8,8,t*4096,b,4096);tv(8,8,t*4096,b,-4096);}}
    glColor3b(153,48,40);tv(8,8,-4096,1638,-4096);tv(8,8,4096,1638,-4096);tv(8,8,4096,1638,4096);tv(8,8,-4096,1638,4096);
    glColor3b(72,75,76);tv(8,8,-4096,0,-4096);tv(8,8,4096,0,-4096);tv(8,8,4096,0,4096);tv(8,8,-4096,0,4096);glEnd();glPopMatrix(1);
}
static void gsDrawProps(void);
static void gsDrawArena(void){
    int i,j;
    gsBudget=300-perfLevel*20;
    /* Concrete forecourt, asphalt access road, dirt centre. */
    gsQuad(-30,-31,16,22,-.16f,135,137,136,GS_CONCRETE);
    gsQuad(0,-8,64,5,-.08f,90,92,93,TX_WHITE);
    gsQuad(0,-13,64,0.25f,-.025f,205,201,182,TX_WHITE);gsQuad(0,-3,64,0.25f,-.025f,205,201,182,TX_WHITE);
    for(i=0;i<7;i++){
        GSRoof *r=&gsRoofs[i];float y=r->h*(1-r->fall)+0.35f*r->fall;
        if(!gsVisible(r->x,r->z,r->hx+r->hz))continue;
        if(r->red)gsFuelRoof(r->x,y,r->z,r->hx,r->hz);
        else gsMetalRoof(r->x,y,r->z,r->hx,r->hz,.85f);
    }
    /* Solid perimeter buildings. Open loading bays are rendered as dark panels. */
    for(i=0;i<4;i++){
        float x=-45+i*30;
        if(gsVisible(x,-70,18)){
            gsBox(x,4.2f,-70,14,4.2f,5,171,171,158,GS_CONCRETE);
            for(j=-1;j<=1;j++)gsBox(x+j*8,1.8f,-64.77f,3.2f,1.7f,.08f,55,58,59,TX_WHITE);
            gsMetalRoof(x,8.4f,-70,14.25f,5.25f,1.55f);
        }
        if(gsVisible(x,70,18)){
            gsBox(x,4.2f,70,14,4.2f,5,159,163,155,GS_CONCRETE);
            for(j=-1;j<=1;j++)gsBox(x+j*8,1.8f,64.77f,3.2f,1.7f,.08f,44,49,50,TX_WHITE);
            gsMetalRoof(x,8.4f,70,14.25f,5.25f,1.25f);
        }
        if(gsVisible(70,x,18)){
            gsBox(70,4.3f,x,5,4.3f,14,159,165,160,GS_CONCRETE);
            for(j=-1;j<=1;j++)gsBox(64.77f,2.2f,x+j*8,.08f,2.1f,3.3f,45,50,52,TX_WHITE);
            gsMetalRoof(70,8.6f,x,5.25f,14.25f,1.35f);
        }
    }
    gsBox(-65.5f,1.25f,0,.5f,1.25f,65.5f,170,166,153,GS_CONCRETE);
    /* Distant flat skyline, no additional collisions. */
    for(i=0;i<6;i++)if(gsVisible(-80+i*31,-93,25))gsBox(-80+i*31,8+(i%3)*3,-93,10,8+(i%3)*3,5,121+i*4,134+i*3,143+i*2,GS_CONCRETE);
    gsDrawProps();
}
static void gsDrawProps(void){
    int i,pass;
    gsBudget=gsPropBudget-perfLevel*24;
    /* Nearby objects first, distant props simplified. */
    for(pass=0;pass<2;pass++)for(i=0;i<gsN;i++){
        GSProp *p=&gsProps[i];float x=p->x+p->dx,z=p->z+p->dz;
        float dx=x-camXi,dz=z-camZi,d2=dx*dx+dz*dz;
        if((d2>32*32)!=(pass!=0))continue;
        if(d2>(75-perfLevel*10)*(75-perfLevel*10)||!gsVisible(x,z,7))continue;
        if(pass && perfLevel>=1 && p->kind==GS_CONE && (i&1))continue;
        if(gsBudget<5){gsPropYOffset=0;return;}
        gsPropYOffset=p->broken?gsBaseY(x,z):p->baseY;
        if(p->broken){
            if(perfLevel>=2&&(i&1))continue;
            if(p->kind==GS_GLASS){gsBox(x,.055f+(i%5)*.05f,z,p->hx,.045f,p->hz+.35f,124,169,170,TX_WHITE);continue;}
            if(p->kind==GS_BUSH){gsBox(x,.12f+(i%5)*.04f,z,.45f,.12f,.45f,79,99,41,TX_WHITE);continue;}
            gsBox(x,.19f+(i%5)*.035f,z,p->kind==GS_POST||p->kind==GS_LAMP?p->h*.42f:p->hx,.16f,p->hz,p->kind==GS_PUMP?135:75,75,64,TX_WHITE);continue;
        }
        switch(p->kind){
        case GS_GLASS:
            /* Opaque tinted low-poly glass, thin mullions are separate at the front. */
            gsBox(x,p->h*.5f,z,p->hx,p->h*.5f,p->hz,113,160,164,TX_WHITE);
            if(!pass && p->hx>p->hz)gsBox(x-p->hx+.07f,p->h*.5f+.012f,z,.07f,p->h*.5f-.018f,p->hz+.10f,218,224,211,TX_WHITE);
            break;
        case GS_BILLBOARD:
            gsBox(x,p->h*.5f,z,.12f,p->h*.5f,.12f,112,105,83,TX_WHITE);
            gsBox(x,p->h-1,z,p->hx,1.0f,.17f,226,155,43,TX_WHITE);
            gsBox(x,p->h-1.2f,z+.25f,p->hx*.8f,.17f,.02f,62,95,44,TX_WHITE);break;
        case GS_BUSH:gsBox(x,.45f,z,p->hx,.45f,p->hz,77,112,41,TX_WHITE);break;
        case GS_BOOTH:
            gsBox(x,.7f,z,p->hx,.7f,p->hz,105,109,84,TX_WHITE);
            gsBox(x,1.65f,z,p->hx,.3f,p->hz,92,142,149,TX_WHITE);
            gsBox(x,2.3f,z,p->hx+.12f,.20f,p->hz+.12f,205,177,68,TX_WHITE);break;
        case GS_CONE:gsBox(x,.17f,z,.24f,.17f,.24f,224,79,29,TX_WHITE);gsBox(x,.405f,z,.21f,.065f,.21f,240,231,209,TX_WHITE);gsBox(x,.575f,z,.18f,.105f,.18f,224,79,29,TX_WHITE);break;
        case GS_BARREL:gsBox(x,.47f,z,p->hx,.47f,p->hz,180,160,88,TX_BARREL);break;
        case GS_TIRE:gsBox(x,.29f,z,p->hx,.29f,p->hz,62,61,58,TX_TIRES);break;
        case GS_CART:if(gsMall){gsBox(x,.35f,z,.60f,.29f,.50f,124,135,133,TX_WHITE);gsBox(x,.76f,z,.60f,.07f,.50f,169,179,178,TX_WHITE);gsBox(x+.62f,.87f,z,.08f,.12f,.52f,188,58,40,TX_WHITE);break;}gsBox(x,.32f,z,p->hx,.30f,p->hz,164,82,45,TX_BARREL);gsBox(x,.83f,z,p->hx,.08f,p->hz,84,89,92,TX_WHITE);break;
        case GS_CRATE:gsBox(x,.45f,z,p->hx,.45f,p->hz,169,135,91,TX_BLOCK);break;
        case GS_PUMP:gsBox(x,.80f,z,p->hx,.80f,p->hz,135,44,32,TX_WHITE);gsBox(x,1.32f,z-p->hz-.09f,.48f,.20f,.035f,37,40,42,TX_WHITE);break;
        case GS_POST:gsBox(x,p->h*.5f,z,p->hx,p->h*.5f,p->hz,p->group<=3?74:96,93,111,TX_WHITE);break;
        case GS_SIGN:gsBox(x,2.4f,z,.15f,2.4f,.15f,105,105,102,TX_WHITE);gsBox(x,5,z,2.6f,.9f,.12f,201,130,48,TX_WHITE);break;
        case GS_LAMP:if(gsMall){gsBox(x,p->h*.5f,z,.13f,p->h*.5f,.13f,108,111,105,TX_WHITE);gsBox(x,p->h,z,1.6f,.09f,.12f,157,159,149,TX_WHITE);gsBox(x-1.6f,p->h,z,.35f,.14f,.22f,225,228,208,TX_WHITE);gsBox(x+1.6f,p->h,z,.35f,.14f,.22f,225,228,208,TX_WHITE);break;}gsBox(x,p->h*.5f,z,.13f,p->h*.5f,.13f,112,113,109,TX_WHITE);gsBox(x+.8f,p->h,z,.94f,.12f,.23f,220,218,199,TX_WHITE);break;
        case GS_RAIL:if(gsMall){gsBox(x,.60f,z,p->hx,.075f,p->hz,181,159,108,TX_WHITE);gsBox(x,.32f,z,.12f,.32f,.12f,123,121,106,TX_WHITE);break;} /* fall through */
        default:gsBox(x,.44f,z,p->hx,.44f,p->hz,131,65,47,TX_WHITE);break;
        }
    }
    gsPropYOffset=0;
}
static void gsDrawFx(void){
    int i;
    if(gsBlastTex<0)useTex(TX_SMOKE);else{glBindTexture(0,gsBlastTex);curTex=-1;}
    for(i=0;i<GS_FX;i++)if(gsFx[i].tick>0){
        GSFx *f=&gsFx[i];int u=gsBlastTex<0?508:252,a=gsBlastTex<0?4:2;
        int sz=K16(0.8f+(42-f->tick)*.085f),dx=(sz*camRxi)>>12,dz=(sz*camRzi)>>12;
        if(!gsVisible(f->x,f->z,6))continue;
        glPolyFmt(POLY_ALPHA(3+f->tick*28/42)|POLY_CULL_NONE|POLY_ID(52+i));
        glPushMatrix();mtxT(floattof32(f->x),floattof32(f->y),floattof32(f->z));glBegin(QUADS_MODE);
        glColor3b(255,gsBlastTex<0?155:255,gsBlastTex<0?36:255);
        tv(a,u,-dx,-sz,-dz);tv(u,u,dx,-sz,dz);tv(u,a,dx,sz,dz);tv(a,a,-dx,sz,-dz);glEnd();glPopMatrix(1);
    }
    glPolyFmt(POLY_ALPHA(31)|POLY_CULL_NONE);curTex=-1;
}
#endif
