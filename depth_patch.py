#!/usr/bin/env python3
"""V15 map depth/geometry corrections. Exact anchors; patch staged sources only."""
MAIN_MARK='/* V15_MAP_DEPTH */'
MAPS_MARK='/* V15_FOREST_SEAMS */'

def replace_once(s,a,b):
    if s.count(a)!=1:raise RuntimeError(f'V15 anchor {a[:100]!r}: found {s.count(a)}, expected 1')
    return s.replace(a,b,1)

MAIN_EDITS=[
    ('glFlush(0);','glFlush(GL_WBUFFERING); '+MAIN_MARK),
    # Lower visual backing plane, not collision surface. Avoid shallow dips intersecting backing tiles.
    ('floattof32(pass==4?-0.12f:-0.25f)','floattof32(pass==4?-0.43f:-0.55f)'),
    ('floattof32(mapId==3?-0.9f:-0.25f),inttof32(j*24+12)','floattof32(mapId==3?-0.9f:-0.55f),inttof32(j*24+12)'),
]
MAPS_EDITS=[
    # The original padded every single subdivision; the overlap caused z fighting at their boundaries.
    ('static float fmPad=0.0f;',MAPS_MARK+'\nstatic float fmPad=0.0f;'),
    ('fmPad=0.012f; fmAdd(FG_GRASS,i,c,g0,g1,0,1100,255,255,255);','fmPad=0.0f; fmAdd(FG_GRASS,i,c,g0,g1,0,1100,255,255,255);'),
    ('fmPad=(type==FT_ROCKW||type==FT_ROCKL||type==FT_ROCKB||type==FT_HILL)?0.012f:0.0f;','fmPad=0.0f;'),
    ('s[0]=s0-fmPad; t[0]=t0-fmPad; s[1]=s1+fmPad; t[1]=t0-fmPad; s[2]=s1+fmPad; t[2]=t1+fmPad; s[3]=s0-fmPad; t[3]=t1+fmPad;','s[0]=s0; t[0]=t0; s[1]=s1; t[1]=t0; s[2]=s1; t[2]=t1; s[3]=s0; t[3]=t1;'),
    # Round in world space before subtracting the per-face origin, to share exact fixed-point boundary vertices.
    ('for(k=0;k<4;k++){ q->v[k*3]=(short)cl16(c[k][0]-cx); q->v[k*3+1]=(short)cl16(c[k][1]-cy); q->v[k*3+2]=(short)cl16(c[k][2]-cz); }',
     'for(k=0;k<4;k++){\n        int vx=floattof32(c[k][0])-q->tx,vy=floattof32(c[k][1])-q->ty,vz=floattof32(c[k][2])-q->tz;\n        q->v[k*3]=(short)(vx>32500?32500:vx<-32500?-32500:vx);\n        q->v[k*3+1]=(short)(vy>32500?32500:vy<-32500?-32500:vy);\n        q->v[k*3+2]=(short)(vz>32500?32500:vz<-32500?-32500:vz);\n    }'),
    # Backing grass below the road edge, not competing with the driving surface.
    ('fmP(c[0],i,sd,VERGE0,0.0f); fmP(c[1],j,sd,VERGE0,0.0f); fmP(c[2],j,sd,VERGE1,0.0f); fmP(c[3],i,sd,VERGE1,0.0f);',
     'fmP(c[0],i,sd,VERGE0,-0.06f); fmP(c[1],j,sd,VERGE0,-0.06f); fmP(c[2],j,sd,VERGE1,-0.06f); fmP(c[3],i,sd,VERGE1,-0.06f);'),
    # Do not layer the glass on a complete frame quad; build frame around glass with one plane.
    ('fmWallQ(i,sd,wall,f-1.15f,f+1.15f,1.85f,3.55f,214,210,200);          /* frame */\n        fmWallQ(i,sd,wall-0.04f,f-0.95f,f+0.95f,2.05f,3.35f,34,42,52);       /* glass */',
     'if(f+1.15f>hl*0.82f-1.2f && f-1.15f<hl*0.82f+1.2f) continue; /* door occupies this bay */\n        fmWallQ(i,sd,wall,f-1.15f,f+1.15f,1.85f,2.05f,214,210,200);\n        fmWallQ(i,sd,wall,f-1.15f,f+1.15f,3.35f,3.55f,214,210,200);\n        fmWallQ(i,sd,wall,f-1.15f,f-0.95f,2.05f,3.35f,214,210,200);\n        fmWallQ(i,sd,wall,f+0.95f,f+1.15f,2.05f,3.35f,214,210,200);\n        fmWallQ(i,sd,wall,f-0.95f,f+0.95f,2.05f,3.35f,34,42,52);'),
]

def apply_depth(main,maps):
    if MAIN_MARK not in main:
        for a,b in MAIN_EDITS:main=replace_once(main,a,b)
    if MAPS_MARK not in maps:
        for a,b in MAPS_EDITS:maps=replace_once(maps,a,b)
    return main,maps
