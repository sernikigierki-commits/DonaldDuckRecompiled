from windows_runtime import copy_alias
#!/usr/bin/env python3
"""STEP 118L-FIX: inspect the new Fargus candidate, independently of the first RUS image.
Does not modify Original, previous inventories, saves, or runtime checkpoints.
"""
import argparse, collections, csv, hashlib, json, os, shutil, struct, subprocess, tempfile, zipfile
from pathlib import Path

REGIONS={'rus':{'rus','russia','ru'}}

def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()

def files(root):
    out=collections.defaultdict(list)
    for p in sorted(root.rglob('*')):
        if p.is_file() and not p.is_symlink():out[p.relative_to(root).as_posix().casefold()].append(p)
    return out

def roots(root):
    return sorted({p.parent for p in root.rglob('*') if p.is_file() and p.name.casefold()=='game.dsb' and p.parent.name.casefold()=='data'})

def index(root):
    return {k:[{'path':p.relative_to(root).as_posix(),'size':p.stat().st_size,'sha256':sha(p)} for p in v] for k,v in files(root).items()}

def compare(a,b,out):
    counts=collections.Counter();groups=collections.defaultdict(collections.Counter)
    with out.open('w',encoding='utf-8',newline='') as f:
        w=csv.writer(f);w.writerow(['path','status','reference_size','candidate_size','reference_sha256','candidate_sha256','reference_path','candidate_path'])
        for k in sorted(a.keys()|b.keys()):
            aa,bb=a.get(k,[]),b.get(k,[])
            x=aa[0] if len(aa)==1 else {};y=bb[0] if len(bb)==1 else {}
            st='CASE_COLLISION' if len(aa)>1 or len(bb)>1 else 'ONLY_CANDIDATE' if not aa else 'ONLY_REFERENCE' if not bb else 'IDENTICAL' if x['sha256']==y['sha256'] else 'DIFFERENT'
            counts[st]+=1; group='levels' if k.startswith('world/levels/') else 'sound' if k.startswith('world/sound/') else 'archives' if k.endswith('.cnt') else 'other';groups[group][st]+=1
            w.writerow([k,st,x.get('size',''),y.get('size',''),x.get('sha256',''),y.get('sha256',''),x.get('path',''),y.get('path','')])
    return {'total':dict(counts),'by_group':{k:dict(v) for k,v in groups.items()}}

SYNC=b'\x00'+b'\xff'*10+b'\x00'
def raw_layout(p):
    with p.open('rb') as f:
        f.seek(16*2048);h=f.read(7)
        if h[1:6]==b'CD001':return 'iso2048'
        if p.stat().st_size%2352:return 'unknown'
        for i in range(16,32):
            f.seek(i*2352);s=f.read(2352)
            if len(s)!=2352 or s[:12]!=SYNC:continue
            mode=s[15];off=16 if mode==1 else 24 if mode==2 and s[16:20]==s[20:24] and not s[18]&32 else None
            if off is not None and s[off+1:off+6]==b'CD001':return 'raw2352'
    return 'unknown'

