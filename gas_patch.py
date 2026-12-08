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

_apply_gas_v11 = apply_gas
def apply_gas(m):
    m = _apply_gas_v11(m)
    if '/* V12_GAS_FREE_DRIVE */' in m: return m
    def once(a,b):
        nonlocal m
        if m.count(a)!=1: raise RuntimeError(f'V12 gas source anchor {a[:100]!r}: {m.count(a)} matches')
        m=m.replace(a,b,1)
    once('"GAS STATION DERBY", "RESERVED"','"GAS STATION", "RESERVED"')
    once('#define TESTRUN (gmode==GM_RACE && testMode)', '#define TESTRUN (gmode==GM_RACE && testMode)\n/* V12_GAS_FREE_DRIVE */\n#define GS_FREE_DRIVE (gmode==GM_DERBY && mapId==0)')
    once('if(gmode==GM_RACE){                              /* race: much higher top speeds; rivals are never slower than 95% of YOUR car */','if(gmode==GM_RACE||GS_FREE_DRIVE){               /* normal car speed in free drive */')
    once('    ncars=1+botsN; playerIdx=0; assignDrivers();','    ncars=1; playerIdx=0; assignDrivers(); /* standalone Gas Station free drive */')
    once('if(gmode==GM_DERBY && state==ST_PLAY && frameNo>16200', 'if(gmode==GM_DERBY && !GS_FREE_DRIVE && state==ST_PLAY && frameNo>16200')
    once('if(gmode==GM_DERBY && state==ST_PLAY){', 'if(gmode==GM_DERBY && !GS_FREE_DRIVE && state==ST_PLAY){')
    once('else if(countAlive()==1) endGame("YOU WIN!","Last car standing");','else if(!GS_FREE_DRIVE && countAlive()==1) endGame("YOU WIN!","Last car standing");')
    once('if(gmode==GM_DERBY)siprintf(b,"GAS STATION DERBY");','if(GS_FREE_DRIVE)siprintf(b,"GAS STATION");else if(gmode==GM_DERBY)siprintf(b,"DERBY");')
    once('"SINGLE RACE","SINGLE DERBY","OPTIONS"','"SINGLE RACE","GAS STATION","OPTIONS"')
    once('siprintf(b,"LAST CAR RUNNING WINS");','siprintf(b,"FREE DRIVE AND DESTRUCTION");')
    once('hHeader("SELECT DERBY");','hHeader("FREE DRIVE");')
    once('hrect(176,5,74,14,C15(110,40,24));hframe(176,5,74,14,COL_EDGE);htextS(181,8,"Y SET",COL_WHITE,1);','')
    once('htextS(123,44,"DERBY",COL_YEL,1);','htextS(123,44,"FREE DRIVE",COL_YEL,1);')
    once('siprintf(b,"BOTS: %d",botsN);htextS(8,104,b,COL_CREAM,1);\n    htextS(8,116,"AI:",COL_CREAM,1);htextS(40,116,diffName[diff],COL_WHITE,1);','htextS(8,104,"NO TIMER / NO LAPS",COL_CREAM,1);')
    once('if(down&KEY_Y){ setOpen^=1;','if((down&KEY_Y)&&modeSel==0){ setOpen^=1;')
    once('} else if(tx>=176&&ty<22){ setOpen=1; setSel=0; sndUi(1); hudTimer=0; }','} else if(tx>=176&&ty<22){ return; }')
    once('if(TESTRUN){                                          /* TEST DRIVE:', 'if(TESTRUN||GS_FREE_DRIVE){                           /* TEST DRIVE:')
    once('if(strlen(cd->name)<=9) htextS(140,127,cd->name,COL_WHITE,2);','if(strlen(cd->name)<=7) htextS(140,127,cd->name,COL_WHITE,2);')
    once('paused?"GAME PAUSED":(derby?"DERBY RESULTS":"RACE RESULTS")','paused?"GAME PAUSED":(GS_FREE_DRIVE?"GAS STATION":(derby?"DERBY RESULTS":"RACE RESULTS"))')
    once('paused?(TESTRUN?"TEST DRIVE":"CURRENT STANDINGS")','paused?((TESTRUN||GS_FREE_DRIVE)?"FREE DRIVE":"CURRENT STANDINGS")')
    once('    if(TESTRUN){\n        const CarDef *cd=&carDefs[carSel];','    if(TESTRUN||GS_FREE_DRIVE){\n        const CarDef *cd=&carDefs[carSel];')
    return m

