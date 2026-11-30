from windows_runtime import copy_alias
#!/usr/bin/env python3
"""119M compatibility evidence: read-only Nordic DLL + Fargus graph audit.
Uses already extracted 119L workspaces. No game files copied or changed.
A working Brazilian/Czech edition is a development comparison only.
"""
import argparse, collections, csv, hashlib, json, mmap, os, re, shutil, struct, subprocess, tempfile, zipfile
from pathlib import Path

EXPECTED={
 'nordic': {'donald.exe':'4a309948bf5e63a3a47a48b564412a196e78cf1d5d9e80931d1b08271f622f63','glidx6vf.dll':'81f94cf49e919dacc0f3749b4fee4b0e46f757c28902a2f20fec8d1a2cbb4403'},
 'ru': {'donald.exe':'5898ccd7c4c509ed5659a01f529424b9d37979a0ff0653df62e1435225987418','glidx6vf.dll':'65fe939169facfff95fb928ab5921e7420f1708777cba18e188bccc563087f3f'},
 'reference': {'donald.exe':'4a309948bf5e63a3a47a48b564412a196e78cf1d5d9e80931d1b08271f622f63','glidx6vf.dll':'65fe939169facfff95fb928ab5921e7420f1708777cba18e188bccc563087f3f'}}

def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def index(root):
    result={}
    for p in root.rglob('*'):
        if not p.is_file():continue
        k=p.relative_to(root).as_posix().casefold()
        if k in result:raise ValueError('Case collision: '+k)
        result[k]=p
    return result

def workspace(base,edition,explicit=None):
    parent=base/'analysis/step119-install'
    candidates=[explicit] if explicit else sorted(parent.glob('test119l*-'+edition+'.*'),key=lambda p:p.stat().st_mtime,reverse=True)
    for p in candidates:
        p=p.resolve()
        try:
            s=json.loads((p/'summary.json').read_text(encoding='utf-8'));data=Path(s['data_source']).resolve();app=Path(s['app_source']).resolve()
            if s['edition']!=edition or not data.is_relative_to(p) or not app.is_relative_to(p) or not data.is_dir():continue
            role='reference' if edition in ('br','cz') else edition
            bins={k:Path(s['binaries'][k]['path']).resolve() for k in EXPECTED[role]}
            if any(not b.is_relative_to(p) or sha(b)!=EXPECTED[role][k] for k,b in bins.items()):continue
            return p,data,bins
        except (OSError,KeyError,ValueError,TypeError):continue
    raise ValueError('No valid extracted 119L workspace: '+edition)

def pe(p):
    b=p.read_bytes();o=struct.unpack_from('<I',b,60)[0]
    if b[:2]!=b'MZ' or b[o:o+4]!=b'PE\0\0':raise ValueError('Not PE '+str(p))
    machine,n,stamp,_,_,optsz,flags=struct.unpack_from('<HHIIIHH',b,o+4);h=o+24
    if struct.unpack_from('<H',b,h)[0]!=0x10b:raise ValueError('Not PE32')
    entry=struct.unpack_from('<I',b,h+16)[0];base=struct.unpack_from('<I',b,h+28)[0]
    sections=[]
    for i in range(n):
        off=h+optsz+40*i;name=b[off:off+8].rstrip(b'\0').decode('ascii','replace');vs,va,rs,rp=struct.unpack_from('<IIII',b,off+8)
        if rp+rs>len(b):raise ValueError('Truncated PE section')
        sections.append(dict(name=name,rva=va,virtual_size=vs,raw_offset=rp,raw_size=rs,sha256=hashlib.sha256(b[rp:rp+rs]).hexdigest()))
    return b,dict(machine=machine,timestamp=stamp,flags=flags,image_base=base,entry_rva=entry,sections=sections)

def shift_runs(a,b,arva,brva):
    # Non-overlapping 64-byte exact, unique anchors; aggregate relative offsets.
    idx={};amb=set()
    for i in range(0,len(a)-63,64):
        k=a[i:i+64]
        if k in idx:amb.add(k)
        else:idx[k]=i
    for k in amb:idx.pop(k,None)
    offsets=collections.Counter();runs=[];last=None
    for k,i in idx.items():
        j=b.find(k)
        if j<0 or b.find(k,j+1)>=0:continue
        delta=brva+j-arva-i;offsets[delta]+=1
        if last and last['delta']==delta and last['reference_end_rva']==arva+i:
            last['reference_end_rva']+=64;last['candidate_end_rva']+=64;last['anchors']+=1
        else:
            last=dict(reference_start_rva=arva+i,reference_end_rva=arva+i+64,candidate_start_rva=brva+j,candidate_end_rva=brva+j+64,delta=delta,anchors=1);runs.append(last)
    return dict(matched_anchors=sum(offsets.values()),reference_unique_anchors=len(idx),delta_histogram=offsets.most_common(50),runs=sorted(runs,key=lambda x:-x['anchors'])[:120])

