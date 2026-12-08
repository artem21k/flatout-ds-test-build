#!/usr/bin/env python3
"""V11 applied after the V10 patch. Map 1 stays reserved; race IDs unchanged."""
import re

def apply_gas(m):
    if '/* V11_GAS_STATION */' in m:
        if not all(x in m for x in ('gsBuild();','gsCollide(&cars[i]);','gsDrawArena();','gsDrawFx();','gsInitTex();')):raise RuntimeError('Incomplete V11 patch')
        return m
    def once(a,b):
        nonlocal m
        if m.count(a)!=1:raise RuntimeError(f'V11 source anchor {a[:100]!r}: {m.count(a)} matches')
        m=m.replace(a,b,1)
    def block(name,body):
        nonlocal m
        # Locate definition (not a prototype), balance braces; old bodies are normal C.
        pat=re.compile(r'static void '+name+r'\([^;{}]*\)\s*\{')
        a=list(pat.finditer(m))
        if len(a)!=1:raise RuntimeError('V11 function '+name+' not unique')
        start=a[0].start(); i=a[0].end(); depth=1
        while depth and i<len(m):
            if m[i]=='{':depth+=1
            elif m[i]=='}':depth-=1
            i+=1
        if depth:raise RuntimeError('unbalanced '+name)
        m=m[:start]+body+m[i:]
    once('"STADIUM", "JUNKYARD", "FOREST", "DESERT TOWN", "HARVEST"','"GAS STATION DERBY", "RESERVED", "FOREST", "DESERT TOWN", "HARVEST"')
    once('static void buildArena(int map)\n{','/* V11_GAS_STATION */\n#include "gasstation.h"\nstatic void buildArena(int map)\n{')
    block('buildArena','static void buildArena(int map){(void)map;gsBuild();}')
    once('        initCar(&cars[k],k,sinf(a)*spawnR,-cosf(a)*spawnR,a+PI_F);','        float safeR=gsSpawnRadius(a,spawnR);\n        initCar(&cars[k],k,sinf(a)*safeR,-cosf(a)*safeR,a+PI_F);')
    once('static void drawArena(void)\n{','#include "gasstation_render.h"\nstatic void drawArena(void)\n{')
    block('drawArena','static void drawArena(void){gsDrawArena();}')
    once('        if(gmode==GM_DERBY) carVsWalls(&cars[i]);','        if(gmode==GM_DERBY){gsCollide(&cars[i]);carVsWalls(&cars[i]);}')
    once('    updateParts();\n    updateDebris();','    if(gmode==GM_DERBY)gsUpdate();\n    updateParts();\n    updateDebris();')
    once('    drawParticles();','    drawParticles();\n    if(state!=ST_MENU && gmode==GM_DERBY)gsDrawFx();')
    once('    mrInitTex();','    mrInitTex();\n    gsInitTex();')
    once('static const unsigned char themeSky[5]    = { TX_SKY_FOREST, TX_SKY_DESERT, TX_SKY_FOREST, TX_SKY_DESERT, TX_SKY_FOREST };','static const unsigned char themeSky[5]    = { TX_SKY_FOREST, TX_SKY_FOREST, TX_SKY_FOREST, TX_SKY_DESERT, TX_SKY_FOREST };')
    # One active derby map. Keep indices 2..4 as they were for Desert/Forest/Harvest.
    once('            else mapSel^=1;','            else mapSel=0;')
    once('    mapId=map; gmode=(map<2)?GM_DERBY:GM_RACE;', '    if(map<2)map=0;\n    mapId=map; gmode=(map<2)?GM_DERBY:GM_RACE;')
    once('lastMap=(modeSel==0)?2+mapSel:mapSel;','lastMap=(modeSel==0)?2+mapSel:0;')
    once('if(menuScr==SC_MAPS) return modeSel==0?2+mapSel:mapSel;','if(menuScr==SC_MAPS) return modeSel==0?2+mapSel:0;')
    block('hudMaps','''static void hudMaps(void){
    char b[32];
    if(modeSel==0){v10HudTrack();return;}
    if(setOpen){hudSettings();return;}
    hcopy(menuBg,0,HUDH);hHeader("SELECT DERBY");
    hrect(176,5,74,14,C15(110,40,24));hframe(176,5,74,14,COL_EDGE);htextS(181,8,"Y SET",COL_WHITE,1);
    hrect(6,29,108,68,COL_YEL);hCarPic(8,31,104,64,gsCover,0);
    hrect(119,28,133,88,C15(27,30,35));hframe(119,28,133,88,COL_EDGE);
    htextS(123,33,"GAS STATION",COL_YEL,1);htextS(123,44,"DERBY",COL_YEL,1);
    htextS(123,60,"OPEN YARD",COL_CREAM,1);htextS(123,71,"BREAKABLE",COL_CREAM,1);htextS(123,82,"CANOPIES",COL_CREAM,1);
    siprintf(b,"BOTS: %d",botsN);htextS(8,104,b,COL_CREAM,1);
    htextS(8,116,"AI:",COL_CREAM,1);htextS(40,116,diffName[diff],COL_WHITE,1);
    hFooter("SELECT","BACK",'B');
}''')
    # Preserve V10 touch handling for races; change only derby tile navigation.
    once('''        else for(i=0;i<2;i++){
            int x=i?134:10, m=i+((modeSel==0&&mapSel==2)?1:0);
            if(tx>=x&&tx<x+112&&ty>=32&&ty<110){ if(mapSel==m) menuOk(); else { mapSel=m; sndUi(0); } hudTimer=0; }
        }''','''        else if(ty>=29&&ty<126){mapSel=0;menuOk();hudTimer=0;}''')
    # HUD header too long with "DERBY GAS STATION DERBY"; use title directly.
    once('siprintf(b,"%s  %s",TESTRUN?"TEST":(gmode==GM_DERBY?"DERBY":"RALLY"),mapName[mapId]);','if(gmode==GM_DERBY)siprintf(b,"GAS STATION DERBY");else siprintf(b,"%s  %s",TESTRUN?"TEST":"RALLY",mapName[mapId]);')
    return m
