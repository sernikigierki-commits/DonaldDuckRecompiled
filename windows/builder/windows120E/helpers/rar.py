from windows_runtime import copy_alias
#!/usr/bin/env python3
"""STEP 118N: independent Fargus RAR4 inventory; never execute installer or modify runtime."""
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


def listing_entries(log):
    text=log.read_text(encoding='utf-8',errors='replace')
    # 7z -slt: member records follow the separator, not the archive header.
    lines=text.splitlines()
    sep=next((i for i,x in enumerate(lines) if x.strip()=='----------'),None)
    if sep is None:raise ValueError('Missing 7z member listing separator')
    entries=[];record={}
    for line in lines[sep+1:]+['']:
        if not line.strip():
            if record:entries.append(record);record={}
        elif ' = ' in line:
            k,v=line.split(' = ',1)
            if k in record:raise ValueError(f'Duplicate field in listing: {k}')
            record[k]=v
    if not entries:raise ValueError('Empty archive listing')
    return entries

def validate_entries(entries, free):
    import re
    total=0; seen=set()
    for e in entries:
        name=e.get('Path',''); n=name.replace('\\','/')
        if not n or n.startswith('/') or ':' in n or any(ord(c)<32 for c in n):
            raise ValueError(f'Unsafe archive member: {name!r}')
        parts=n.rstrip('/').split('/')
        if any(x in ('','.','..') for x in parts):
            raise ValueError(f'Unsafe archive member: {name!r}')
        if any(k in e for k in ('Symbolic Link','Hard Link','Alternate Stream','Reparse Point')) or ' L' in e.get('Attributes','') or re.search(r'\bl[rwx-]{9}\b', e.get('Attributes','')):
            raise ValueError(f'Link or special member rejected: {name!r}')
        key='/'.join(parts).casefold()
        if key in seen:raise ValueError(f'Duplicate/case-colliding archive member: {name!r}')
        seen.add(key)
        if e.get('Encrypted','-')=='+':raise ValueError('Encrypted archive; no password assumed')
        size=int(e.get('Size','0') or '0')
        if size<0:raise ValueError('Invalid member size')
        total+=size
    if total>4*1024**3 or total+256*1024**2>free:raise ValueError(f'Unpacked size exceeds safety limit/free space: {total}')
    return total

def header(p):
    with p.open('rb') as f:b=f.read(256)
    sig= 'RAR' if b.startswith(b'Rar!\x1a\x07') else 'ZIP' if b.startswith(b'PK\x03\x04') else 'PE' if b.startswith(b'MZ') else '7Z' if b.startswith(b'7z\xbc\xaf\x27\x1c') else 'UNKNOWN'
    return {'size':p.stat().st_size,'sha256':sha(p),'signature':sig,'first_256_hex':b.hex()}


# RAR 1.5–4.x header inspection independent of external archive codecs.
import zlib, re

