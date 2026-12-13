"""V21: append Water Canal 1 to race list. Exact anchor checks; no changes to existing map indices."""
import re

def apply_watercanal(m):
    if '/* V21_WATER_CANAL */' in m:
        if not all(x in m for x in ('wcDrawRoad();','wcCollide(&cars[i]);','wcSurface(i,x,z)','wcTexture(mapId==WC_MAP)','v10TrackOrder[4]')):raise RuntimeError('Incomplete V21')
        return m
    def once(a,b):
        nonlocal m
        if m.count(a)!=1:raise RuntimeError(f'V21 anchor {a[:90]!r}: {m.count(a)} matches')
        m=m.replace(a,b,1)
    once('static const TrackDef trackDefs[3] = {','/* V21_WATER_CANAL */\n#include "watercanal_data.h"\nstatic const TrackDef trackDefs[4] = {')
    # Append to existing list without reordering other maps.
    a=m.index('static const TrackDef trackDefs[4] = {'); b=m.index('\n};',a)
    m=m[:b]+',\n    WC_TRACK_DEF'+m[b:]
    once('static const char *mapName[5]', 'static const char *mapName[6]')
    once('"FOREST", "DESERT TOWN", "HARVEST"','"FOREST", "DESERT TOWN", "HARVEST", "WATER CANAL 1"')
    for name,extra in [('themeGround','TX_GRASS'),('themeSky','TX_SKY_FOREST'),('themeTint','{255,255,255}')]:
        pat=r'(\b'+name+r')\[5\]([^=]*=\s*\{)([^;]+)\};'
        m,n=re.subn(pat,lambda q:q[1]+'[6]'+q[2]+q[3].rstrip()+','+extra+' };',m)
        if n!=1:raise RuntimeError('V21 theme '+name)
    once('static int  treeCull=85;', '''static void wcBuild(void);
static void wcMoveLoose(void);
static void wcTexture(int active);
static void wcDrawRoad(void);
static void wcDrawScene(void);
static void wcCollide(Car *c);
static float wcSurface(int i,float x,float z);
static void wcAttitude(int i,float x,float z,float sn,float cs,float *pitch,float *roll);
static int  treeCull=85;''')
    once('trackHilly=(which==0||which==1||which==2);','trackHilly=(which>=0&&which<=3);')
    once('    if(trackHilly){                       /* RALLY FOREST:', '''    if(which==3){npts=WC_N;for(i=0;i<npts;i++){roadX[i]=wcRoute[i].x;roadZ[i]=wcRoute[i].z;}}
    else if(trackHilly){                       /* RALLY FOREST:''')
    once('    if(which==1){\n        for(i=0;i<npts;i++) roadH[i]', '    if(which==3){for(i=0;i<npts;i++)roadH[i]=(wcElevation[i]-64)/24.0f;}\n    else if(which==1){\n        for(i=0;i<npts;i++) roadH[i]')
    once('    if(mapId==3){dtBuild();return;}','    if(mapId==WC_MAP){wcBuild();return;}\n    if(mapId==3){dtBuild();return;}')
    once('    if(mapId==3)return dtSurface(i,x,z);','    if(mapId==WC_MAP)return wcSurface(i,x,z);\n    if(mapId==3)return dtSurface(i,x,z);')
    once('    if(mapId==3){c->y=roadH[i];','    if(mapId==3||mapId==WC_MAP){c->y=roadH[i];')
    once('    if(mapId==3)camGY=cars[playerIdx].y;\n    dtRoadTexture(mapId==3);','    if(mapId==3||mapId==WC_MAP)camGY=cars[playerIdx].y;\n    wcTexture(0);dtRoadTexture(mapId==3);wcTexture(mapId==WC_MAP);')
    once('if(map<0 || map>4)map=0;','if(map<0 || map>WC_MAP)map=0;')
    once('static void goMenu(void)\n{\n    setBrightness','static void goMenu(void)\n{\n    wcTexture(0);\n    setBrightness')
    once('        if(mapId==3) dtCollide(&cars[i]);','        if(mapId==3) dtCollide(&cars[i]);\n        if(mapId==WC_MAP) wcCollide(&cars[i]);')
    once('    if(mapId==3){dtDrawRoad();return;}','    if(mapId==WC_MAP){wcDrawRoad();return;}\n    if(mapId==3){dtDrawRoad();return;}')
    once('floattof32(mapId==3?-0.9f:-0.55f)','floattof32(mapId==WC_MAP?-2.5f:mapId==3?-0.9f:-0.55f)')
    once('            if(mapId==3)dtDrawScene();','            if(mapId==WC_MAP)wcDrawScene();\n            else if(mapId==3)dtDrawScene();')
    once('#include "deserttown.h"','#include "deserttown.h"\n#include "watercanal.h"')
    # On the DS, floating-point distance tests run in software. Rank nearby
    # samples in fixed point and use the existing projection for progress.
    once('    for(k=lo;k<=hi;k++){', '''    if(mapId==WC_MAP && !global){
        int x=(int)(c->x*32), z=(int)(c->z*32);
        unsigned nearest=~0u;
        for(k=-2;k<=3;k++){
            int n=prev+k;
            if(n<0)n+=WC_N;
            if(n>=WC_N)n-=WC_N;
            int u=x-wcCenter[n].x, v=z-wcCenter[n].z;
            unsigned distance=(unsigned)u*u+(unsigned)v*v;
            if(distance<nearest){nearest=distance;best=n;}
        }
        bd=nearest*(1.0f/1024);
    }else for(k=lo;k<=hi;k++){''')
    once('    if(trackHilly){\n        float d=(c->x-roadX[i])', '''    if(mapId==WC_MAP){
        wcAttitude(i,c->x,c->z,c->sn,c->cs,&pitchG,&rollG);
    }else if(trackHilly){
        float d=(c->x-roadX[i])''')
    once('if(((frameNo+k)&1)==0) aiThink', 'if(mapId==WC_MAP ? ((wcStep+k)%4==0 || c->stuck>0) : ((frameNo+k)&1)==0) aiThink')
    once('    if(state==ST_COUNT||state==ST_PLAY){                      /* SELECT', '''    if(mapId==WC_MAP){wcStep++;wcMoveLoose();}
    if(state==ST_COUNT||state==ST_PLAY){                      /* SELECT''')
    once('static void wcBuild(void);','static unsigned wcStep; static int wcLongTick;\nstatic void wcBuild(void);')
    # Keep old lap records in the same slots; add fourth race.
    once('static float trackLen[3];','static float trackLen[4];')
    once('buildTrack(2); trackLen[2]=trackTotal;','buildTrack(2); trackLen[2]=trackTotal;\n    buildTrack(3); trackLen[3]=trackTotal;')
    once('v10BestLap[3]','v10BestLap[4]')
    once('slot>=0 && slot<3','slot>=0 && slot<4')
    once('v10TrackOrder[3]={0,2,1};','v10TrackOrder[4]={0,2,1,3};')
    once('v10TrackPics[3]={v10_pic_forest,v10_pic_desert,v10_pic_harvest};','v10TrackPics[4]={v10_pic_forest,v10_pic_desert,v10_pic_harvest,wcCover};')
    once('v10TrackThumbs[3]={v10_thumb_forest,v10_thumb_desert,v10_thumb_harvest};','v10TrackThumbs[4]={v10_thumb_forest,v10_thumb_desert,v10_thumb_harvest,wcThumb};')
    once('v10TrackDesc[3][5]','v10TrackDesc[4][5]')
    once('{"ROLLING FARMS","GRAIN YARDS","FIELDS AND A","COVERED BRIDGE",""}','{"ROLLING FARMS","GRAIN YARDS","FIELDS AND A","COVERED BRIDGE",""},\n    {"CONCRETE CANAL","CITY STREETS","BRIDGES AND","TIGHT CORNERS",""}')
    once('for(j=0;j<3;j++)if(v10TrackOrder[j]==mapSel)return v10TrackOrder[(j+step+3)%3];','for(j=0;j<4;j++)if(v10TrackOrder[j]==mapSel)return v10TrackOrder[(j+step+4)%4];')
    # Four visible thumbnails; preserve touch and D-pad access.
    once('static void v10HudTrack(void){', '''static void wcThumbDraw(int x,int y,const unsigned short *src,int dim){
    int i,j;for(j=0;j<40;j++)for(i=0;i<56;i++){
        unsigned short c=src[j*64+i*64/56];int r=c&31,g=(c>>5)&31,b=(c>>10)&31;
        if(dim){r=r*(8-dim)>>3;g=g*(8-dim)>>3;b=b*(8-dim)>>3;}
        hpx(x+i,y+j,(unsigned short)(0x8000|r|(g<<5)|(b<<10)));
    }
}
static void v10HudTrack(void){''')
    once('''    for(i=0;i<3;i++){
        m=v10TrackOrder[i];sel=m==mapSel;x=8+i*82;
        hrect(x,122,78,44,sel?COL_YEL:C15(91,100,114));
        hrect(x+2,124,74,40,C15(19,20,24));
        hCarPic(x+7,124,64,40,v10TrackThumbs[m],sel?0:3);
    }''','''    for(i=0;i<4;i++){
        m=v10TrackOrder[i];sel=m==mapSel;x=4+i*63;
        hrect(x,122,60,44,sel?COL_YEL:C15(91,100,114));
        hrect(x+2,124,56,40,C15(19,20,24));
        wcThumbDraw(x+2,124,v10TrackThumbs[m],sel?0:3);
    }''')
    once('for(i=0;i<3;i++)if(tx>=8+i*82 && tx<86+i*82){','for(i=0;i<4;i++)if(tx>=4+i*63 && tx<64+i*63){')
    # Distant bots integrate tyre forces in pairs of ticks, keeping the
    # collision, movement and height sampling frequency unchanged.
    once('dt=DT/(float)nsub;', 'dt=(wcLongTick?2.0f*DT:DT)/(float)nsub;')
    once('c->nitro-=0.55f;', 'c->nitro-=wcLongTick?1.10f:0.55f;')
    once('            driveCar(c,thr,str,nit,hb,drvRoad);', '''            wcLongTick=(mapId==WC_MAP && !c->isPlayer && c->spd>9 &&
                (fabsf(c->x-cars[playerIdx].x)>32 || fabsf(c->z-cars[playerIdx].z)>32));
            if(wcLongTick && ((wcStep+k)&1)){
                c->x+=c->vx*DT;
                c->z+=c->vz*DT;
            }else driveCar(c,thr,str,nit,hb,drvRoad);
            wcLongTick=0;''')
    once('static void wcDrawScene(void);','static void wcDrawScene(void);\nstatic float wcContact(int,float,float,float);')
    once('float gy=terrH(i,c->x,c->z), vyG', 'float gy=mapId==WC_MAP?wcContact(i,c->x,c->z,c->y):terrH(i,c->x,c->z), vyG')
    once('        shake*=0.9f;', '        if(mapId==WC_MAP && !fpEff)wcCamera(p,&ex,&ey,&ez,&ly);\n        shake*=0.9f;')
    once('        wcAttitude(i,c->x,c->z,c->sn,c->cs,&pitchG,&rollG);', """
        if(c->x<-88 && c->x>-177 && c->z<-190 && c->z>-211){
            /* Never infer a slope across a vertical roof edge. */
            pitchG=rollG=0;
        }else if((c->x>182 && c->z>-9) || (c->x<-119 && c->z>31) ||
           (c->x>-27 && c->x<14 && c->z>27 && c->z<33) ||
           (c->x<-69 && c->x>-176 && c->z<-191 && c->z>-207)){
            float sx=c->sn,sz=-c->cs;
            pitchG=clampf((wcContact(i,c->x+sx,c->z+sz,gy)-wcContact(i,c->x-sx,c->z-sz,gy))*.5f,-.43f,.43f);
            rollG=clampf((wcContact(i,c->x-sz,c->z+sx,gy)-wcContact(i,c->x+sz,c->z-sx,gy))*.5f,-.35f,.35f);
        }else wcAttitude(i,c->x,c->z,c->sn,c->cs,&pitchG,&rollG);""")
    return m