def compare_pe(ref,other,out,label):
    a,am=pe(ref);b,bm=pe(other);result={'reference':am,'candidate':bm,'sections':[]}
    for x in am['sections']:
        y=next((s for s in bm['sections'] if s['name']==x['name']),None)
        if not y:continue
        aa=a[x['raw_offset']:x['raw_offset']+x['raw_size']];bb=b[y['raw_offset']:y['raw_offset']+y['raw_size']]
        row=dict(name=x['name'],identical=aa==bb,aligned_equal_bytes=sum(u==v for u,v in zip(aa,bb)),compared=min(len(aa),len(bb)))
        if x['name'].lower() in ('.text','code') and aa!=bb:row['anchors']=shift_runs(aa,bb,x['rva'],y['rva'])
        result['sections'].append(row)
    obj=shutil.which('objdump')
    if obj:
        for tag,p,m in [('reference',ref,am),('candidate',other,bm)]:
            with (out/f'{label}-{tag}-pe.txt').open('wb') as f:subprocess.run([obj,'-p',str(p)],stdout=f,stderr=subprocess.STDOUT)
            addr=m['image_base']+m['entry_rva']
            with (out/f'{label}-{tag}-entry.asm').open('wb') as f:subprocess.run([obj,'-d',f'--start-address={addr:#x}',f'--stop-address={addr+768:#x}',str(p)],stdout=f,stderr=subprocess.STDOUT)
    return result

