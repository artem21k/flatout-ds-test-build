"""V22: six BSP-derived Derby maps; original race IDs 2..5 stay unchanged."""
import re

def apply_derby_bsp(m):
    if '/* V22_DERBY_BSP */' in m:
        if not all(x in m for x in ('daBuild(map);','daDrawArena();','daCollide(&cars[i]);','DA_MAP_ID(mapSel)','daTexture(DA_IS_MAP(mapId))')):raise RuntimeError('Incomplete V22')
        return m
    def once(a,b):
        nonlocal m
        if m.count(a)!=1:raise RuntimeError(f'V22 anchor {a[:100]!r}: {m.count(a)} matches')
        m=m.replace(a,b,1)
    def block(name,body):
        nonlocal m
        p=re.compile(r'static void '+name+r'\([^;{}]*\)\s*\{');a=list(p.finditer(m))
        if len(a)!=1:raise RuntimeError('V22 function '+name+' not unique')
        i=a[0].end();d=1
        while d and i<len(m):
            if m[i]=='{':d+=1
            elif m[i]=='}':d-=1
            i+=1
        if d:raise RuntimeError('V22 unbalanced '+name)
        m=m[:a[0].start()]+body+m[i:]
    once('static const char *mapName[6] = {','''/* V22_DERBY_BSP */
#define DA_BSP_ENABLED 1
#define DA_IS_MAP(m) ((m)>=0 && ((m)<2 || ((m)>=6 && (m)<10)))
#define DA_MENU_SLOT(s) ((s)<2?(s):((s)==2?5:(s)-1))
#define DA_MAP_ID(s) ((s)<2?(s):DA_MENU_SLOT(s)+4)
static const char *mapName[10] = {''')
    once('"FOREST", "DESERT TOWN", "HARVEST", "WATER CANAL 1"','"FOREST", "DESERT TOWN", "HARVEST", "WATER CANAL 1", "DERBY BOWL 1", "DERBY BOWL 2", "DERBY BOWL 3", "SKYSCRAPER"')
    for name,extra in [('themeGround','TX_ROAD_DIRT,TX_DIRT,TX_DIRT,TX_GRASS'),('themeSky','TX_SKY_DESERT,TX_SKY_FOREST,TX_SKY_FOREST,TX_SKY_FOREST'),('themeTint','{255,255,255},{255,255,255},{255,255,255},{255,255,255}')]:
        pat=r'(\b'+name+r')\[6\]([^=]*=\s*\{)([^;]+)\};'
        m,n=re.subn(pat,lambda q:q[1]+'[10]'+q[2]+q[3].rstrip()+','+extra+' };',m)
        if n!=1:raise RuntimeError('V22 theme '+name)
    once('static void wcBuild(void);','''static float daHeight(float x,float z);
static int daFlat;
static float daHalfX(void);
static float daHalfZ(void);
static int daRound(void);
static int daNearEdge(float x,float z,float margin);
static void daTexture(int active);
static void wcBuild(void);''')
    once('    if(!trackHilly) return 0.0f;','    if(gmode==GM_DERBY)return daHeight(x,z);\n    if(!trackHilly) return 0.0f;')
    once('if(mapId==3)rest+=dtGroundNear(q->x,q->z);','if(gmode==GM_DERBY)rest+=daHeight(q->x,q->z);else if(mapId==3)rest+=dtGroundNear(q->x,q->z);')
    once('spawnDebris(0,px,(float)y*K+c->sy+0.2f+(mapId==3?c->y:0.0f),','spawnDebris(0,px,(float)y*K+c->sy+0.2f+((mapId==3||gmode==GM_DERBY)?c->y:0.0f),')
    once('spawnDebris(1,px,(float)A->rad*K+(mapId==3?c->y:0.0f),','spawnDebris(1,px,(float)A->rad*K+((mapId==3||gmode==GM_DERBY)?c->y:0.0f),')
    once('    aG=(vyG-c->vyL)/DT;' , '''    if(gmode==GM_DERBY && !daFlat){
        pitchG=(daHeight(c->x+c->sn,c->z-c->cs)-daHeight(c->x-c->sn,c->z+c->cs))*.5f;
        rollG=(daHeight(c->x+c->cs,c->z+c->sn)-daHeight(c->x-c->cs,c->z-c->sn))*.5f;
    }
    aG=(vyG-c->vyL)/DT;''')
    once('if(trackHilly && !c->tumb && aG<-G_AIR*1.3f','if((trackHilly||gmode==GM_DERBY) && !c->tumb && aG<-G_AIR*1.3f')
    once('if(fabsf(c->x)>arenaH-7.0f||fabsf(c->z)>arenaH-7.0f)','if(daNearEdge(c->x,c->z,7.0f))')
    once('static void buildArena(int map){if(map==1)plBuild();else gsBuild();}','#include "derby_bsp.h"\nstatic void buildArena(int map){daBuild(map);}')
    block('setupDerby','''static void setupDerby(void){
    int k;
    ncars=1+((botsN<1)?1:((botsN>7)?7:botsN)); playerIdx=0; assignDrivers();
    trackHilly=0; buildArena(mapId);
    for(k=0;k<ncars;k++){daSpawn(&cars[k],k);cars[k].contactT=(float)(CONTACT_SEC*60);}
    mapS=104.0f/(2.0f*arenaH);mapOx=66.0f;mapOy=84.0f;
}''')
    once('if(map<0 || map>WC_MAP)map=0;','if(map<0 || map>=10)map=0;')
    once('gmode=(map<2)?GM_DERBY:GM_RACE;','gmode=DA_IS_MAP(map)?GM_DERBY:GM_RACE;')
    if m.count('gmode=(mapId<2)?GM_DERBY:GM_RACE;')!=2:raise RuntimeError('V22 menu mode classification')
    m=m.replace('gmode=(mapId<2)?GM_DERBY:GM_RACE;','gmode=DA_IS_MAP(mapId)?GM_DERBY:GM_RACE;')
    once('if(mapId==3||mapId==WC_MAP)camGY=cars[playerIdx].y;','if(mapId==3||mapId==WC_MAP||DA_IS_MAP(mapId))camGY=cars[playerIdx].y;')
    once('wcTexture(0);dtRoadTexture(mapId==3);wcTexture(mapId==WC_MAP);','daTexture(0);wcTexture(0);dtRoadTexture(mapId==3);wcTexture(mapId==WC_MAP);daTexture(DA_IS_MAP(mapId));')
    once('static void goMenu(void)\n{\n    wcTexture(0);','static void goMenu(void)\n{\n    daTexture(0);wcTexture(0);')
    once('if(gmode==GM_DERBY){gsCollide(&cars[i]);carVsWalls(&cars[i]);}','if(gmode==GM_DERBY){gsCollide(&cars[i]);daCollide(&cars[i]);}')
    once('static void drawArena(void){if(mapId==1)plDrawArena();else gsDrawArena();}','#include "derby_bsp_render.h"\nstatic void drawArena(void){daDrawArena();}')
    once('int follow=(trackHilly && gmode==GM_RACE && state!=ST_MENU);','int follow=((trackHilly||gmode==GM_DERBY) && state!=ST_MENU);')
    once('drawSky(ex,ez); drawGround(ex,ez);','drawSky(ex,ez); if(gmode!=GM_DERBY)drawGround(ex,ez);')
    once('lastMap=(modeSel==0)?2+mapSel:mapSel;','lastMap=(modeSel==0)?2+mapSel:DA_MAP_ID(mapSel);')
    once('if(menuScr==SC_MAPS) return modeSel==0?2+mapSel:mapSel;','if(menuScr==SC_MAPS) return modeSel==0?2+mapSel:DA_MAP_ID(mapSel);')
    once('else mapSel^=1;','else mapSel=(mapSel+((left||up)?5:1))%6;')
    once('else if(ty>=29&&ty<100){int next=tx>=128;if(next==mapSel)menuOk();else{mapSel=next;sndUi(0);}hudTimer=0;}','''else if(ty>=29&&ty<112){int next=(mapSel/2)*2+(tx>=128);if(next==mapSel)menuOk();else{mapSel=next;sndUi(0);}hudTimer=0;}
        else if(ty>=150&&ty<170){mapSel=(mapSel+(tx<128?5:1))%6;sndUi(0);hudTimer=0;}''')
    block('hudMaps','''static void hudMaps(void){
    char b[32];int i,base=(mapSel/2)*2;
    if(modeSel==0){v10HudTrack();return;}
    if(setOpen){hudSettings();return;}
    hcopy(menuBg,0,HUDH);hHeader("SELECT DERBY");
    hrect(176,5,74,14,C15(110,40,24));hframe(176,5,74,14,COL_EDGE);htextS(181,8,"Y SET",COL_WHITE,1);
    for(i=0;i<2;i++){
        int slot=base+i,x=i?142:6,sel=slot==mapSel;
        hrect(x,29,108,68,sel?COL_YEL:COL_EDGE);hCarPic(x+2,31,104,64,daCovers[DA_MENU_SLOT(slot)],sel?0:3);
        htextC(x+54,99,mapName[DA_MAP_ID(slot)],sel?COL_YEL:COL_CREAM,1);
    }
    htextS(8,114,gsMode?"MODE: DERBY":"MODE: WRECKING",COL_CREAM,1);
    siprintf(b,"BOTS: %d",botsN);htextS(8,126,b,COL_CREAM,1);
    htextS(8,138,gsMode?"CONTACT TIMER ON":"NO CONTACT TIMER",COL_CREAM,1);
    siprintf(b,"<   %d / 6   >",mapSel+1);htextC(128,156,b,COL_YEL,1);
    hFooter("SELECT","BACK",'B');
}''')
    once('''        int ax0=(int)(mapOx-arenaH*mapS), ay0=(int)(mapOy-arenaH*mapS), aw=(int)(2.0f*arenaH*mapS);
        hrect(ax0,ay0,aw,aw,C15(70,70,76));
        hframe(ax0,ay0,aw,aw,C15(222,222,228));''','''        int ax0=(int)(mapOx-daHalfX()*mapS), ay0=(int)(mapOy-daHalfZ()*mapS), aw=(int)(2.0f*daHalfX()*mapS), ah=(int)(2.0f*daHalfZ()*mapS);
        if(daRound()){hdisc((int)mapOx,(int)mapOy,aw/2,C15(222,222,228));hdisc((int)mapOx,(int)mapOy,aw/2-1,C15(70,70,76));}
        else {hrect(ax0,ay0,aw,ah,C15(70,70,76));hframe(ax0,ay0,aw,ah,C15(222,222,228));}''')
    return m
