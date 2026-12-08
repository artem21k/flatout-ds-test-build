#ifndef PARKINGLOT_H
#define PARKINGLOT_H
/* V14: Supermarket Derby; coordinates are reconstructed from user screenshots. */
static void plBuild(void){
    int i,j; gsMall=1; arenaH=65.0f; nobs=0; gsN=gsNext=0;
    memset(gsProps,0,sizeof gsProps); memset(gsFx,0,sizeof gsFx); memset(gsRoofs,0,sizeof gsRoofs);
    /* Three front awnings with independently breakable posts, plus four trolley shelters. */
    for(i=0;i<3;i++)gsRoof(i,-40+i*40,-53,19,5,5.8f,0,1);
    for(i=0;i<4;i++){
        float x=(i&1)?30:-30,z=(i&2)?30:-15;
        gsRoof(3+i,x+((i&1)?-10:10),z,3.0f,1.65f,2.25f,0,1);
        for(j=-1;j<=1;j++)gsAdd(GS_CART,x+((i&1)?-10:10)+j*1.5f,z,.62f,.52f,.95f,0);
        for(j=-1;j<=1;j+=2)gsAdd(GS_GLASS,x+((i&1)?-10:10),z+j*1.65f,2.8f,.12f,1.9f,0);
        for(j=-1;j<=1;j+=2)gsAdd(GS_GLASS,x+((i&1)?-10:10)+j*3,z,.12f,1.45f,1.9f,0);
        for(j=-1;j<=1;j++)gsAdd(GS_BUSH,x+j*7,z+2.5f,.55f,.55f,.9f,0);
        gsAdd(GS_LAMP,x-7,z,.18f,.18f,6.1f,0);
        gsAdd(GS_LAMP,x+7,z,.18f,.18f,6.1f,0);
    }
    /* Segmented storefront glazing. Behind the glass is a drivable shallow lobby. */
    for(i=0;i<29;i++)gsAdd(GS_GLASS,-56+i*4,-47,1.92f,.13f,3.6f,0);
    for(i=0;i<12;i++)gsAdd(GS_RAIL,0,-36+i*6,.18f,2.85f,.75f,0);
    for(i=0;i<4;i++){
        gsAdd(GS_BILLBOARD,(i&1)?55:-55,(i&2)?51:-34,2.2f,.28f,4.4f,0);
        gsAdd(GS_SIGN,(i&1)?7:-7,(i&2)?22:-22,.18f,.18f,3.8f,0);
    }
    for(i=0;i<2;i++)gsAdd(GS_BOOTH,57,40+i*11,1.3f,1.3f,2.5f,0);
    for(i=0;i<2;i++)for(j=0;j<8;j++)gsAdd(GS_RAIL,(i?1:-1)*61,-35+j*10,.15f,4.8f,1.0f,0);
    for(i=0;i<6;i++)gsAdd(GS_CRATE, -45+i*17,58,.45f,.45f,.55f,0);
    /* Trash bins and small advert signs along the front of the mall. */
    for(i=0;i<5;i++)gsAdd(GS_CRATE,-45+i*22,-40,.42f,.42f,.9f,0);
}
#endif