def convert_raw(p,out):
    with p.open('rb') as f,out.open('xb') as g:
        for i in range(p.stat().st_size//2352):
            s=f.read(2352)
            if len(s)!=2352 or s[:12]!=SYNC:raise ValueError(f'Non-data sector {i}; mixed-mode image requires track-aware extraction')
            if s[15]==1:off=16
            elif s[15]==2 and s[16:20]==s[20:24] and not s[18]&32:off=24
            else:raise ValueError(f'Unsupported raw sector {i} (mode={s[15]})')
            g.write(s[off:off+2048])
    if raw_layout(out)!='iso2048':raise ValueError('Converted image has no ISO9660 descriptor at sector 16')

def checked_tail_padding(path):
    """Permit a two-sector deficit or surplus after ISO9660 extent checks.
    Operate only on the converted working copy. Reject referenced surplus sectors.
    """
    length=path.stat().st_size
    if length%2048:raise ValueError('Not aligned to 2048-byte sectors')
    actual=length//2048; declared=None; desc=[]; seen=set(); checked=0; max_end=0
    with path.open('rb') as f:
        def readat(off,n):
            if off<0 or n<0 or off+n>length:raise ValueError(f'Reference outside actual image: {off}+{n}')
            f.seek(off); data=f.read(n)
            if len(data)!=n:raise ValueError('Short read')
            return data
        def both(b,off,n):
            a=int.from_bytes(b[off:off+n],'little'); c=int.from_bytes(b[off+n:off+2*n],'big')
            if a!=c:raise ValueError('ISO endian fields disagree')
            return a
        def extent(lba,size,ea=0):
            nonlocal checked,max_end
            if size==0:return
            end=(lba+ea)*2048+size
            if lba<0 or end>length:raise ValueError(f'Extent reaches missing data: LBA={lba}, bytes={size}, EA={ea}')
            checked+=1;max_end=max(max_end,end)
        def record(b):
            if len(b)<34:raise ValueError('Short directory record')
            lba=both(b,2,4); size=both(b,10,4); ea=b[1]; flags=b[25]; n=b[32]
            if 33+n>len(b):raise ValueError('Truncated filename')
            if b[26] or b[27]:raise ValueError('Interleaved files not supported by safety check')
            extent(lba,size,ea)
            return lba,size,ea,flags,b[33:33+n]
        def walk(root):
            pending=[record(root)]
            while pending:
                lba,size,ea,flags,name=pending.pop()
                if not flags&2:continue
                key=(lba,size,ea)
                if key in seen:continue
                seen.add(key)
                if len(seen)>100000 or size>64*1024*1024:raise ValueError('Unexpected directory tree size')
                data=readat((lba+ea)*2048,size); pos=0
                while pos<len(data):
                    n=data[pos]
                    if not n:pos=(pos//2048+1)*2048;continue
                    if pos+n>len(data) or pos//2048!=(pos+n-1)//2048:raise ValueError('Bad directory record boundary')
                    entry=record(data[pos:pos+n]);pos+=n
                    if entry[4] not in (b'\x00',b'\x01') and entry[3]&2:pending.append(entry)
        terminated=False
        for i in range(16,min(actual,256)):
            d=readat(i*2048,2048)
            if d[1:6]!=b'CD001' or d[6]!=1:raise ValueError('Bad volume descriptor')
            if d[0]==255:terminated=True;break
            if d[0] not in (1,2):continue
            if both(d,128,2)!=2048:raise ValueError('Unexpected logical sector size')
            vol=both(d,80,4)
            if declared is None:declared=vol
            elif declared!=vol:raise ValueError('Volume descriptors disagree on length')
            pts=both(d,132,4)
            for off,order in ((140,'little'),(144,'little'),(148,'big'),(152,'big')):
                lba=int.from_bytes(d[off:off+4],order)
                if lba:extent(lba,pts)
            n=d[156];walk(d[156:156+n]);desc.append(int(d[0]))
        if not terminated or 1 not in desc or declared is None:raise ValueError('Incomplete ISO9660 descriptors')
    missing=declared-actual
    if missing not in (-2,0,2):raise ValueError(f'Unexpected tail difference: {missing} sectors')
    declared_bytes=declared*2048
    if max(max_end,(i+1)*2048)>declared_bytes:
        raise ValueError('ISO9660 metadata or referenced extent reaches beyond declared volume; refusing to normalize')
    tail={}
    if missing<0:
        # Preserve the extra bytes alongside the converted image, then normalize only the working copy.
        with path.open('rb') as f:
            f.seek(declared_bytes); extra=f.read()
        if len(extra)!=(-missing)*2048:raise ValueError('Unexpected surplus length')
        sidecar=path.with_suffix('.surplus.bin')
        with sidecar.open('xb') as f:f.write(extra)
        tail={'surplus_sha256':hashlib.sha256(extra).hexdigest(),'surplus_nonzero_bytes':sum(x!=0 for x in extra),'surplus_backup':str(sidecar)}
        with path.open('r+b') as f:f.truncate(declared_bytes)
    elif missing>0:
        with path.open('ab') as f:f.write(b'\0'*(missing*2048))
    if path.stat().st_size!=declared_bytes:raise ValueError('Normalized ISO length mismatch')
    return {'actual_sectors':actual,'declared_sectors':declared,'padded_sectors':max(0,missing),'trimmed_sectors':max(0,-missing),'checked_extents':checked,'checked_directories':len(seen),'maximum_referenced_byte_exclusive':max_end,'original_payload_bytes':length,'normalized_bytes':declared_bytes,**tail,'scope':'ISO9660 primary/supplementary directory and path-table extents; not a bit-exact restoration'}

def run_log(args,log):
    with log.open('wb') as f:return subprocess.run([str(a) for a in args],stdout=f,stderr=subprocess.STDOUT).returncode

def decode_fix(raw):
    if len(raw)<4:raise ValueError('Short Fix.sna')
    seed=struct.unpack_from('<I',raw)[0];data=bytearray(raw[4:])
    for i in range(len(data)):
        data[i]^=(seed>>8)&255;x=seed^0x075bd924;seed=(16807*x-0x7fffffff*(x//127773))&0xffffffff
    pos=0;matches=[]
    while pos<len(data):
        if pos+7>len(data):raise ValueError('Truncated SNA header')
        mod,idx,unk,base=struct.unpack_from('<BBBi',data,pos);pos+=7
        if base==-1:continue
        if pos+16>len(data):raise ValueError('Truncated SNA block header')
        _,_,_,size=struct.unpack_from('<IIII',data,pos);pos+=16
        if pos+size>len(data):raise ValueError('Truncated SNA block')
        if (mod,idx)==(14,0) and size:matches.append((bytes(data[pos:pos+size]),base,pos))
        pos+=size
    if len(matches)!=1:raise ValueError(f'Expected one text block, got {len(matches)}')
    return matches[0]

def tables(block,base,count):
    marker=struct.pack('<I',count+1);start=0;result=[]
    while True:
        at=block.find(marker,start)
        if at<0:break
        start=at+1;off=at+4
        if off+count*4>len(block):continue
        vals=[]
        for p in struct.unpack_from(f'<{count}I',block,off):
            if p==0:vals.append(None);continue
            x=p-base
            if not 0<=x<len(block):break
            end=block.find(b'\0',x,min(len(block),x+8192))
            if end<0:break
            vals.append(block[x:end])
        if len(vals)==count and sum(v is not None for v in vals)>count//2:result.append((off,vals))
    return result

def table_hash(vals):
    h=hashlib.sha256()
    for v in vals:
        h.update(struct.pack('<I',0xffffffff if v is None else len(v)))
        if v is not None:h.update(v)
    return h.hexdigest()

def text_audit(root):
    fs=files(root).get('world/levels/fix.sna',[])
    if len(fs)!=1:return {'status':'FIX_NOT_UNIQUE','count':len(fs)}
    try:
        block,base,pos=decode_fix(fs[0].read_bytes());res={'status':'DECODED','text_block_base':base,'text_block_offset':pos,'size':len(block),'main':[],'common':[]}
        for count,key in ((730,'main'),(210,'common')):
            for off,vals in tables(block,base,count):
                row={'offset':off+pos,'nonnull':sum(v is not None for v in vals),'sha256':table_hash(vals),'high_bytes':sorted({c for v in vals if v for c in v if c>=128})}
                # A few short anchor strings in hex + both possible codepages; no full text dump.
                for n in ([96,98] if key=='main' else [0]):
                    v=vals[n]
                    if v is not None:
                        v=v[:96];row[str(n)]={'hex':v.hex(),'cp1252':v.decode('cp1252',errors='replace'),'cp1251':v.decode('cp1251',errors='replace')}
                res[key].append(row)
        return res
    except Exception as e:return {'status':'DECODE_FAILED','error':str(e)}

def special_inventory(root,ffprobe):
    res=[]
    for p in sorted(root.rglob('*')):
        if not p.is_file() or p.is_symlink():continue
        n=p.name.casefold()
        if n not in {'donald.exe','apmp5bvr.dll','wavpwbvr.dll','glidx6vf.dll','gameover.avi','ubi400x300.avi','introgame.avi','endgame.avi','bnk_200.bnm','bnk_600.bnm'} and p.suffix.casefold() not in {'.avi','.ttf','.fon'}:continue
        row={'path':p.relative_to(root).as_posix(),'name':n,'size':p.stat().st_size,'sha256':sha(p)}
        if p.suffix.casefold()=='.avi' and ffprobe:
            r=subprocess.run([ffprobe,'-v','error','-show_entries','format=duration:stream=codec_type,codec_name,width,height,channels,sample_rate:stream_tags=language','-of','json',str(p)],capture_output=True,text=True)
            if r.returncode==0:
                try:row['probe']=json.loads(r.stdout)
                except ValueError:row['probe_error']='Invalid JSON'
            else:row['probe_error']=r.stderr[-500:]
        res.append(row)
    return res

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--project',type=Path,default=Path.home()/'Projekty/DonaldPCRecomp');ap.add_argument('--output',type=Path,default=Path.home()/'Pobrane');ap.add_argument('--image',type=Path,help='New Fargus image; default ISO/RUS/DONALD (1).img');a=ap.parse_args();base=a.project.expanduser().resolve();out=a.output.expanduser().resolve();out.mkdir(parents=True,exist_ok=True)
    seven=next((shutil.which(n) for n in ('7zz','7z','7za') if shutil.which(n)),None)
    if not seven:ap.error('Install 7-Zip (7zz or 7z) first')
    parent=base/'analysis/step118-regions';parent.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='audit118lfix.',dir=parent));report=run/'report';report.mkdir();ffprobe=shutil.which('ffprobe')
    old=base/'analysis/step114-regions';refs={};pl=roots(base/'Original')
    if len(pl)==1:refs['pl']=pl[0]
    pointer=old/'latest114d-pack.txt'
    if pointer.is_file():
        pack=Path(pointer.read_text(encoding='utf-8').strip()).resolve()
        if pack.parent==old.resolve() and pack.name.startswith('unified114d.'):
            for name in ('uk','nordic'):
                rr=roots(pack/'regions'/name)
                if len(rr)==1:refs[name]=rr[0]
    if 'uk' not in refs:print('[118L] WARNING: UK reference not found.',flush=True)
    prior=parent/'audit118b.qs6417y_'/'rus'/'Data'
    if prior.is_dir():refs['rus_previous']=prior
    original=base/'ISO'/'RUS'/'DONALD.img'
    candidate=(a.image.expanduser() if a.image else base/'ISO'/'RUS'/'DONALD (1).img').resolve()
    if not candidate.is_file():ap.error(f'New candidate not found: {candidate}')
    if original.exists() and candidate==original.resolve():ap.error('Select the new image, not DONALD.img')
    previous_sha=sha(original) if original.is_file() else 'c48062bcd1b0e79db74732c5360f84b84e85a838b3ee7413b4ea538267c58d03'
    candidate_sha=sha(candidate)
    print('[118L] IMAGE_SHA256',candidate_sha,'PREVIOUS_SHA256',previous_sha,'IDENTICAL',candidate_sha==previous_sha,flush=True)
    meta={'status':'AUDIT_ONLY_NO_RUNTIME_CHANGES','workspace':str(run),'references':{},'regions':{},'previous_image_sha256':previous_sha,'candidate_image_sha256':candidate_sha,'identical_to_previous_image':candidate_sha==previous_sha}
    refidx={}
    for name,p in refs.items():
        print('[118L] hashing reference',name,p,flush=True);refidx[name]=index(p);meta['references'][name]={'data':str(p),'text':text_audit(p),'files':sum(len(v) for v in refidx[name].values())}
    # Reference disc movies and executables, where original extraction is available.
    inventories=sorted(old.glob('inventory114a.*/report/summary.json'),key=lambda p:p.stat().st_mtime,reverse=True)
    for inv in inventories:
        try:rows=json.loads(inv.read_text(encoding='utf-8'))
        except Exception:continue
        for r in rows:
            n=Path(r.get('iso','')).parent.name.casefold();n='nordic' if n in ('norsk','nordic') else n
            if n not in ('uk','nordic') or n not in meta['references'] or 'disc_special' in meta['references'][n]:continue
            p=Path(r.get('extracted','')).resolve()
            if p.is_dir() and p.is_relative_to(old.resolve()):meta['references'][n]['disc_special']=special_inventory(p,ffprobe)
    discs={'fargus':[candidate]}
    for n,paths in discs.items():
        for j,p in enumerate(paths,1):
            tag=n if len(paths)==1 else f'{n}-{j}';row={'image':str(p),'image_size':p.stat().st_size,'image_sha256':candidate_sha,'layout':raw_layout(p),'status':'PENDING'};meta['regions'][tag]=row
            print('[118L]',tag,p.name,row['layout'],flush=True);dest=run/tag;dest.mkdir();src=p
            try:
                if row['layout']=='unknown':raise ValueError('Unsupported layout; send report and any CUE/CCD track metadata')
                if row['layout']=='raw2352':
                    src=run/f'{tag}-converted.iso';convert_raw(p,src);row['converted_sha256_before_padding']=sha(src)
                    row['tail_audit']=checked_tail_padding(src);row['converted_sha256']=sha(src)
                    print('[118L] TAIL',row['tail_audit'],flush=True)
                rc=run_log([seven,'l','-slt',src],report/f'{tag}-7z-list.txt');row['list_exit']=rc
                if rc:raise RuntimeError('7-Zip listing failed; inspect log (IMG may require a CUE/track-aware tool)')
                rc=run_log([seven,'x','-y',f'-o{dest}',src],report/f'{tag}-7z-extract.txt');row['extract_exit']=rc
                if rc:raise RuntimeError('7-Zip extraction failed; inspect log')
                rr=roots(dest);row['data_roots']=[str(x) for x in rr];row['extracted']=str(dest)
                with (report/f'{tag}-files.csv').open('w',encoding='utf-8',newline='') as f:
                    w=csv.writer(f);w.writerow(['path','size']);w.writerows((x.relative_to(dest).as_posix(),x.stat().st_size) for x in sorted(dest.rglob('*')) if x.is_file() and not x.is_symlink())
                row['special']=special_inventory(dest,ffprobe)
                row['installer_files']=[{'path':x.relative_to(dest).as_posix(),'size':x.stat().st_size,'sha256':sha(x)} for x in sorted(dest.rglob('*')) if x.is_file() and x.suffix.casefold() in ('.cab','.hdr','.msi','.ini','.inx','.iss','.exe')]
                unshield=shutil.which('unshield')
                if unshield:
                    for cab in sorted(dest.rglob('*')):
                        if cab.is_file() and cab.name.casefold()=='data1.cab':
                            row['unshield_list_exit']=run_log([unshield,'l',cab],report/f'{tag}-installshield-list.txt');break
                else:row['unshield_status']='not installed; no installer executed'
                if len(rr)!=1:
                    row['status']='INSTALLER_OR_UNKNOWN_LAYOUT' if not rr else 'MULTIPLE_DATA_ROOTS';continue
                idx=index(rr[0]);row['text']=text_audit(rr[0]);row['comparisons']={k:compare(v,idx,report/f'{tag}-vs-{k}.csv') for k,v in refidx.items()};row['status']='DATA_INVENTORIED'
                known={t['sha256']:(k,t.get('96',{})) for k,v in meta['references'].items() for t in v['text'].get('main',[])}
                for t in row['text'].get('main',[]):
                    if t['sha256'] in known:t['identical_reference_table']=known[t['sha256']][0]
                print('[118L]',tag,row['status'],{k:v['total'] for k,v in row['comparisons'].items()},flush=True)
            except Exception as e:row['status']='FAILED';row['error']=str(e);print('[118L]',tag,'FAILED:',e,flush=True)
    (report/'summary.json').write_text(json.dumps(meta,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    archive=out/f'report118l-fix-{run.name}.zip'
    with zipfile.ZipFile(archive,'x',zipfile.ZIP_DEFLATED) as z:
        for p in sorted(report.iterdir()):z.write(p,p.name)
    print('[118L] Original discs and all runtime checkpoints unchanged. Send report only:',archive,flush=True)
if __name__=='__main__':main()