_apply_gas_v12 = apply_gas

def apply_gas(m):
    """V13: Wrecking default, optional timed Derby. Both score-based."""
    m = _apply_gas_v12(m)
    if '/* V13_ARENA_MODES */' in m:
        if not all(s in m for s in ('gsScoreHit(','gsFinishArena();','gsMode=0','gsMatchTicks++')):raise RuntimeError('Incomplete V13 arena patch')
        return m
    def once(a,b):
        nonlocal m
        if m.count(a)!=1:raise RuntimeError(f'V13 source anchor {a[:100]!r}: {m.count(a)} matches')
        m=m.replace(a,b,1)
    once('#define GS_FREE_DRIVE (gmode==GM_DERBY && mapId==0)', '''/* V13_ARENA_MODES */
static int gsMode=0; /* 0: Wrecking, 1: timed Derby */
static int gsMatchTicks;
#define GS_TIMED (gmode==GM_DERBY && gsMode==1)
#define GS_MATCH_LIMIT (270*60)
#define GS_WRECK_POINTS 1000
#include "arena_score.h"''')
    # Restore bots in both arena modes, independent of race Test Drive.
    once('    ncars=1; playerIdx=0; assignDrivers(); /* standalone Gas Station free drive */','    ncars=1+((botsN<1)?1:((botsN>7)?7:botsN)); playerIdx=0; assignDrivers();')
    once('if(gmode==GM_RACE||GS_FREE_DRIVE){               /* normal car speed in free drive */','if(gmode==GM_RACE){                              /* retain normal race speed calibration */')
    # Add fractional actual damage accumulator, so repeated tiny hits cannot inflate score.
    once('int   sCrash, sWreck, sBonus;','int   sCrash, sWreck, sBonus;\n    float gsDamage;')
    once('    if(hitAtk>=0 && hitAtk<ncars && c->alive && hitAtk!=(int)(c-cars)) cars[hitAtk].sCrash+=(int)(dmg+0.5f);\n','')
    once('    c->hp-=dmg;', '''    if(gmode==GM_DERBY && state==ST_PLAY && hitSrc==SRC_CAR && hitAtk>=0 && hitAtk<ncars && hitAtk!=(int)(c-cars)){
        Car *att=&cars[hitAtk];
        gsScoreHit(&att->gsDamage,&att->sCrash,&att->sWreck,c->hp,dmg);
    }
    c->hp-=dmg;''')
    once('        if(hitAtk>=0 && hitAtk<ncars && hitAtk!=(int)(c-cars)) cars[hitAtk].sWreck+=5;\n','')
    once('if(dmg>0.0f){ hitSrc=SRC_CAR; hitAtk=(int)(b-cars); hitFx(a,dmg*sqrtf(mb/ma)*b->kHit,nx,nz); hitAtk=(int)(a-cars); hitFx(b,dmg*sqrtf(ma/mb)*a->kHit,-nx,-nz); hitAtk=-1;', '''if(dmg>0.0f){
            /* Both alive flags are captured before damage, allowing a simultaneous double wreck. */
            int aa=a->alive,bb=b->alive;
            hitSrc=SRC_CAR; hitAtk=bb?(int)(b-cars):-1; hitFx(a,dmg*sqrtf(mb/ma)*b->kHit,nx,nz);
            hitSrc=SRC_CAR; hitAtk=aa?(int)(a-cars):-1; hitFx(b,dmg*sqrtf(ma/mb)*a->kHit,-nx,-nz); hitAtk=-1;''')
    once('if(gmode==GM_DERBY && a->alive && b->alive) a->contactT=b->contactT=(float)(CONTACT_SEC*60);','if(GS_TIMED && a->alive && b->alive && -rvn>2.0f) a->contactT=b->contactT=(float)(CONTACT_SEC*60);')
    once('    v10LapReset();\n    memset(parts,0,sizeof(parts));','    v10LapReset();\n    gsMatchTicks=0;\n    memset(parts,0,sizeof(parts));')
    once('cars[i].sCrash=0; cars[i].sWreck=0; cars[i].sBonus=0;','cars[i].sCrash=0; cars[i].sWreck=0; cars[i].sBonus=0; cars[i].gsDamage=0.0f;')
    once('            c->sBonus=(c->alive && countAlive()==1)?15:0;                       /* last one standing */\n            endKey[i]=(float)(c->sCrash+c->sWreck+c->sBonus)+(c->alive?0.5f:0.0f);','            c->sBonus=0;\n            endKey[i]=(float)gsScoreKey(c->sCrash,c->sWreck,c->dq);')
    once('static void updatePlay(u32 held,u32 down)\n{','''static void gsFinishArena(void){
    int i, mine=gsScoreTotal(cars[playerIdx].sCrash,cars[playerIdx].sWreck), best=-1, tied=0;
    char msg[32];
    for(i=0;i<ncars;i++){
        int score=gsScoreTotal(cars[i].sCrash,cars[i].sWreck);
        if(!cars[i].dq && score>best)best=score;
    }
    for(i=0;i<ncars;i++)if(!cars[i].dq && gsScoreTotal(cars[i].sCrash,cars[i].sWreck)==best)tied++;
    if(best<0){endGame("NO WINNER","ALL DISQUALIFIED");return;}
    siprintf(msg,"SCORE %d / BEST %d",mine,best);
    endGame(cars[playerIdx].dq?"DISQUALIFIED":(mine==best?(tied>1?"DRAW!":"YOU WIN!"):"DERBY FINISHED"),msg);
}
static void updatePlay(u32 held,u32 down)
{''')
    # Eliminate the old arbitrary sudden death damage. Physics steps, not rendered frames.
    once('''    /* derby sudden death: after 4.5 minutes every surviving car slowly burns, so a match always ends */
    if(gmode==GM_DERBY && !GS_FREE_DRIVE && state==ST_PLAY && frameNo>16200 && (frameNo%60)==0){
        hitSrc=SRC_NONE;
        for(i=0;i<ncars;i++) hitFx(&cars[i],3.0f,0.0f,0.0f);
    }''','    if(gmode==GM_DERBY && state==ST_PLAY && gsMatchTicks<GS_MATCH_LIMIT)gsMatchTicks++;')
    once('if(gmode==GM_DERBY && !GS_FREE_DRIVE && state==ST_PLAY){','if(GS_TIMED && state==ST_PLAY){')
    once('''            if(!p->alive) endGame(p->dq?"DISQUALIFIED!":"YOU ARE WRECKED!",p->dq?"You touched nobody in time":"Better luck next time");
            else if(!GS_FREE_DRIVE && countAlive()==1) endGame("YOU WIN!","Last car standing");''','''            /* A wrecked player keeps their score; the remaining AI finish the match. */
            if(gsArenaDone(countAlive(),GS_TIMED,gsMatchTicks,GS_MATCH_LIMIT))gsFinishArena();''')
    # Menu: single arena with the exact map title, selectable modes by Y or touch.
    once('"SINGLE RACE","GAS STATION","OPTIONS"','"SINGLE RACE","SINGLE DERBY","OPTIONS"')
    once('siprintf(b,"FREE DRIVE AND DESTRUCTION");','siprintf(b,"SCORE AND WRECKS");')
    once('hHeader("FREE DRIVE");','hHeader("SELECT DERBY");\n    hrect(176,5,74,14,C15(110,40,24));hframe(176,5,74,14,COL_EDGE);htextS(181,8,"Y SET",COL_WHITE,1);')
    once('htextS(123,44,"FREE DRIVE",COL_YEL,1);','htextS(123,44,"DERBY",COL_YEL,1);')
    once('htextS(8,104,"NO TIMER / NO LAPS",COL_CREAM,1);','''htextS(8,104,gsMode?"MODE: DERBY":"MODE: WRECKING",COL_CREAM,1);
    siprintf(b,"BOTS: %d",botsN);htextS(8,116,b,COL_CREAM,1);
    htextS(8,128,gsMode?"CONTACT TIMER ON":"NO CONTACT TIMER",COL_CREAM,1);''')
    once('if((down&KEY_Y)&&modeSel==0){ setOpen^=1;','if(down&KEY_Y){ setOpen^=1;')
    once('static int setRows(void){ return (modeSel==0)?4:2; }','static int setRows(void){ return (modeSel==0)?4:3; }')
    once('    else if(race && setSel==3) testMode^=1;','    else if(race && setSel==3) testMode^=1;\n    else if(!race && setSel==2) gsMode^=1;')
    once('hOptRow(108,setSel==3,"TEST DRIVE"); hOptValue(108,setSel==3,testMode?"<  ON  >":"<  OFF  >");\n    }','hOptRow(108,setSel==3,"TEST DRIVE"); hOptValue(108,setSel==3,testMode?"<  ON  >":"<  OFF  >");\n    } else {\n        hOptRow(82,setSel==2,"GAME MODE");hOptValue(82,setSel==2,gsMode?"< DERBY >":"< WRECKING >");\n        htextC(128,115,gsMode?"45S CONTACT / 4:30 MATCH":"NO CONTACT TIMER",COL_CREAM,1);\n    }')
    once('if(GS_FREE_DRIVE)siprintf(b,"GAS STATION");else if(gmode==GM_DERBY)siprintf(b,"DERBY");','if(gmode==GM_DERBY)siprintf(b,"GAS STATION DERBY");')
    # Remove the free-drive HUD and results, preserve race Test Drive.
    once('if(TESTRUN||GS_FREE_DRIVE){                           /* TEST DRIVE:', 'if(TESTRUN){                                          /* TEST DRIVE:')
    once('paused?"GAME PAUSED":(GS_FREE_DRIVE?"GAS STATION":(derby?"DERBY RESULTS":"RACE RESULTS"))','paused?"GAME PAUSED":(derby?"DERBY RESULTS":"RACE RESULTS")')
    once('paused?((TESTRUN||GS_FREE_DRIVE)?"FREE DRIVE":"CURRENT STANDINGS")','paused?(TESTRUN?"TEST DRIVE":"CURRENT STANDINGS")')
    once('    if(TESTRUN||GS_FREE_DRIVE){\n        const CarDef *cd=&carDefs[carSel];','    if(TESTRUN){\n        const CarDef *cd=&carDefs[carSel];')
    once('''        int low=(p->contactT<10.0f*60.0f && state==ST_PLAY && (frameNo&16));
        hInfoBand(88,"REMAINING");     hFrac(140,98,countAlive(),ncars,COL_ORANGE);
        hInfoBand(117,"CONTACT TIMER"); hTimeVal(140,127,(int)p->contactT,low?COL_RED:COL_ORANGE);''','''        int low=(p->contactT<10.0f*60.0f && state==ST_PLAY && (frameNo&16));
        hInfoBand(88,"SCORE");siprintf(b,"%d",gsScoreTotal(p->sCrash,p->sWreck));htextS(140,98,b,COL_ORANGE,2);
        if(GS_TIMED){
            hInfoBand(117,"CONTACT TIMER");hTimeVal(140,127,(int)p->contactT,low?COL_RED:COL_ORANGE);
        }else{
            hInfoBand(117,"WRECKS");siprintf(b,"%d",p->sWreck);htextS(140,127,b,COL_ORANGE,2);
        }
        siprintf(b,"LEFT %d/%d  W:%d",countAlive(),ncars,p->sWreck);htextS(8,144,b,COL_WHITE,1);
        if(GS_TIMED){int sec=(GS_MATCH_LIMIT-gsMatchTicks+59)/60;siprintf(b,"TIME %d:%02d",sec/60,sec%60);htextS(8,156,b,COL_CREAM,1);}
        if(!p->alive && state==ST_PLAY)htextC(128,181,p->dq?"DQ - WATCHING MATCH":"WRECKED - WATCHING MATCH",COL_CREAM,1);''')
    once('if(derby){ htextR(128,28,"CRASH",COL_YEL,1); htextR(170,28,"WRECK",COL_YEL,1); htextR(212,28,"BONUS",COL_YEL,1); htextR(254,28,"TOTAL",COL_YEL,1); }','if(derby){ htextR(166,28,"DMG",COL_YEL,1); htextR(207,28,"WRECK",COL_YEL,1); htextR(254,28,"TOTAL",COL_YEL,1); }')
    once('''            siprintf(b,"%d",c->sCrash); htextR(128,y,b,col,1);
            siprintf(b,"%d",c->sWreck); htextR(170,y,b,col,1);
            siprintf(b,"%d",c->sBonus); htextR(212,y,b,col,1);
            siprintf(b,"%d",c->sCrash+c->sWreck+c->sBonus); htextR(254,y,b,col,1);''','''            siprintf(b,"%d",c->sCrash); htextR(166,y,b,col,1);
            siprintf(b,"%d",c->sWreck); htextR(207,y,b,col,1);
            siprintf(b,"%d",gsScoreTotal(c->sCrash,c->sWreck)); htextR(254,y,b,col,1);''')
    # Names may extend into numeric columns on DS. Truncate only arena scoreboard display.
    once('        htextS(24,y,driverOf(endRows[i]),col,1);','        if(derby){char name[14];snprintf(name,sizeof name,c->dq?"%.10s DQ":"%.13s",driverOf(endRows[i]));htextS(24,y,name,col,1);}\n        else htextS(24,y,driverOf(endRows[i]),col,1);')
    once('"UP DOWN: ROW   LEFT RIGHT: CHANGE"','"UP/DOWN ROW  LEFT/RIGHT VALUE"')
    once('        if(setOpen){\n            int rows=setRows();\n            for(i=0;i<rows;i++) if(ty>=30+i*26&&ty<52+i*26){ setSel=i; setChange(tx<128?-1:1); sndUi(0); }\n        } else if(tx>=176&&ty<22){ return; }', '        if(tx>=176&&ty<22){ setOpen^=1;setSel=0;sndUi(1);hudTimer=0; }\n        else if(setOpen){\n            int rows=setRows();\n            for(i=0;i<rows;i++) if(ty>=30+i*26&&ty<52+i*26){ setSel=i; setChange(tx<128?-1:1); sndUi(0); }\n        }')
    # Spectator camera follows a surviving bot without changing the player index or score.
    once('        Car *p=&cars[playerIdx];\n        float s,c;', '        Car *p=&cars[playerIdx];\n        float s,c;\n        if(gmode==GM_DERBY && !p->alive && state==ST_PLAY){int j;for(j=0;j<ncars;j++)if(cars[j].alive){p=&cars[j];break;}}')
    once('fpEff=(state==ST_END)?0:camMode;', 'fpEff=(state==ST_END || p!=&cars[playerIdx])?0:camMode;')
    if 'GS_FREE_DRIVE' in m:raise RuntimeError('V13 leftover free-drive state')
    return m


