#ifndef PARKINGLOT_RENDER_H
#define PARKINGLOT_RENDER_H
#include "parkinglot_art.h"
/* Painted layers have deliberately separate heights; no coplanar road/roof faces. */
static void plPlane(float x,float z,float hx,float hz,float y,int r,int g,int b,int tex){
    if(gsBudget<=0 || !gsVisible(x,z,hx+hz+3))return;
    --gsBudget;gsUseSurface(tex);glPushMatrix();mtxT(floattof32(x),floattof32(y),floattof32(z));mtxS(floattof32(hx),inttof32(1),floattof32(hz));
    glBegin(QUADS_MODE);glColor3b(r,g,b);tv(0,0,-4096,0,-4096);tv(508,0,4096,0,-4096);tv(508,508,4096,0,4096);tv(0,508,-4096,0,4096);glEnd();glPopMatrix(1);
}
static void plArrow(float x,float z,int dir){
    if(gsBudget<2 || !gsVisible(x,z,7))return;
    gsBudget-=2;useTex(TX_WHITE);glPushMatrix();mtxT(floattof32(x),floattof32(.025f),floattof32(z));
    glBegin(QUADS_MODE);glColor3b(247,210,35);
    tv(0,0,-K16(.65f),0,-dir*K16(3));tv(0,0,K16(.65f),0,-dir*K16(3));tv(0,0,K16(.65f),0,dir*K16(.2f));tv(0,0,-K16(.65f),0,dir*K16(.2f));
    tv(0,0,-K16(2),0,dir*K16(.2f));tv(0,0,K16(2),0,dir*K16(.2f));tv(0,0,0,0,dir*K16(3));tv(0,0,0,0,dir*K16(3));glEnd();glPopMatrix(1);
}
static void plDrawArena(void){
    int i,j,k;
    /* Draw a tiled concrete parking surface above base dirt. */
    gsBudget=140-perfLevel*12;
    for(i=0;i<6;i++)for(j=0;j<6;j++)plPlane(-55+i*22.0f,-55+j*22.0f,11.0f,11.0f,-.15f,174+(i+j)%3*4,170+(i+j)%3*4,151+(i+j)%3*3,GS_CONCRETE);
    /* Four grass islands: painted curb strips on a distinct plane. */
    for(i=0;i<4;i++){
        float x=(i&1)?30:-30,z=(i&2)?30:-15;
        plPlane(x,z,15,3.6f,-.075f,225,177,32,TX_WHITE);
        plPlane(x,z,14.55f,3.13f,-.005f,96,132,54,TX_GRASS);
        for(j=-4;j<=4;j+=2){plPlane(x+j*3,z-3.4f,1.15f,.2f,.045f,52,50,42,TX_WHITE);plPlane(x+j*3,z+3.4f,1.15f,.2f,.045f,52,50,42,TX_WHITE);}
        for(j=-4;j<=4;j++){plPlane(x+j*3,z-7.0f,.09f,3.1f,-.025f,232,222,154,TX_WHITE);plPlane(x+j*3,z+7.0f,.09f,3.1f,-.025f,232,222,154,TX_WHITE);}
    }
    for(i=0;i<2;i++)for(j=0;j<10;j++)plPlane(i?57:-57,-42+j*10,4,.11f,-.025f,232,222,154,TX_WHITE);
    for(i=0;i<4;i++)plArrow((i&1)?47:-47,(i&2)?43:-27,(i&1)?-1:1);
    /* Roof and facade first so they stay visible even with many nearby props. */
    gsBudget=240-perfLevel*20;
    for(i=0;i<7;i++){
        GSRoof *r=&gsRoofs[i];float y=r->h*(1-r->fall)+.30f*r->fall;
        if(!gsVisible(r->x,r->z,r->hx+r->hz))continue;
        gsBox(r->x,y,r->z,r->hx,.16f,r->hz,i<3?173:116,i<3?176:145,i<3?156:146,TX_WHITE);
        plPlane(r->x,r->z,r->hx,r->hz,y-.16f,75,89,87,TX_WHITE);
        if(i<3)gsBox(r->x,y+.08f,r->z+r->hz+.04f,r->hx,.10f,.07f,45,100,85,TX_WHITE);
    }
    /* Rear solid building wall is outside driving boundary; storefront is breakable. */
    gsBox(0,4.5f,-68,63,4.5f,3,193,185,159,GS_CONCRETE);
    for(i=0;i<3;i++){
        float x=-40+i*40;
        if(!gsVisible(x,-55,25))continue;
        gsBox(x,7.0f,-51,19,1.1f,.6f,205,182,139,TX_WHITE);
        gsBox(x,7.1f,-50.25f,15,.65f,.05f,226,146,38,TX_WHITE);
        /* Color bands approximate the long supermarket advertising signs. */
        gsBox(x,7.1f,-50.12f,10,.22f,.02f,103,155,47,TX_WHITE);
        gsBox(x,10.4f,-61,5.6f,2.7f,3.4f,142,174,173,TX_WHITE);
        for(j=-2;j<=2;j++)gsBox(x+j*2,10.4f,-57.45f,.07f,2.6f,.035f,215,220,206,TX_WHITE);
    }
    for(i=0;i<3;i++)for(j=0;j<4;j++){
        float x=-48+j*32,z=i==0?71:x;
        float bx=i==0?x:(i==1?-71:71);
        if(!gsVisible(bx,z,18))continue;
        gsBox(bx,4+(j%2),z,i==0?15:5,4+(j%2),i==0?5:15,183+j*5,178+j*4,155+j*3,GS_CONCRETE);
        for(k=-1;k<=1;k++){
            if(i==0)gsBox(bx+k*8,5.6f,z-5.2f,1.8f,.7f,.07f,68,101,109,TX_WHITE);
            else gsBox(bx+(i==1?5.2f:-5.2f),5.6f,z+k*8,.07f,.7f,1.8f,68,101,109,TX_WHITE);
        }
    }
    for(i=0;i<7;i++)if(gsVisible(-90+i*30,-91,25))gsBox(-90+i*30,12+(i%3)*4,-91,8,12+(i%3)*4,5,129+i*3,149+i*2,155+i*2,GS_CONCRETE);
    gsDrawProps();
}
#endif
