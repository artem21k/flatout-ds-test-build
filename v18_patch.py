"""V18 integration on the V17 staged source; preserves old indices 0..19."""
import re

def extend_table(src,name,extra,marker=False):
    pat=r'(\b'+name+r'\[NCARDEF\]\s*=\s*\{)([^}]+)(\})'
    matches=list(re.finditer(pat,src))
    if len(matches)!=1: raise RuntimeError('V18 table missing or ambiguous: '+name)
    m=matches[0]; a=[v.strip() for v in m[2].split(',') if v.strip()]
    if len(a)==25: return src
    if len(a)!=21: raise RuntimeError(f'V18 {name}: expected 21 or 25 values, got {len(a)}')
    a=a[:20]+list(extra)+a[20:]
    return src[:m.start(2)]+','.join(a)+src[m.end(2):]

def apply_v18(m,d,au):
    def one(src,old,new,tag):
        if new in src:return src
        if src.count(old)!=1:raise RuntimeError(f'V18 {tag}: {src.count(old)} anchors')
        return src.replace(old,new,1)
    m=extend_table(m,'carVmax',('36.2f','39.8f','40.2f','43.8f'))
    m=extend_table(m,'modelHit',('1.0f','1.0f','1.0f','1.0f'))
    au=extend_table(au,'engHi',('276','250','245','265'))
    au=extend_table(au,'engModel',('3','1','2','4'))
    # Flatmobile nominal speed: technical table is authoritative; legacy array stays coherent.
    def caps(x):
        v=x[2].split(',');v[7]='109.8f';return x[1]+','.join(v)+x[3]
    m,n=re.subn(r'(\bcarVmax\[NCARDEF\]\s*=\s*\{)([^}]+)(\})',caps,m);assert n==1
    m=one(m,'for(i=0;i<NCARPLAY;i++) hrect(48+i*8,164,5,3,i==carSel?COL_YEL:C15(96,96,102));','for(i=0;i<NCARPLAY;i++) hrect(32+i*8,164,5,3,i==carSel?COL_YEL:C15(96,96,102));','24 garage markers')
    # Flatmobile has a special arcade powertrain. Scale driven-axle longitudinal
    # traction only, not the lateral friction or braking, so it remains hard to steer.
    m=one(m,'    const int ng=spec->valid?spec->gears:5;','    /* V18_NEW_CARS */\n    const float flatLong=(c->model==7)?3.2f:1.0f;\n    const int ng=spec->valid?spec->gears:5;','Flatmobile longitudinal grip')
    m=one(m,'Td=TRACTION_K*mu*GW*Wd*dfo,','Td=TRACTION_K*mu*GW*Wd*dfo*flatLong,','Flatmobile traction')
    m=one(m,'lim=0.98f*Gr; Fxr=clampf(Fxr,-lim,lim);','lim=0.98f*Gr; Fxr=clampf(Fxr,-lim,lim*((Fxr>0.0f)?flatLong:1.0f));','rear longitudinal limit')
    # Reassign only rivals for newly available models; leave personalities unchanged.
    d=one(d,'MD_LANCEA, MD_SPLITTER, MD_VENOM, MD_VEXTER_XS };','MD_LANCEA, MD_SPLITTER, MD_VENOM, MD_CTR, MD_SWITCHBLADE, MD_CRUSADER, MD_SCORPION, MD_VEXTER_XS };','new driver model enum')
    for old,new in [
        ('{MD_BLASTER_XL, MD_NEVADA, MD_CANYON}, {-1, SK_FRANK_NEVADA, SK_FRANK_CANYON}','{MD_BLASTER_XL, MD_NEVADA, MD_CRUSADER}, {-1, SK_FRANK_NEVADA, -1}'),
        ('{MD_CHILI, MD_INSETTA, MD_CANYON}, {-1, SK_SOFIA_INSETTA, SK_SOFIA_CANYON}','{MD_CHILI, MD_CTR, MD_CANYON}, {-1, -1, SK_SOFIA_CANYON}'),
        ('{MD_MALICE, MD_BULLET_RACE, MD_BULLET}, {SK_RAY_MALICE, -1, SK_RAY_BULLET}','{MD_MALICE, MD_BULLET_RACE, MD_SCORPION}, {SK_RAY_MALICE, -1, -1}'),
        ('{MD_MALICE, MD_LANCEA, MD_CHILI_PEPPER}, {SK_KATYA_MALICE, -1, -1}','{MD_SWITCHBLADE, MD_LANCEA, MD_CHILI_PEPPER}, {-1, -1, -1}')]:
        d=one(d,old,new,'rival model assignment')
    return m,d,au
