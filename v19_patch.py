"""Append Lentus at 25; enable the existing Vexter XS at 24."""
import re

def apply_v19(m,d,a):
    def table(s,name,v):
        pat=r'(\b'+name+r'\[NCARDEF\]\s*=\s*\{)([^}]+)(\})'
        found=list(re.finditer(pat,s))
        if len(found)!=1:raise RuntimeError('V19 missing table '+name)
        q=found[0];ls=[x.strip() for x in q[2].split(',') if x.strip()]
        if len(ls)==26:
            if ls[-1]!=v:raise RuntimeError('V19 unexpected Lentus entry '+name)
            return s
        if len(ls)!=25:raise RuntimeError('V19 unexpected table size '+name)
        if name=='carVmax':ls[24]='44.0f'
        ls.append(v)
        return s[:q.start(2)]+','.join(ls)+s[q.end(2):]
    def one(s,old,new):
        if new in s:return s
        if s.count(old)!=1:raise RuntimeError('V19 missing/ambiguous anchor: '+old)
        return s.replace(old,new,1)
    m=table(m,'carVmax','44.8f');m=table(m,'modelHit','1.0f')
    a=table(a,'engHi','245');a=table(a,'engModel','2')
    m=one(m,'for(i=0;i<NCARPLAY;i++) hrect(32+i*8,164,5,3,i==carSel?COL_YEL:C15(96,96,102));','for(i=0;i<NCARPLAY;i++) hrect(24+i*8,164,5,3,i==carSel?COL_YEL:C15(96,96,102)); /* V19: 26 selectable */')
    d=one(d,'MD_CRUSADER, MD_SCORPION, MD_VEXTER_XS };','MD_CRUSADER, MD_SCORPION, MD_VEXTER_XS, MD_LENTUS };')
    d=one(d,'{MD_ROAMER, MD_NEVADA, MD_ROADKING}, {SK_SALLY_ROAMER, SK_SALLY_NEVADA, SK_SALLY_RK}','{MD_ROAMER, MD_LENTUS, MD_ROADKING}, {SK_SALLY_ROAMER, -1, SK_SALLY_RK}')
    # No source models for Fortune, Shaker, Speedevil, Ventura: retain existing fallbacks.
    return m,d,a