def scan_rar(p):
    size=p.stat().st_size
    rows=[]; blocks=[]; errors=[]; seen=set(); total=0; pos=7; end=False
    with p.open('rb') as f:
        if f.read(7)!=b'Rar!\x1a\x07\x00':raise ValueError('Not RAR4 signature')
        while pos<size:
            f.seek(pos);fixed=f.read(7)
            if len(fixed)!=7:
                errors.append(f'Truncated header at {pos}');break
            crc,typ,flags,hlen=struct.unpack('<HBHH',fixed)
            if hlen<7 or pos+hlen>size:
                errors.append(f'Invalid header size {hlen} at {pos}');break
            hdr=fixed+f.read(hlen-7)
            calc=zlib.crc32(hdr[2:])&0xffff
            if calc!=crc:
                errors.append(f'CRC mismatch at {pos}: {crc:04x} != {calc:04x}');break
            packed=struct.unpack_from('<I',hdr,7)[0] if flags&0x8000 and hlen>=11 else 0
            blocks.append({'offset':pos,'type':hex(typ),'flags':hex(flags),'header_size':hlen,'crc_ok':True})
            if typ==0x73 and flags&(0x80|1):
                errors.append('Encrypted headers or multi-volume archive; stop');break
            if typ==0x74:
                if hlen<32:
                    errors.append(f'Short file header at {pos}');break
                packed,unpacked,host,crc32,mtime,ver,method,nlen,attrs=struct.unpack_from('<IIBIIBBHI',hdr,7)
                off=32
                if flags&0x100:
                    if hlen<40:errors.append(f'Short large file header at {pos}');break
                    hi_pack,hi_unp=struct.unpack_from('<II',hdr,32);packed|=hi_pack<<32;unpacked|=hi_unp<<32;off=40
                if off+nlen>hlen:
                    errors.append(f'Invalid filename length at {pos}');break
                raw=hdr[off:off+nlen]
                # Unicode RAR4 filename encoding is not implemented here: refuse extraction.
                name=raw.split(b'\0')[0].decode('cp437',errors='replace')
                n=name.replace('\\','/');parts=n.rstrip('/').split('/')
                directory=(flags&0xe0)==0xe0
                row={'offset':pos,'name':name,'name_hex':raw.hex(),'packed':packed,'unpacked':unpacked,'method':hex(method),'flags':hex(flags),'host':host,'attributes':hex(attrs),'crc32':f'{crc32:08x}','directory':directory}
                rows.append(row);total+=unpacked
                if (flags&(1|2|4|0x200) or not n or n.startswith('/') or ':' in n
                    or any(ord(c)<32 for c in n) or any(x in ('','.','..') for x in parts)
                    or any(c>=128 for c in raw)
                    or (host==3 and (attrs&0o170000) not in (0,0o040000 if directory else 0o100000))
                    or (host in (0,1,2) and attrs&0x400)):
                    errors.append(f'Unsupported or unsafe member: {name!r}')
                key='/'.join(parts).casefold()
                if key in seen:errors.append(f'Duplicate member: {name!r}')
                seen.add(key)
            elif typ not in (0x73,0x7b):
                errors.append(f'Unrecognized/service block {typ:#x} at {pos}; extraction not authorized by scanner')
            if pos+hlen+packed>size:
                errors.append(f'Truncated payload at {pos} (needs {packed} bytes)');break
            pos+=hlen+packed
            if typ==0x7b:
                end=True;break
        # Some old RAR archives omit ENDARC. Record exact termination separately.
    return {'size':size,'end_offset':pos,'end_marker':end,'trailing_bytes':size-pos,
            'blocks':blocks,'members':rows,'unpacked_bytes':total,'errors':errors,
            'safe_complete':bool(rows) and not errors and pos==size}

