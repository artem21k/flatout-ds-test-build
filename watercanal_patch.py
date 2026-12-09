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
static void wcTexture(int active);
static void wcDrawRoad(void);
static void wcDrawScene(void);
static void wcCollide(Car *c);
static float wcSurface(int i,float x,float z);
static int  treeCull=85;''')
    once('trackHilly=(which==0||which==1||which==2);','trackHilly=(which>=0&&which<=3);')
    once('    if(trackHilly){                       /* RALLY FOREST:', '''    if(which==3){npts=WC_N;for(i=0;i<npts;i++){roadX[i]=wcRoute[i][0];roadZ[i]=wcRoute[i][1];}}
    else if(trackHilly){                       /* RALLY FOREST:''')
    once('    if(which==1){\n        for(i=0;i<npts;i++) roadH[i]', '    if(which==3){for(i=0;i<npts;i++)roadH[i]=wcHeight[i][3];}\n    else if(which==1){\n        for(i=0;i<npts;i++) roadH[i]')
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
    # Banking follows the sampled cross section, same as contact height.
    once('        if(mapId==3 && dtNearBranch(i)){','        if(mapId==WC_MAP){\n            pitchG=(wcSurface(i,c->x+c->sn,c->z-c->cs)-wcSurface(i,c->x-c->sn,c->z+c->cs))*.5f;\n            rollG=(wcSurface(i,c->x+c->cs,c->z+c->sn)-wcSurface(i,c->x-c->cs,c->z-c->sn))*.5f;\n        }\n        if(mapId==3 && dtNearBranch(i)){')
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
    return m
