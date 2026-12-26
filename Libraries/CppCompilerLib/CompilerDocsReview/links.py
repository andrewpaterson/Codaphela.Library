import os, re, sys, unicodedata
ROOT='/home/andrew/Codaphela'
import yaml
class L(yaml.SafeLoader): pass
L.add_multi_constructor('tag:yaml.org,2002:python/name:', lambda l,s,n: None)
cfg=yaml.load(open(ROOT+'/HCP65/Website/mkdocs.yml'),Loader=L)
site={}  # site path -> real path
for s in cfg['extra']['sources']:
    base=os.path.join(ROOT,s['folder'])
    for d,_,fs in os.walk(base):
        for f in fs:
            p=os.path.join(d,f)
            rel=os.path.normpath(os.path.join(s.get('site',''),os.path.relpath(p,base)))
            site[rel]=p
def slug(t):
    t=re.sub(r'`([^`]*)`',lambda m:m.group(1).replace('<','').replace('>',''),t); t=re.sub(r'<[^>]+>','',t)
    t=re.sub(r'\[`?([^\]`]*)`?\](\([^)]*\))?',r'\1',t)   # links / references
    t=re.sub(r'`#!\w+ ([^`]*)`',r'\1',t)
    t=t.replace('`','')
    t=re.sub(r'\{[^}]*\}\s*$','',t)
    t=unicodedata.normalize('NFKD',t).encode('ascii','ignore').decode()
    t=re.sub(r'[^\w\s-]','',t).strip().lower()
    return re.sub(r'[-\s]+','-',t)
anch={}
def anchors(sp):
    if sp in anch: return anch[sp]
    a=set(); seen={}
    infence=False
    for line in open(site[sp],encoding='utf-8'):
        if line.lstrip().startswith('```'): infence=not infence
        if infence: continue
        m=re.match(r'^(#{1,6})\s+(.*?)\s*#*\s*$',line)
        if m:
            t=m.group(2)
            mm=re.search(r'\{[^}]*#([\w-]+)[^}]*\}\s*$',t)
            s=mm.group(1) if mm else slug(t)
            if s in seen:
                seen[s]+=1; s2='%s_%d'%(s,seen[s]); a.add(s2)
            else:
                seen[s]=0; a.add(s)
        for m in re.finditer(r'(?:id|name)="([^"]+)"',line): a.add(m.group(1))
        for m in re.finditer(r'\{[^}]*#([\w-]+)[^}]*\}',line): a.add(m.group(1))
    anch[sp]=a; return a
bad=0
for sp in sorted(site):
    if not sp.startswith('compiler/') or not sp.endswith('.md'): continue
    infence=False
    for n,line in enumerate(open(site[sp],encoding='utf-8'),1):
        if line.lstrip().startswith('```'): infence=not infence
        if infence: continue
        l=re.sub(r'`[^`]*`',lambda m:'`'+'x'*(len(m.group(0))-2)+'`',line)
        for m in re.finditer(r'\]\(([^)\s]+)(?:\s+"[^"]*")?\)',l):
            t=m.group(1)
            if re.match(r'^[a-z]+:',t): continue
            path,_,frag=t.partition('#')
            tp=sp if not path else os.path.normpath(os.path.join(os.path.dirname(sp),path))
            if tp not in site:
                print('%s:%d: no page %s'%(site[sp],n,t)); bad+=1; continue
            if frag and tp.endswith('.md') and frag not in anchors(tp):
                print('%s:%d: no anchor %s'%(site[sp],n,t)); bad+=1
print('bad',bad)