def main():
    ap=argparse.ArgumentParser(description='STEP118N: independent RAR4 audit and verified extraction; never execute installer')
    ap.add_argument('--project',type=Path,default=Path.home()/'Projekty/DonaldPCRecomp')
    ap.add_argument('--output',type=Path,default=Path.home()/'Pobrane')
    ap.add_argument('--source',type=Path)
    a=ap.parse_args()
    base=a.project.expanduser().resolve();out=a.output.expanduser().resolve()
    parent=base/'analysis/step118-regions'
    source=(a.source or parent/'audit118lfix.tfdi_d4e/fargus').expanduser().resolve()
    archive=source/'setup/setup.rar'
    if not archive.is_file():ap.error(f'Missing archive {archive}')
    out.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='audit118n.',dir=parent));report=run/'report';report.mkdir()
    result={'status':'PENDING','source':str(source),'workspace':str(run),'installer_executed':False,'runtime_modified':False,'archive_sha256':sha(archive)}
    try:
        scan=scan_rar(archive)
        (report/'rar4-scan.json').write_text(json.dumps(scan,ensure_ascii=False,indent=2),encoding='utf-8')
        result['scan']={k:v for k,v in scan.items() if k not in ('members','blocks')}
        result['scan']['members']=len(scan['members']);result['scan']['blocks']=len(scan['blocks'])
        print('[118N] RAR4',result['scan'],flush=True)
        seven=next((shutil.which(n) for n in ('7zz','7z','7za') if shutil.which(n)),None)
        unrar=shutil.which('unrar')
        result['tools']={'7zip':seven,'unrar':unrar}
        if seven:
            result['7zip_info_exit']=run_log([seven,'i'],report/'7zip-formats.txt')
        if unrar:
            result['unrar_list_exit']=run_log([unrar,'lt','-p-',archive],report/'unrar-list.txt')
        if not scan['safe_complete']:
            result['status']='HEADER_AUDIT_REQUIRES_REVIEW'
        elif not unrar:
            result['status']='HEADERS_OK_UNRAR_NOT_INSTALLED'
        elif scan['unpacked_bytes']>4*1024**3 or scan['unpacked_bytes']+256*1024**2>shutil.disk_usage(run).free:
            raise RuntimeError('Unpacked data exceeds safety limit/free space')
        else:
            print('[118N] Verifying packed file CRCs with unrar',flush=True)
            result['unrar_test_exit']=run_log([unrar,'t','-p-',archive],report/'unrar-test.txt')
            if result['unrar_test_exit']!=0:
                result['status']='UNRAR_TEST_FAILED'
            else:
                dest=run/'payload';dest.mkdir()
                result['payload']=str(dest)
                result['unrar_extract_exit']=run_log([unrar,'x','-o-','-p-',archive,str(dest)+os.sep],report/'unrar-extract.txt')
                if result['unrar_extract_exit']!=0:raise RuntimeError('Unrar extraction failed')
                expected={r['name'].replace('\\','/').casefold():r for r in scan['members'] if not r['directory']}
                actual={}
                with (report/'payload-files.csv').open('w',encoding='utf-8',newline='') as f:
                    w=csv.writer(f);w.writerow(['path','size','sha256','crc32'])
                    for p in sorted(dest.rglob('*')):
                        if p.is_symlink() or not p.resolve().is_relative_to(dest.resolve()):raise RuntimeError(f'Unexpected link: {p}')
                        if not p.is_file():continue
                        k=p.relative_to(dest).as_posix();r=expected.get(k.casefold())
                        if r is None or k.casefold() in actual:raise RuntimeError(f'Unexpected member: {k}')
                        c=0
                        with p.open('rb') as stream:
                            for chunk in iter(lambda:stream.read(1024*1024),b''):c=zlib.crc32(chunk,c)
                        if p.stat().st_size!=r['unpacked'] or f'{c:08x}'!=r['crc32']:raise RuntimeError(f'Size/CRC mismatch: {k}')
                        actual[k.casefold()]=1
                        w.writerow([k,p.stat().st_size,sha(p),f'{c:08x}'])
                if actual.keys()!=expected.keys():raise RuntimeError('Missing extracted members')
                result['verified_files']=len(actual)
                result['special']=special_inventory(dest,shutil.which('ffprobe'))
                result['data_roots']=[str(p) for p in roots(dest)]
                result['fix_candidates']=[str(p.relative_to(dest)) for p in dest.rglob('*') if p.is_file() and p.name.casefold()=='fix.sna']
                result['nested_archives']=[str(p.relative_to(dest)) for p in dest.rglob('*') if p.is_file() and p.suffix.casefold() in ('.rar','.zip','.cab','.7z','.dat')]
                refs={'pl':base/'Original/Data','uk':base/'analysis/step114-regions/unified114d.2xb0exei/regions/uk/Data'}
                ri={n:index(p) for n,p in refs.items() if p.is_dir()}
                result['data_audits']=[]
                for i,p in enumerate(roots(dest)):
                    row={'data':str(p),'text':text_audit(p)}
                    idx=index(p);row['files']=sum(len(v) for v in idx.values())
                    row['comparisons']={n:compare(v,idx,report/f'data{i}-vs-{n}.csv') for n,v in ri.items()}
                    result['data_audits'].append(row)
                    for tab in row['text'].get('main',[]):print('[118N] TEXT',tab.get('96'),tab.get('98'),flush=True)
                result['status']='DATA_INVENTORIED' if result['data_roots'] else 'PAYLOAD_EXTRACTED_LAYOUT_UNRESOLVED'
    except Exception as e:
        result['status']='FAILED';result['error']=str(e);print('[118N] FAILED',e,flush=True)
    finally:
        (report/'summary.json').write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
        target=out/f'report118n-{run.name}.zip'
        with zipfile.ZipFile(target,'x',zipfile.ZIP_DEFLATED) as z:
            for p in sorted(report.iterdir()):z.write(p,p.name)
        print('[118N]',result['status'],'REPORT',target,flush=True)
    return 0 if result['status'] in ('DATA_INVENTORIED','PAYLOAD_EXTRACTED_LAYOUT_UNRESOLVED') else 1

if __name__=='__main__':raise SystemExit(main())