_apply_gas_v13 = apply_gas
def apply_gas(m):
    m=_apply_gas_v13(m)
    if '/* V14_PARKING_LOT */' in m:return m
    def once(a,b):
        nonlocal m
        if m.count(a)!=1:raise RuntimeError(f'V14 anchor {a[:90]!r}: {m.count(a)} matches')
        m=m.replace(a,b,1)
    once('"GAS STATION", "RESERVED"','"GAS STATION", "PARKING LOT"')
    once('static void buildArena(int map){(void)map;gsBuild();}','/* V14_PARKING_LOT */\n#include "parkinglot.h"\nstatic void buildArena(int map){if(map==1)plBuild();else gsBuild();}')
    once('float safeR=gsSpawnRadius(a,spawnR);','if(gsMall)a+=0.31f;\n        float safeR=gsSpawnRadius(a,spawnR);')
    once('static void drawArena(void){gsDrawArena();}','#include "parkinglot_render.h"\nstatic void drawArena(void){if(mapId==1)plDrawArena();else gsDrawArena();}')
    once('    if(map<2)map=0;\n','    if(map<0 || map>4)map=0;\n')
    once('lastMap=(modeSel==0)?2+mapSel:0;','lastMap=(modeSel==0)?2+mapSel:mapSel;')
    once('if(menuScr==SC_MAPS) return modeSel==0?2+mapSel:0;','if(menuScr==SC_MAPS) return modeSel==0?2+mapSel:mapSel;')
    once('            else mapSel=0;','            else mapSel^=1;')
    once('        else if(ty>=29&&ty<126){mapSel=0;menuOk();hudTimer=0;}','        else if(ty>=29&&ty<100){int next=tx>=128;if(next==mapSel)menuOk();else{mapSel=next;sndUi(0);}hudTimer=0;}')
    once('    hrect(6,29,108,68,COL_YEL);hCarPic(8,31,104,64,gsCover,0);\n    hrect(119,28,133,88,C15(27,30,35));hframe(119,28,133,88,COL_EDGE);\n    htextS(123,33,"GAS STATION",COL_YEL,1);htextS(123,44,"DERBY",COL_YEL,1);\n    htextS(123,60,"OPEN YARD",COL_CREAM,1);htextS(123,71,"BREAKABLE",COL_CREAM,1);htextS(123,82,"CANOPIES",COL_CREAM,1);','    hrect(6,29,108,68,mapSel==0?COL_YEL:COL_EDGE);hCarPic(8,31,104,64,gsCover,mapSel==0?0:3);\n    hrect(142,29,108,68,mapSel==1?COL_YEL:COL_EDGE);hCarPic(144,31,104,64,plCover,mapSel==1?0:3);\n    htextC(60,99,"GAS STATION",mapSel==0?COL_YEL:COL_CREAM,1);\n    htextC(196,99,"PARKING LOT",mapSel==1?COL_YEL:COL_CREAM,1);')
    once('htextS(8,104,gsMode?"MODE: DERBY":"MODE: WRECKING",COL_CREAM,1);','htextS(8,114,gsMode?"MODE: DERBY":"MODE: WRECKING",COL_CREAM,1);')
    once('siprintf(b,"BOTS: %d",botsN);htextS(8,116,b,COL_CREAM,1);','siprintf(b,"BOTS: %d",botsN);htextS(8,126,b,COL_CREAM,1);')
    once('htextS(8,128,gsMode?"CONTACT TIMER ON":"NO CONTACT TIMER",COL_CREAM,1);','htextS(8,138,gsMode?"CONTACT TIMER ON":"NO CONTACT TIMER",COL_CREAM,1);')
    once('if(gmode==GM_DERBY)siprintf(b,"GAS STATION DERBY");','if(gmode==GM_DERBY)siprintf(b,"%s",mapName[mapId]);')
    return m