def crypt_prefix(raw):
    if len(raw)<4:return b''
    seed=struct.unpack_from('<I',raw)[0];data=bytearray(raw[4:])
    for i in range(len(data)):
        data[i]^=(seed>>8)&255;x=seed^0x075bd924;seed=(16807*x-0x7fffffff*(x//127773))&0xffffffff
    return bytes(data)

def walk_sna(path):
    size=path.stat().st_size;pos=4;count=0;blocks=[]
    with path.open('rb') as f:
        while pos<size:
            f.seek(pos);h=f.read(7)
            if len(h)!=7:return dict(valid=False,offset=pos,reason='short header',blocks=count)
            mod,idx,unk,base=struct.unpack('<BBBi',h);pos+=7;count+=1
            if base==-1:continue
            h=f.read(16)
            if len(h)!=16:return dict(valid=False,offset=pos,reason='short block',blocks=count)
            _,_,_,n=struct.unpack('<IIII',h);pos+=16
            if n>size-pos:return dict(valid=False,offset=pos,reason='size outside file',blocks=count)
            blocks.append([mod,idx,base,n]);pos+=n
            if count>100000:return dict(valid=False,reason='block limit',blocks=count)
    return dict(valid=pos==size,blocks=count,layout=blocks)

def graph(ref,ru,out):
    a=index(ref);b=index(ru);rows=[];sna={};archive=a.get('world/levels/levels0.dat');m=None;fh=None
    if archive:
        fh=archive.open('rb');m=mmap.mmap(fh.fileno(),0,access=mmap.ACCESS_READ)
    try:
        for k in sorted(a.keys()|b.keys()):
            if not (k.startswith('world/levels/') or k=='game.dsb'):continue
            x,y=a.get(k),b.get(k);row=dict(path=k,reference_bytes=x.stat().st_size if x else None,fargus_bytes=y.stat().st_size if y else None)
            if x and y:
                with x.open('rb') as f:raw=f.read(65540)
                with y.open('rb') as f:rr=f.read(65540)
                variants={'reference_raw':raw,'reference_skip4':raw[4:],'reference_decoded':crypt_prefix(raw)}
                comparisons=[]
                for tag,v in variants.items():
                    for skip in (0,4):
                        w=rr[skip:];n=min(len(v),len(w));eq=sum(c==d for c,d in zip(v,w));comparisons.append(dict(reference=tag,fargus_skip=skip,bytes=n,equal=eq,ratio=round(eq/n,5) if n else 0))
                row['prefix_comparisons']=sorted(comparisons,key=lambda z:-z['ratio'])
                if m is not None and k!='world/levels/levels0.dat':
                    found={}
                    for tag,v in variants.items():
                        if len(v)>=128 and len(set(v[:128]))>=8:
                            p=m.find(v[:128]);found[tag]=p if p>=0 else None
                    row['archive_prefix_offsets']=found
            if y and k.endswith('.sna'):sna[k]=walk_sna(y)
            rows.append(row)
        return {'reference_archive':{'bytes':len(m),'sha256':sha(archive)} if m is not None else None,'files':rows,'fargus_plain_sna':sna}
    finally:
        if m is not None:m.close()
        if fh:fh.close()

def source_evidence(base,nordic,out):
    # Source, not game binaries. Capture narrow matching snippets from loader/recomp C files.
    patterns=re.compile(r'1050B860|1050B840|1000B840|10500000|DONALD GLI|LEVELS0\.DAT|levels0\.dat|075bd924|127773',re.I)
    paths=[];hle=base/'pcrecomp/runtime/win32hle'
    if hle.is_dir():paths.extend(hle.rglob('*.c'));paths.extend(hle.rglob('*.h'))
    paths.extend((base/'build').glob('*.c'));paths.extend((base/'analysis').glob('*.c'))
    build=nordic/'engine/build.sh'
    if build.is_file():
        for s in re.findall(r'"([^"\n]+\.c)"',build.read_text(errors='replace', encoding='utf-8')):
            p=Path(s)
            if p.is_absolute() and p.is_relative_to(base) and p.is_file():paths.append(p)
    count=0
    with (out/'loader-source-snippets.txt').open('w') as f:
        for p in sorted(set(paths)):
            if not p.is_file() or p.stat().st_size>8_000_000:continue
            lines=p.read_text(errors='replace', encoding='utf-8').splitlines();hits=[i for i,l in enumerate(lines) if patterns.search(l)]
            selected=sorted({j for i in hits[:30] for j in range(max(0,i-8),min(len(lines),i+9))})
            if not selected:continue
            f.write('\n### '+str(p.relative_to(base))+'\n')
            for j in selected:f.write(f'{j+1}: {lines[j]}\n')
            count+=1
            if count>=60:break
    elf=nordic/'engine/donald_recomp_renderer106d1';nm=shutil.which('nm')
    if elf.is_file() and nm:
        r=subprocess.run([nm,'-g','--defined-only',str(elf)],capture_output=True,text=True,errors='replace')
        (out/'renderer-symbols.txt').write_text('\n'.join(l for l in r.stdout.splitlines() if re.search(r'\b(?:sub_10[05][0-9a-fA-F]{5}|.*renderer_dispatch.*|.*hle_call_guest.*)\b',l)), encoding='utf-8')
    return count

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--project',type=Path,default=Path.home()/'Projekty/DonaldPCRecomp');p.add_argument('--output',type=Path,default=Path.home()/'Pobrane');p.add_argument('--nordic-workspace',type=Path);p.add_argument('--ru-workspace',type=Path);p.add_argument('--reference-workspace',type=Path);p.add_argument('--reference-edition',choices=['br','cz'],default='br');p.add_argument('--edition',choices=['both','nordic','ru'],default='both');args=p.parse_args()
    base=args.project.resolve();parent=base/'analysis/step119-install';parent.mkdir(parents=True,exist_ok=True);out=Path(tempfile.mkdtemp(prefix='audit119m.',dir=parent));meta={'status':'AUDIT','runtime_modified':False,'reference_is_development_only':True,'results':{},'errors':{}}
    try:
        ref,rd,rb=workspace(base,args.reference_edition,args.reference_workspace);meta['reference']=str(ref)
        for ed,ex in [('nordic',args.nordic_workspace),('ru',args.ru_workspace)]:
            if args.edition not in ('both',ed):continue
            try:
                w,d,b=workspace(base,ed,ex);print('[119M] AUDIT',ed,w,flush=True);r={'workspace':str(w)}
                if ed=='nordic':
                    r['dll']=compare_pe(rb['glidx6vf.dll'],b['glidx6vf.dll'],out,'nordic-gli');r['source_files']=source_evidence(base,w,out)
                    if (w/'game.log').is_file(): (out/'nordic-failure-tail.log').write_text('\n'.join((w/'game.log').read_text(errors='replace', encoding='utf-8').splitlines()[-150:]), encoding='utf-8')
                else:
                    r['exe']=compare_pe(rb['donald.exe'],b['donald.exe'],out,'fargus-exe');g=graph(rd,d,out);(out/'fargus-graph.json').write_text(json.dumps(g,indent=2), encoding='utf-8');r['graph_files']=len(g['files']);r['plain_sna_valid']=sum(x['valid'] for x in g['fargus_plain_sna'].values());r['plain_sna_total']=len(g['fargus_plain_sna']);r['reference_archive']=g['reference_archive']
                meta['results'][ed]=r;print('[119M] COMPLETE',ed,flush=True)
            except Exception as e:meta['errors'][ed]=str(e);print('[119M] ERROR',ed,e,flush=True)
    except Exception as e:meta['errors']['reference']=str(e);print('[119M] ERROR reference',e,flush=True)
    meta['status']='COMPLETE' if not meta['errors'] else 'PARTIAL' if meta['results'] else 'FAILED';(out/'summary.json').write_text(json.dumps(meta,indent=2), encoding='utf-8');args.output.mkdir(parents=True,exist_ok=True);z=args.output/f'report119m-{out.name}.zip'
    with zipfile.ZipFile(z,'w',zipfile.ZIP_DEFLATED) as f:
        for x in sorted(out.iterdir()):
            if x.is_file():f.write(x,x.name)
    print('[119M] REPORT',z,flush=True);return int(bool(meta['errors']))
if __name__=='__main__':raise SystemExit(main())
