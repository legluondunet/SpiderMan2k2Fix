"""Synthetic fixtures only: no game files needed."""
import os
import pathlib
import struct
import subprocess
import sys
import tempfile

exe = pathlib.Path(sys.argv[1]).resolve()

def dual(n, width):
    return n.to_bytes(width, 'little') + n.to_bytes(width, 'big')

def iso(joliet=False):
    data = bytearray(32 * 2048)
    def descriptor(n, typ):
        pos = n * 2048
        data[pos:pos+7] = bytes([typ]) + b'CD001\x01'
        data[pos+80:pos+88] = dual(32, 4)
        data[pos+128:pos+132] = dual(2048, 2)
        root = pos + 156
        data[root] = 34
        data[root+2:root+10] = dual(24, 4)
        data[root+10:root+18] = dual(2048, 4)
        data[root+25] = 2
        data[root+28:root+32] = dual(1, 2)
        data[root+32] = 1
        return pos
    descriptor(16, 1)
    if joliet:
        p = descriptor(17, 2)
        data[p+88:p+91] = b'%/E'
    descriptor(18 if joliet else 17, 255)
    return bytes(data)

def raw(data):
    header = b'\x00' + b'\xff'*10 + b'\x00\x00\x02\x00\x01'
    return b''.join(header + data[i:i+2048] + bytes(288)
                    for i in range(0, len(data), 2048))

def check(path, success=True, **expected):
    p = subprocess.run([str(exe), '--inspect-disc', str(path)],
                       capture_output=True, text=True, timeout=10)
    assert (p.returncode == 0) == success, (path, p.returncode, p.stdout, p.stderr)
    fields = dict(line.split('=', 1) for line in p.stdout.splitlines() if '=' in line)
    for k, v in expected.items():
        assert fields.get(k) == str(v), (path, k, v, fields)

with tempfile.TemporaryDirectory(prefix='disc test ') as folder:
    root = pathlib.Path(folder)
    (root/'test.iso').write_bytes(iso())
    check(root/'test.iso', sector_size=2048, data_start=0, data_sectors=32,
          audio_tracks=0, filesystem='ISO9660', volume_blocks=32)
    (root/'joliet.iso').write_bytes(iso(True))
    check(root/'joliet.iso', filesystem='Joliet')
    (root/'disc (Track 1).bin').write_bytes(raw(iso()))
    (root/'disc (Track 2).bin').write_bytes(bytes(2352*151))
    cue = root/'disc.cue'
    cue.write_text('CATALOG 0000000000000\nFILE "disc (Track 1).bin" BINARY\n'
                   ' TRACK 01 MODE1/2352\n  INDEX 01 00:00:00\n'
                   'FILE "disc (Track 2).bin" BINARY\n TRACK 02 AUDIO\n'
                   '  INDEX 00 00:00:00\n  INDEX 01 00:02:00\n', encoding='utf-8')
    check(cue, sector_size=2352, data_start=0, data_sectors=32, audio_tracks=1)
    (root/'shared.bin').write_bytes(raw(iso()) + bytes(2352*151))
    (root/'shared.cue').write_text('FILE "shared.bin" BINARY\n TRACK 01 MODE1/2352\n'
                                  '  INDEX 01 00:00:00\n TRACK 02 AUDIO\n'
                                  '  INDEX 00 00:00:32\n  INDEX 01 00:02:32\n')
    check(root/'shared.cue', data_sectors=32, audio_tracks=1)
    (root/'offset.bin').write_bytes(bytes(2352*3) + raw(iso()))
    (root/'offset.cue').write_text('FILE "offset.bin" BINARY\n TRACK 01 MODE1/2352\n'
                                  '  INDEX 01 00:00:03\n')
    check(root/'offset.cue', data_start=3, data_sectors=32)
    (root/'cooked.bin').write_bytes(iso())
    (root/'cooked.cue').write_text('FILE "cooked.bin" BINARY\n TRACK 01 MODE1/2048\n'
                                  '  INDEX 01 00:00:00\n')
    check(root/'cooked.cue', sector_size=2048)
    (root/'short.iso').write_bytes(iso()[:-1])
    check(root/'short.iso', False)
    bad = bytearray(iso())
    bad[16*2048+80:16*2048+88] = dual(33, 4)
    (root/'outside.iso').write_bytes(bad)
    check(root/'outside.iso', False)
    (root/'missing.cue').write_text('FILE "missing.bin" BINARY\n TRACK 01 MODE1/2352\n'
                                   '  INDEX 01 00:00:00\n')
    check(root/'missing.cue', False)
    (root/'invalid.cue').write_text('FILE "shared.bin" BINARY\n TRACK 01 MODE1/2352\n'
                                   '  INDEX 01 00:00:75\n')
    check(root/'invalid.cue', False)
    (root/'disc (Track 2).bin').write_bytes(b'x')
    check(cue, False)
print('11 synthetic disc diagnostics passed')


def catalog_image(tree, joliet=False):
    """Single descriptor namespace with directories and short fixture files."""
    data=bytearray(iso(joliet))
    dirs={'':24}
    next_sector=25
    for name in sorted(tree):
        parts=name.split('/')[:-1]
        for i in range(1,len(parts)+1):
            d='/'.join(parts[:i])
            if d not in dirs:
                dirs[d]=next_sector
                next_sector+=1
    extents={}
    for name,value in sorted(tree.items()):
        extents[name]=next_sector
        next_sector+=max(1,(len(value)+2047)//2048)
    blocks=max(32,next_sector)
    data.extend(bytes((blocks-32)*2048))
    for index in ([16,17] if joliet else [16]):
        pos=index*2048
        data[pos+80:pos+88]=dual(blocks,4)
    def rec(name,extent,length,isd):
        ident=name if isinstance(name,bytes) else name.encode('utf-16-be' if joliet else 'ascii')
        n=33+len(ident)+(len(ident)%2==0)
        r=bytearray(n)
        r[0]=n
        r[2:10]=dual(extent,4)
        r[10:18]=dual(length,4)
        r[25]=2 if isd else 0
        r[28:32]=dual(1,2)
        r[32]=len(ident)
        r[33:33+len(ident)]=ident
        return r
    for path,sector in dirs.items():
        parent=path.rpartition('/')[0]
        records=[rec(b'\0',sector,2048,True),rec(b'\1',dirs[parent],2048,True)]
        prefix=path+'/' if path else ''
        for name,e in dirs.items():
            if name and name.startswith(prefix) and '/' not in name[len(prefix):] and name!=path:
                records.append(rec(name[len(prefix):],e,2048,True))
        for name,value in tree.items():
            if name.startswith(prefix) and '/' not in name[len(prefix):]:
                records.append(rec(name[len(prefix):]+';1',extents[name],len(value),False))
        r=b''.join(records)
        assert len(r)<=2048
        data[sector*2048:sector*2048+len(r)]=r
    for name,value in tree.items():
        pos=extents[name]*2048
        data[pos:pos+len(value)]=value
    return bytes(data)

def execute(*args, ok=True):
    p=subprocess.run([str(exe),*map(str,args)],capture_output=True,timeout=10)
    assert (p.returncode==0)==ok,(args,p.returncode,p.stdout,p.stderr)
    return p.stdout.decode('utf-8').replace('\r\n', '\n')

with tempfile.TemporaryDirectory() as folder:
    root=pathlib.Path(folder)
    a=root/'a.iso'; b=root/'b.iso'
    one={'Setup/Data/SpiderMan.exe':b'fixture','Setup/Data/game.ini':b'ini',
         'Setup/Data/binkw32.dll':b'dll','Setup/Data/texture.dat':b'tex',
         'Setup/Data/data/COMMON.pkg':b'pkg'}
    two={'SETUP/DATA/SPIDERMAN.EXE':b'fixture','SETUP/DATA/MOVIES/one.bik':b'film',
         'SETUP/DATA/ANIMATIC/two.bik':b'animation'}
    a.write_bytes(catalog_image(one,True))
    b.write_bytes(catalog_image(two))
    assert 'Setup/Data/SpiderMan.exe\t7' in execute('--list-disc',a)
    plan=execute('--plan-install',b,a)
    assert 'candidate_cd1_argument=2\n' in plan and 'merged_files=7\n' in plan and 'identical_duplicates=1\n' in plan, repr(plan)
    execute('--plan-install',a,a,ok=False)
    two['SETUP/DATA/SPIDERMAN.EXE']=b'changed'
    b.write_bytes(catalog_image(two))
    execute('--plan-install',a,b,ok=False)
    b.write_bytes(catalog_image({'bad/CON':b'bad'}))
    execute('--list-disc',b,ok=False)
    b.write_bytes(catalog_image({'bad/FILE':b'x','bad/file':b'y'}))
    execute('--list-disc',b,ok=False)
    b.write_bytes(catalog_image({'caf\u00e9.txt':b'utf8'},True))
    assert 'caf\u00e9.txt\t4' in execute('--list-disc',b)
    bad=bytearray(catalog_image({'file':b'x'}))
    pos=24*2048+68
    bad[pos+2:pos+10]=dual(999,4)
    b.write_bytes(bad)
    execute('--list-disc',b,ok=False)
print('8 catalog and install-plan tests passed')


if sys.platform == 'win32':
    import hashlib
    with tempfile.TemporaryDirectory() as folder:
        root=pathlib.Path(folder)
        a=root/'a.iso'; b=root/'b.iso'; dest=root/'game'
        fixture=b'fixture'
        digest=hashlib.sha256(fixture).hexdigest()
        one={'Setup/Data/SpiderMan.exe':fixture,'Setup/Data/game.ini':b'ini',
             'Setup/Data/binkw32.dll':b'dll','Setup/Data/texture.dat':b'tex',
             'Setup/Data/data/COMMON.pkg':b'p'*7000,
             'Setup/Data/data/EMPTY.txt':b''}
        two={'SETUP/DATA/SPIDERMAN.EXE':fixture,
             'SETUP/DATA/MOVIES/one.bik':b'f'*4444,'SETUP/DATA/ANIMATIC/two.bik':b'animation'}
        a.write_bytes(catalog_image(one,True))
        b.write_bytes(catalog_image(two))
        original_a=hashlib.sha256(a.read_bytes()).digest()
        original_b=hashlib.sha256(b.read_bytes()).digest()
        (root/'exe.bin').write_bytes(fixture)
        fields=execute('--identify-exe',root/'exe.bin')
        assert 'executable_sha256='+digest+'\n' in fields and 'executable_profile=unknown\n' in fields
        execute('--install-only',a,b,dest,ok=False)
        assert not dest.exists()
        execute('--research-extract',a,b,dest,'0'*64,ok=False)
        assert not dest.exists()
        result=execute('--research-extract',b,a,dest,digest)
        assert 'extracted_files=8\n' in result and 'result=data_extracted_not_launched\n' in result
        expected={k[11:].upper():v for k,v in {**one,**two}.items()}
        actual={p.relative_to(dest).as_posix().upper():p.read_bytes() for p in dest.rglob('*') if p.is_file()}
        assert actual==expected,(actual.keys(),expected.keys())
        execute('--research-extract',a,b,dest,digest,ok=False)
        assert actual=={p.relative_to(dest).as_posix().upper():p.read_bytes() for p in dest.rglob('*') if p.is_file()}
        # Inject invalid MODE1 sync into a file sector, after valid directory parsing.
        raw_image=bytearray(raw(catalog_image(two)))
        # Determine movie extent from the synthetic layout: sorted directories then sorted files.
        movie_sector=25+4+1
        raw_image[movie_sector*2352+1]=0
        (root/'bad.bin').write_bytes(raw_image)
        (root/'bad.cue').write_text('FILE "bad.bin" BINARY\n TRACK 01 MODE1/2352\n INDEX 01 00:00:00\n')
        failed=root/'failed'
        execute('--research-extract',a,root/'bad.cue',failed,digest,ok=False)
        assert not failed.exists()
        assert not list(root.glob('.spiderman2k2fix-stage-*'))
        assert hashlib.sha256(a.read_bytes()).digest()==original_a
        assert hashlib.sha256(b.read_bytes()).digest()==original_b
    print('Guarded extraction, SHA-256, read-back, no-overwrite and rollback checks passed')


if sys.platform == 'win32':
    import shutil
    with tempfile.TemporaryDirectory() as folder:
        root=pathlib.Path(folder)
        bin_dir=root/'launcher';bin_dir.mkdir()
        images=root/'images';images.mkdir()
        local=bin_dir/'SpiderMan2k2Fix.exe'
        shutil.copyfile(exe,local)
        data=catalog_image({'Setup/Data/SpiderMan.exe':b'fixture','Setup/Data/game.ini':b'ini',
            'Setup/Data/binkw32.dll':b'dll','Setup/Data/texture.dat':b'tex',
            'Setup/Data/data/COMMON.pkg':b'pkg'},True)
        data=bytearray(data)
        data[16*2048+40:16*2048+72]=b'STM_TEST'.ljust(32,b' ')
        a=images/'first.iso';a.write_bytes(data)
        (images/'second.bin').write_bytes(raw(catalog_image({'Setup/Data/SpiderMan.exe':b'fixture',
            'Setup/Data/MOVIES/one.bik':b'film','Setup/Data/ANIMATIC/two.bik':b'animation'})))
        (images/'audio.bin').write_bytes(bytes(2352*151))
        cue=images/'second.cue'
        cue.write_text('FILE "second.bin" BINARY\n TRACK 01 MODE1/2352\n INDEX 01 00:00:00\n'
            'FILE "audio.bin" BINARY\n TRACK 02 AUDIO\n INDEX 00 00:00:00\n INDEX 01 00:02:00\n')
        log=bin_dir/'SpiderMan2k2Fix_inspect-cd.log'
        def inspect(*args,ok=True):
            p=subprocess.run([str(local),'--inspect-cd',*map(str,args)],cwd=root,capture_output=True,timeout=30)
            assert (p.returncode==0)==ok,(p.returncode,p.stdout,p.stderr)
            return log.read_text(encoding='utf-8')
        s=inspect(images)
        assert s.count('[CD]')==2 and 'candidate_cd=1\n' in s and 'candidate_cd=2\n' in s
        assert 'volume_label=STM_TEST\n' in s and 'audio_tracks=1\n' in s
        assert 'executable_sha256='+hashlib.sha256(b'fixture').hexdigest() in s
        assert 'Setup/Data/game.ini\t3\t'+hashlib.sha256(b'ini').hexdigest() in s
        assert 'bin=audio.bin\t'+str(2352*151)+'\t'+hashlib.sha256((images/'audio.bin').read_bytes()).hexdigest() in s
        assert str(root) not in s and s.splitlines().count('status=ok')==2
        shutil.copyfile(a,bin_dir/'autodetect.iso')
        s=inspect()
        assert 'images=1\n' in s and 'image=autodetect.iso\n' in s and 'second.cue' not in s
        (images/'broken.iso').write_bytes(b'bad')
        s=inspect(images,ok=False)
        assert s.count('[CD]')==3 and 'failed_or_partial_images=1' in s and 'status=error' in s
        assert not (root/'game').exists()
    print('CD inspection: folder, auto discovery, ISO/CUE, hashes, report replacement and error isolation passed')


with tempfile.TemporaryDirectory() as folder:
    root=pathlib.Path(folder)
    (root/'cd1.img').write_bytes(raw(iso()))
    (root/'cd1.cue').write_bytes(b'FILE "cd1.img" BINARY\r\n   TRACK 1 MODE1/2352\r\n   INDEX 1 00:00:00\r\n')
    check(root/'cd1.cue',sector_size=2352,audio_tracks=0)
    (root/'cd2.img').write_bytes(raw(iso())+bytes(2352*151))
    (root/'cd2.cue').write_bytes(b'FILE "cd2.img" BINARY\r\n   TRACK 1 MODE1/2352\r\n   INDEX 1 00:00:00\r\n   TRACK 2 AUDIO\r\n   INDEX 1 00:00:32\r\n')
    check(root/'cd2.cue',sector_size=2352,data_sectors=32,audio_tracks=1)
    (root/'stm.bin').write_bytes(raw(iso())+bytes(2352*151))
    (root/'stm.cue').write_text('FILE "stm.bin" BINARY\n TRACK 01 MODE1/2352\n INDEX 01 00:00:00\n'
                               ' TRACK 02 AUDIO\n PREGAP 00:02:00\n INDEX 01 00:00:32\n REM LEAD-OUT 00:02:33\n')
    check(root/'stm.cue',data_sectors=32,audio_tracks=1)
    one={'Setup/Data/SpiderMan.exe':b'fixture','Setup/Data/game.ini':b'ini',
         'Setup/Data/binkw32.dll':b'dll','Setup/Data/data/COMMON.pkg':b'pkg'}
    two={'Setup/Data/Spiderman.ico':b'icon','Setup/Data/movies/one.bik':b'film',
         'Setup/Data/animatic/two.bik':b'anim'}
    a=root/'a.iso';b=root/'b.iso'
    a.write_bytes(catalog_image(one,True));b.write_bytes(catalog_image(two,True))
    s=execute('--plan-install',b,a)
    assert 'candidate_cd1_argument=2\n' in s and 'merged_files=7\n' in s and 'identical_duplicates=0\n' in s
    if sys.platform=='win32':
        execute('--install-only',a,b,root/'install',ok=False)
        assert not (root/'install').exists()
    # Ambiguous hybrid discs must still fail candidate pairing.
    a.write_bytes(catalog_image({**one,**two},True))
    execute('--plan-install',a,b,ok=False)
print('Single-digit CUE and alternate disc-role regression checks passed')


if sys.platform=='win32':
    import shutil
    with tempfile.TemporaryDirectory() as folder:
        root=pathlib.Path(folder)
        launcher=root/'launcher';launcher.mkdir()
        local=launcher/'SpiderMan2k2Fix.exe';shutil.copyfile(exe,local)
        a=launcher/'random-name.iso';b=launcher/'other.iso'
        fixture=b'fixture';digest=hashlib.sha256(fixture).hexdigest()
        one={'Setup/Data/SpiderMan.exe':fixture,'Setup/Data/game.ini':b'ini',
             'Setup/Data/binkw32.dll':b'dll','Setup/Data/texture.dat':b'tex',
             'Setup/Data/data/COMMON.pkg':b'p'*4000}
        two={'Setup/Data/SpiderMan.exe':fixture,'Setup/Data/movies/one.bik':b'film',
             'Setup/Data/animatic/two.bik':b'anim'}
        a.write_bytes(catalog_image(one,True));b.write_bytes(catalog_image(two,True))
        def local_run(*args,ok=True):
            p=subprocess.run([str(local),*map(str,args)],cwd=root,capture_output=True,timeout=30)
            assert (p.returncode==0)==ok,(args,p.returncode,p.stdout,p.stderr)
            return p.stdout.decode('utf-8').replace('\r\n','\n')
        s=local_run('--plan-install')
        assert 'cd1=random-name.iso\n' in s and 'cd2=other.iso\n' in s and 'merged_files=7\n' in s
        shutil.copyfile(a,launcher/'duplicate.iso')
        local_run('--plan-install',ok=False)
        (launcher/'duplicate.iso').unlink()
        (launcher/'broken.iso').write_bytes(b'bad')
        local_run('--plan-install',ok=False)
        (launcher/'broken.iso').unlink()
        dest=launcher/'game';state=launcher/'state';docs=launcher/'docs';ini=launcher/'SpiderMan2k2Fix.ini'
        update=launcher/'stm_patch_v1.3.exe'
        backup=update.with_suffix('.bak')
        backup.write_bytes(b'backup')
        def check_requirements(report):
            for expected in (
                'SpiderMan2k2Fix requires the following files for a first-time installation:',
                'Spider-Man (2002), original US English PC edition: CD 1 and CD 2 disc images (CUE/BIN or ISO format).',
                'Official, unmodified US 1.3 update: stm_patch_v1.3.exe.',
                'Place all these files in the same folder as SpiderMan2k2Fix.exe, then run SpiderMan2k2Fix again.',
            ):
                assert expected in report,report
        # CI exercises the same installer without showing a blocking desktop dialog.
        env={**os.environ,'SPIDERMAN2K2FIX_NO_ERROR_DIALOG':'1'}
        # Both absent discs and a missing update must display the entire input guide.
        a_backup=a.with_suffix('.bak')
        b_backup=b.with_suffix('.bak')
        a.rename(a_backup);b.rename(b_backup)
        p=subprocess.run([str(local)],cwd=root,capture_output=True,env=env,timeout=30)
        assert p.returncode==1,(p.stdout,p.stderr)
        log=(launcher/'SpiderMan2k2Fix_installer.log').read_text()
        for report in (p.stderr.decode('utf-8'),log):
            assert 'No compatible game disc images found.' in report,report
            check_requirements(report)
        assert 'exit_code=1' in log
        assert not any(path.exists() for path in (dest,state,docs,ini))
        a_backup.rename(a);b_backup.rename(b)
        for missing,expected in ((a,'Could not identify the CD 1 disc image.'),
                                 (b,'Could not identify the CD 2 disc image.')):
            renamed=missing.with_suffix('.bak')
            missing.rename(renamed)
            p=subprocess.run([str(local)],cwd=root,capture_output=True,env=env,timeout=30)
            assert p.returncode==1,(p.stdout,p.stderr)
            report=(launcher/'SpiderMan2k2Fix_installer.log').read_text()
            assert expected in report and expected in p.stderr.decode('utf-8'),report
            check_requirements(report)
            assert 'exit_code=1' in report
            assert not any(path.exists() for path in (dest,state,docs,ini))
            renamed.rename(missing)
        def check_update_error(message,*args):
            p=subprocess.run([str(local),*map(str,args)],cwd=root,capture_output=True,env=env,timeout=30)
            assert p.returncode==1,(args,p.returncode,p.stdout,p.stderr)
            error=p.stderr.decode('utf-8')
            log=(launcher/'SpiderMan2k2Fix_installer.log').read_text()
            for report in (error,log):
                assert message+': stm_patch_v1.3.exe.' in report,report
                check_requirements(report)
            assert 'exit_code=1' in log and 'executable_sha256=' not in log,log
            assert not any(path.exists() for path in (dest,state,docs,ini))
            assert backup.read_bytes()==b'backup'
            assert not list(launcher.glob('.spiderman2k2fix-stage-*'))
        check_update_error('Missing required official US 1.3 update')
        # A detached/captured launch must still publish the complete installer log.
        result=subprocess.run([str(local)],cwd=root,stdin=subprocess.DEVNULL,
                              stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,
                              env=env,timeout=30)
        assert result.returncode==1
        log=(launcher/'SpiderMan2k2Fix_installer.log').read_text()
        assert 'Missing required official US 1.3 update: stm_patch_v1.3.exe.' in log
        check_requirements(log)
        assert 'exit_code=1' in log
        assert not any(path.exists() for path in (dest,state,docs,ini))
        check_update_error('Missing required official US 1.3 update','--install-only')
        check_update_error('Missing required official US 1.3 update','--install-only',a,b,dest)
        update.mkdir()
        check_update_error('Not a regular update file','--install-only')
        update.rmdir()
        update.write_bytes(b'invalid')
        check_update_error('Incorrect update file size','--install-only')
        update.write_bytes(bytes(3115657))
        check_update_error('Incorrect update checksum (SHA-256)','--install-only')
        update.unlink()
        backup.unlink()
        ini.write_text('preserve me')
        local_run('--research-extract',a,b,dest,digest,'--portable',ok=False)
        assert ini.read_text()=='preserve me' and not dest.exists() and not state.exists() and not docs.exists()
        ini.unlink()
        for existing in (state,docs,launcher/'spiderman2002',launcher/'spiderman2k2fix'):
            existing.mkdir()
            (existing/'keep.txt').write_text('preserve me')
            local_run('--research-extract',a,b,dest,digest,'--portable',ok=False)
            assert (existing/'keep.txt').read_text()=='preserve me' and not dest.exists() and not ini.exists()
            shutil.rmtree(existing)
        local_run('--research-extract',b,a,dest,digest,'--portable')
        assert (dest/'SpiderMan.exe').read_bytes()==fixture
        assert ini.read_text()=='[Graphics]\nAspectRatio=auto\nFPSLimit=0\n\n[Features]\nLoadingTipsDuration=5000\nLoadingWaitDuration=2500\nVibration=1\n\n[Debug]\nLog=0\n'
        receipt=(state/'installation.tsv').read_text()
        assert 'files=7\n' in receipt and 'SpiderMan.exe\t7\t'+digest in receipt
        assert (docs/'installation.txt').is_file()
        assert not (launcher/'spiderman2002').exists() and not (launcher/'spiderman2k2fix').exists()
        local_run('--verify')
        assert not list(launcher.glob('.spiderman2k2fix-stage-*'))
        local_run('--install-only',ok=False)
        assert (dest/'SpiderMan.exe').read_bytes()==fixture
    print('Automatic source discovery and portable layout regression checks passed')


if sys.platform=='win32':
    import shutil
    with tempfile.TemporaryDirectory() as folder:
        root=pathlib.Path(folder)
        local=root/'SpiderMan2k2Fix.exe';shutil.copyfile(exe,local)
        a=root/'a.iso';b=root/'b.iso';dest=root/'game'
        fixture=b'fixture';digest=hashlib.sha256(fixture).hexdigest()
        one={'Setup/Data/SpiderMan.exe':fixture,'Setup/Data/game.ini':b'ini',
             'Setup/Data/binkw32.dll':b'dll','Setup/Data/texture.dat':b'tex',
             'Setup/Data/data/COMMON.pkg':b'pkg'}
        two={'Setup/Data/SpiderMan.exe':fixture,'Setup/Data/movies/one.bik':b'film',
             'Setup/Data/animatic/two.bik':b'anim'}
        a.write_bytes(catalog_image(one,True));b.write_bytes(catalog_image(two,True))
        installer_log=root/'SpiderMan2k2Fix_installer.log'
        log=root/'SpiderMan2k2Fix.log'
        def run(*args,ok=True):
            p=subprocess.run([str(local),*map(str,args)],capture_output=True,timeout=30)
            assert (p.returncode==0)==ok,(args,p.returncode,p.stdout,p.stderr)
            return p.stdout.decode('utf-8').replace('\r\n','\n')
        run('--install-only',ok=False)
        assert 'exit_code=1' in installer_log.read_text()
        assert not log.exists()
        run('--research-extract',a,b,dest,digest,'--portable')
        a.unlink();b.unlink()
        installer_before=installer_log.read_bytes()
        s=run('--verify')
        assert installer_log.read_bytes()==installer_before
        assert 'verified_files=6\n' in s and 'mutable_presence_only=1\n' in s
        assert 'reference_inventory_match=0\n' in s
        assert 'action=verify' in log.read_text() and 'action=install-only' not in log.read_text()
        (dest/'game.ini').write_bytes(b'changed settings')
        (dest/'save.dat').write_bytes(b'preserve save')
        run('--verify')
        assert (dest/'save.dat').read_bytes()==b'preserve save'
        (dest/'data'/'COMMON.pkg').write_bytes(b'bad')
        run('--verify',ok=False)
        assert 'SHA-256 mismatch' in log.read_text()
        (dest/'data'/'COMMON.pkg').write_bytes(b'pkg')
        (dest/'movies'/'one.bik').unlink()
        run('--verify',ok=False)
        assert 'Missing or unsafe file' in log.read_text()
        (dest/'movies'/'one.bik').write_bytes(b'film')
        receipt=root/'state'/'installation.tsv'
        valid=receipt.read_text()
        receipt.write_text(valid.replace('texture.dat\t','../texture.dat\t'))
        run('--verify',ok=False)
        receipt.write_text(valid.replace('texture.dat\t','SpiderMan.exe\t'))
        run('--verify',ok=False)
        receipt.write_text(valid+'unexpected\n')
        run('--verify',ok=False)
        receipt.write_text(valid)
        run('--verify')
        assert not list(root.glob('.spiderman2k2fix-stage-*'))
    print('Receipt verification, mutable settings, missing/corrupt files, unsafe receipt and noncumulative log checks passed')


# Regression for the exact STM_Disk1 CUE syntax supplied by the maintainer.
with tempfile.TemporaryDirectory() as folder:
    root=pathlib.Path(folder)
    cue=root/'STM_Disk1.cue'
    cue.write_bytes(b'FILE "STM_Disk1.bin" BINARY\r\n  TRACK 01 MODE1/2352\r\n    INDEX 01 00:00:00\r\n  REM LEAD-OUT 68:43:70\r\n')
    def error(*args):
        p=subprocess.run([str(exe),*map(str,args)],capture_output=True,timeout=10)
        assert p.returncode!=0,(p.stdout,p.stderr)
        return p.stderr.decode('utf-8')
    assert 'Missing or inaccessible CUE data file: STM_Disk1.bin' in error('--inspect-disc',cue)
    rawfile=root/'STM_Disk1.bin'
    rawfile.write_bytes(raw(iso()))
    check(cue,sector_size=2352,data_sectors=32)
    rawfile.write_bytes(raw(iso())+b'x')
    assert 'incomplete sector: STM_Disk1.bin' in error('--inspect-disc',cue)
    broken=bytearray(raw(iso()))
    broken[16*2352+1]=0
    rawfile.write_bytes(broken)
    assert 'Invalid MODE1 raw sector at LBA 16' in error('--inspect-disc',cue)
    bad=bytearray(iso())
    bad[16*2048+80:16*2048+88]=dual(33,4)
    rawfile.write_bytes(raw(bad))
    assert 'declared_blocks=33 data_sectors=32' in error('--inspect-disc',cue)
    if sys.platform=='win32':
        import shutil
        local=root/'SpiderMan2k2Fix.exe';shutil.copyfile(exe,local)
        (root/'other.iso').write_bytes(b'bad')
        p=subprocess.run([str(local),'--install-only'],capture_output=True,timeout=10)
        assert p.returncode!=0
        log=(root/'SpiderMan2k2Fix_installer.log').read_text()
        assert 'Unreadable image: STM_Disk1.cue' in log and 'declared_blocks=33 data_sectors=32' in log
        assert 'Unreadable image: other.iso' in log and 'ISO size is not a multiple of 2048' in log
        assert not (root/'game').exists()
print('Original CUE syntax and actionable discovery errors verified')


# Distinguish each previously grouped unsupported ISO directory record condition.
with tempfile.TemporaryDirectory() as folder:
    root=pathlib.Path(folder)
    image=root/'record.iso'
    # Joliet file record follows the two 34-byte dot entries in synthetic root.
    clean=catalog_image({'test.bin':b'x'},True)
    rec=24*2048+68
    for changes,reason,detail in [
        ({1:1},'extended_attributes','extended_attribute_blocks=1'),
        ({26:1,27:1},'interleaved','file_unit_size=1; interleave_gap_size=1'),
        ({25:128},'multi_extent','flags=128'),
        ({28:2,29:0,30:0,31:2},'unsupported_volume_sequence','volume_sequence_le=2; volume_sequence_be=2'),
        ({28:1,29:0,30:0,31:2},'volume_sequence_endian_mismatch','volume_sequence_le=1; volume_sequence_be=2'),
    ]:
        bad=bytearray(clean)
        for offset,value in changes.items():bad[rec+offset]=value
        image.write_bytes(bad)
        p=subprocess.run([str(exe),'--list-disc',str(image)],capture_output=True,timeout=10)
        assert p.returncode!=0
        err=p.stderr.decode('utf-8')
        assert 'test.bin' in err and reason in err and detail in err and 'directory_lba=24; record_offset=68' in err,err
    image.write_bytes(clean)
    assert 'test.bin\t1' in execute('--list-disc',image)
print('Specific ISO directory-record rejection diagnostics passed')


with tempfile.TemporaryDirectory() as folder:
    root=pathlib.Path(folder)
    image=root/'stm.iso'
    clean=bytearray(catalog_image({'test.bin':b'x'},True))
    dot=24*2048
    for pos in (dot,dot+34):
        clean[pos+28:pos+32]=bytes(4)
    image.write_bytes(clean)
    p=subprocess.run([str(exe),'--list-disc',str(image)],capture_output=True,timeout=10)
    assert p.returncode==0 and b'test.bin\t1' in p.stdout and b'zero_volume_sequence_records=2' in p.stderr,(p.stdout,p.stderr)
    ordinary=bytearray(clean)
    ordinary[dot+68+28:dot+68+32]=bytes(4)
    image.write_bytes(ordinary)
    p=subprocess.run([str(exe),'--list-disc',str(image)],capture_output=True,timeout=10)
    assert p.returncode==0 and b'zero_volume_sequence_records=3' in p.stderr,(p.stdout,p.stderr)
    # Zero descriptor metadata may be mixed with conventional one values.
    ordinary[16*2048+120:16*2048+124]=dual(1,2)
    image.write_bytes(ordinary)
    assert 'test.bin\t1' in execute('--list-disc',image)
    # Disagreeing endian copies must not enable ordinary zero records.
    ordinary[17*2048+120:17*2048+124]=b'\x01\x00\x00\x00'
    image.write_bytes(ordinary)
    execute('--list-disc',image,ok=False)
    for sector in (16,17):
        ordinary[sector*2048+120:sector*2048+128]=dual(1,2)+dual(1,2)
    image.write_bytes(ordinary)
    p=subprocess.run([str(exe),'--list-disc',str(image)],capture_output=True,timeout=10)
    assert p.returncode==0 and b'zero_volume_sequence_records=3' in p.stderr,(p.stdout,p.stderr)
    (root/'stm.bin').write_bytes(raw(ordinary))
    (root/'stm.cue').write_text('FILE "stm.bin" BINARY\n TRACK 01 MODE1/2352\n INDEX 01 00:00:00\n')
    assert 'test.bin\t1' in execute('--list-disc',root/'stm.cue')
    ordinary[17*2048+120:17*2048+124]=dual(2,2)
    image.write_bytes(ordinary)
    execute('--list-disc',image,ok=False)
    malformed=bytearray(clean)
    malformed[dot+30:dot+32]=b'\0\1'
    image.write_bytes(malformed)
    execute('--list-disc',image,ok=False)
    malformed=bytearray(clean)
    malformed[dot+1]=1
    image.write_bytes(malformed)
    execute('--list-disc',image,ok=False)
print('Joliet zero volume sequence compatibility checks passed')


# Reproduce both real disc roles with zeroed Joliet directory records.
with tempfile.TemporaryDirectory() as folder:
    root=pathlib.Path(folder)
    one={'Setup/Data/SpiderMan.exe':b'fixture','Setup/Data/game.ini':b'ini',
         'Setup/Data/binkw32.dll':b'dll','Setup/Data/texture.dat':b'tex',
         'Setup/Data/data/COMMON.pkg':b'pkg','autorun.inf':b'autorun'}
    two={'Setup/Data/SpiderMan.exe':b'fixture','Setup/Data/movies/one.bik':b'film',
         'Setup/Data/animatic/two.bik':b'anim','autorun.inf':b'autorun'}
    def zero_catalog(tree):
        data=bytearray(catalog_image(tree,True))
        dirs={''}
        for name in tree:
            parts=name.split('/')[:-1]
            for i in range(1,len(parts)+1):dirs.add('/'.join(parts[:i]))
        for sector in range(24,25+len(dirs)-1):
            pos=sector*2048
            while pos<(sector+1)*2048 and data[pos]:
                data[pos+28:pos+32]=bytes(4)
                pos+=data[pos]
        return bytes(data)
    for name,tree in [('STM_Disk1',one),('STM_Disk2',two)]:
        (root/(name+'.bin')).write_bytes(raw(zero_catalog(tree)))
        (root/(name+'.cue')).write_text('FILE "'+name+'.bin" BINARY\n TRACK 01 MODE1/2352\n INDEX 01 00:00:00\n')
    a=root/'STM_Disk1.cue';b=root/'STM_Disk2.cue'
    assert 'autorun.inf\t7' in execute('--list-disc',a)
    plan=execute('--plan-install',a,b)
    assert 'merged_files=7\n' in plan and 'zero_volume_sequence_records=' in plan
    # Tolerance never permits out-of-bounds ordinary extents.
    bad=bytearray(zero_catalog({'autorun.inf':b'x'}))
    bad[24*2048+68+2:24*2048+68+10]=dual(999,4)
    (root/'bad.iso').write_bytes(bad)
    execute('--list-disc',root/'bad.iso',ok=False)
print('Legacy zero descriptor and two-disc Joliet catalog checks passed')


# Understated volume sizes on legacy raw Joliet images: only local file
# extents with valid MODE1 sectors beyond the declared volume are tolerated.
with tempfile.TemporaryDirectory() as folder:
    root=pathlib.Path(folder)
    payload=b'x'*18000
    image=bytearray(catalog_image({'test.bin':payload},True))
    # File begins at 25, extends beyond declared block 30, but fits raw track.
    for sec in (16,17):
        image[sec*2048+80:sec*2048+88]=dual(30,4)
    for pos in (24*2048,24*2048+34,24*2048+68):
        image[pos+28:pos+32]=bytes(4)
    cue=root/'stm.cue';binfile=root/'stm.bin'
    cue.write_text('FILE "stm.bin" BINARY\n TRACK 01 MODE1/2352\n INDEX 01 00:00:00\n')
    binfile.write_bytes(raw(image))
    p=subprocess.run([str(exe),'--list-disc',str(cue)],capture_output=True,timeout=10)
    assert p.returncode==0 and b'test.bin\t18000' in p.stdout and b'extended_file_extents=1' in p.stderr,(p.stdout,p.stderr)
    # Ordinary cooked ISO still enforces the declared volume boundary.
    (root/'cooked.iso').write_bytes(image)
    execute('--list-disc',root/'cooked.iso',ok=False)
    # No tolerance for missing data sectors, even with zero sequence fields.
    binfile.write_bytes(raw(image[:-2048]))
    execute('--list-disc',cue,ok=False)
    # Raw audio or invalid MODE1 headers in the overrun are rejected.
    damaged=bytearray(raw(image))
    damaged[31*2352:32*2352]=bytes(2352)
    binfile.write_bytes(damaged)
    execute('--list-disc',cue,ok=False)
    # The CUE's audio boundary is authoritative even when bytes follow it.
    binfile.write_bytes(raw(image)+bytes(2352*151))
    cue.write_text('FILE "stm.bin" BINARY\n TRACK 01 MODE1/2352\n INDEX 01 00:00:00\n TRACK 02 AUDIO\n INDEX 01 00:00:32\n')
    execute('--list-disc',cue,ok=False)
    # A normal Joliet image without zero metadata must not get this exception.
    strict=bytearray(image)
    for pos in (24*2048,24*2048+34,24*2048+68):
        strict[pos+28:pos+32]=dual(1,2)
    binfile.write_bytes(raw(strict))
    cue.write_text('FILE "stm.bin" BINARY\n TRACK 01 MODE1/2352\n INDEX 01 00:00:00\n')
    execute('--list-disc',cue,ok=False)
    # Directory extents outside the declared volume still fail.
    bad=bytearray(catalog_image({'sub/test.bin':b'x'},True))
    for pos in (24*2048,24*2048+34,24*2048+68):
        bad[pos+28:pos+32]=bytes(4)
    bad[24*2048+68+2:24*2048+68+10]=dual(31,4)
    for sec in (16,17):
        bad[sec*2048+80:sec*2048+88]=dual(30,4)
    binfile.write_bytes(raw(bad))
    execute('--list-disc',cue,ok=False)
print('Legacy Joliet raw extent boundary and MODE1 validation checks passed')


if sys.platform=='win32':
    import shutil
    with tempfile.TemporaryDirectory() as folder:
        root=pathlib.Path(folder)
        local=root/'SpiderMan2k2Fix.exe';shutil.copyfile(exe,local)
        data=bytearray(catalog_image({'test.bin':b'fixture'},True))
        data[16*2048+120:16*2048+128]=dual(1,2)+dual(1,2)
        data[17*2048+120:17*2048+128]=bytes(8)
        # Standard Mode 1 EDC over sync, header and payload.
        def edc(block):
            crc=0
            for byte in block:
                crc ^= byte
                for _ in range(8):
                    crc=(crc>>1)^(0xd8018001 if crc&1 else 0)
            return crc.to_bytes(4,'little')
        # Reference parity generated with explicit finite-field polynomial
        # operations, independent of the C++ lookup tables.
        def mul2(x):
            return ((x<<1)^ (0x11d if x&128 else 0))&255
        inverse3={x^mul2(x):x for x in range(256)}
        def parity(src,major,minor,major_step,minor_step):
            first=[];second=[]
            for row in range(major):
                values=[src[((row//2)*major_step+row%2+i*minor_step)%(major*minor)] for i in range(minor)]
                a=0;b=0
                for v in values:
                    a=mul2(a^v);b^=v
                x=inverse3[mul2(a)^b]
                first.append(x);second.append(x^b)
            return bytes(first+second)
        raw_data=bytearray(raw(data))
        count=len(raw_data)//2352
        for i in range(count):
            offset=i*2352
            raw_data[offset+2064:offset+2068]=edc(raw_data[offset:offset+2064])
            raw_data[offset+2076:offset+2248]=parity(raw_data[offset+12:offset+2076],86,24,2,86)
            raw_data[offset+2248:offset+2352]=parity(raw_data[offset+12:offset+2248],52,43,86,88)
        # These sectors are outside the directory/file contents of the fixture.
        raw_data[2*2352+16]^=1
        raw_data[3*2352+1]=0
        raw_data[4*2352+2076]^=1
        raw_data[5*2352+2248]^=1
        # The audio track must not be interpreted as Mode 1.
        (root/'disc.bin').write_bytes(raw_data+bytes(2352*151))
        cue=root/'disc.cue'
        cue.write_text('FILE "disc.bin" BINARY\n TRACK 01 MODE1/2352\n INDEX 01 00:00:00\n'
            ' TRACK 02 AUDIO\n INDEX 01 00:00:'+str(count)+'\n')
        p=subprocess.run([str(local),'--inspect-cd',str(cue)],capture_output=True,timeout=30)
        assert p.returncode==0,(p.stdout,p.stderr)
        report=(root/'SpiderMan2k2Fix_inspect-cd.log').read_text()
        assert 'raw_sectors_checked='+str(count)+'\n' in report
        assert 'raw_invalid_mode1_headers=1\n' in report and 'raw_edc_mismatches=1\n' in report
        assert 'raw_invalid_header_example_lba=3\n' in report and 'raw_edc_mismatch_example_lba=2\n' in report
        assert 'type=primary\tblocks_le=' in report and 'type=joliet\tblocks_le=' in report
        assert 'set_le=0\tset_be=0\tsequence_le=0\tsequence_be=0' in report
        assert 'primary_catalog_status=' in report and '[SELECTED_CATALOG]' in report
        assert 'raw_ecc_checked='+str(count-1)+'\n' in report
        assert 'raw_ecc_p_mismatches=2\n' in report and 'raw_ecc_q_mismatches=2\n' in report
        assert 'raw_edc_ok_ecc_mismatch=2\n' in report and 'raw_ecc_mismatch_example_lba=4\n' in report
        assert 'raw_ecc_mismatch_example_lba=5\n' in report and 'status=ok' in report
        cooked=root/'disc.iso';cooked.write_bytes(data)
        p=subprocess.run([str(local),'--inspect-cd',str(cooked)],capture_output=True,timeout=30)
        assert p.returncode==0,(p.stdout,p.stderr)
        assert 'raw_scan_status=not_applicable_cooked_data' in (root/'SpiderMan2k2Fix_inspect-cd.log').read_text()
    print('Independent descriptor reporting, raw EDC checks and audio boundary tests passed')


if sys.platform=='win32':
    import shutil
    with tempfile.TemporaryDirectory() as folder:
        root=pathlib.Path(folder)
        local=root/'SpiderMan2k2Fix.exe';shutil.copyfile(exe,local)
        a=root/'a.iso';b=root/'b.iso';game=root/'game'
        fixture=b'fixture';digest=hashlib.sha256(fixture).hexdigest()
        one={'Setup/Data/SpiderMan.exe':fixture,'Setup/Data/game.ini':b'ini',
             'Setup/Data/binkw32.dll':b'dll','Setup/Data/texture.dat':b'tex',
             'Setup/Data/data/COMMON.pkg':b'pkg'}
        two={'Setup/Data/SpiderMan.exe':fixture,'Setup/Data/movies/one.bik':b'film',
             'Setup/Data/animatic/two.bik':b'anim'}
        a.write_bytes(catalog_image(one,True));b.write_bytes(catalog_image(two,True))
        def runtime_run(*args,ok=True):
            p=subprocess.run([str(local),*map(str,args)],capture_output=True,timeout=30)
            assert (p.returncode==0)==ok,(args,p.stdout,p.stderr)
            return p.stdout.decode('utf-8').replace('\r\n','\n')
        runtime_run('--research-extract',a,b,game,digest,'--portable')
        audit=runtime_run('--audit-cd2-resources',b)
        assert 'cd2_movie_files=1\n' in audit and 'cd2_animatic_files=1\n' in audit
        assert 'cd2_resource_matches=2\n' in audit and 'cd2_resource_errors=0\n' in audit
        assert 'runtime_file_access_observed=0\n' in audit and 'game_process_started=0\n' in audit
        assert 'cd2_resource_matches=2\n' in runtime_run('--audit-cd2-resources')
        runtime_run('--audit-cd2-resources',a,ok=False)
        movie=game/'movies'/'one.bik'
        movie.write_bytes(b'fail')
        audit=runtime_run('--audit-cd2-resources',b,ok=False)
        assert 'Resource content mismatch' in audit and 'cd2_resource_errors=1\n' in audit
        movie.unlink()
        audit=runtime_run('--audit-cd2-resources',b,ok=False)
        assert 'Missing or unsafe local resource' in audit and 'cd2_resource_errors=1\n' in audit
        movie.write_bytes(b'film')
        assert 'cd2_resource_matches=2\n' in runtime_run('--audit-cd2-resources',b)
        a.unlink();b.unlink()
        target=game/'fix.dll'
        before={str(p.relative_to(game)):p.read_bytes() for p in game.rglob('*') if p.is_file()}
        result=runtime_run('--diagnose-launch',ok=False)
        assert 'runtime_environment=Windows native\n' in result
        assert 'optical_scan_status=' in result
        assert 'game_process_started=1' not in result
        assert {str(p.relative_to(game)):p.read_bytes() for p in game.rglob('*') if p.is_file()}==before
        assert not target.exists()
        runtime_log=root/'SpiderMan2k2Fix.log'
        diagnostic_before=runtime_log.read_bytes()
        runtime_run(ok=False)
        assert runtime_log.read_bytes()==diagnostic_before # Log=0
        ini=root/'SpiderMan2k2Fix.ini'
        ini.write_text(ini.read_text().replace('Log=0','Log=1'))
        runtime_run(ok=False)
        assert 'action=native-launch' in runtime_log.read_text()
        ini.write_text(ini.read_text().replace('Log=1','Log=0'))
        for option in ('--launch-windowed','--launch-borderless','--launch-movie-fix','--launch-original','--launch-hd'):
            report=runtime_run(option,ok=False)
            assert 'game_process_started=1' not in report
            assert 'game_window_experiment=' not in report
        assert not target.exists() # Unsupported fixture never starts.
        assert not (game/'SpiderMan.movie-test.exe').exists()
        s=runtime_run('--runtime-check')
        assert 'runtime_abi=1\n' in s and 'runtime_loaded_in_game=0\n' in s
        assert 'runtime_graphics_plan_abi=ok\n' in s
        payload=target.read_bytes();assert payload[:2]==b'MZ'
        stamp=target.stat().st_mtime_ns
        installer_log=root/'SpiderMan2k2Fix_installer.log'
        install_before=installer_log.read_bytes()
        assert 'action=update-runtime' in installer_log.read_text()
        assert 'action=runtime-check' in runtime_log.read_text()
        assert 'action=update-runtime' not in runtime_log.read_text()
        assert 'runtime_dll=unchanged\n' in runtime_run('--runtime-check')
        assert target.stat().st_mtime_ns==stamp
        assert installer_log.read_bytes()==install_before
        target.write_bytes(b'old DLL')
        assert 'runtime_dll=installed_or_updated\n' in runtime_run('--runtime-check')
        assert target.read_bytes()==payload
        assert not list(game.glob('fix.dll.*')) and not list(game.glob('.spiderman2k2fix-stage-*'))
        assert (game/'SpiderMan.exe').read_bytes()==fixture
        runtime_run('--verify')
        target.unlink();target.mkdir()
        runtime_run('--runtime-check',ok=False)
        assert target.is_dir()
    print('Embedded runtime ABI, no-backup replacement and unsupported launch guards passed')


if sys.platform=='win32':
    import shutil, struct
    with tempfile.TemporaryDirectory() as folder:
        root=pathlib.Path(folder)
        local=root/'SpiderMan2k2Fix.exe';shutil.copyfile(exe,local)
        # Minimal PE32 data fixture, never executable. File-backed import names,
        # lookup table, IAT, ordinal and descriptor terminator.
        pe=bytearray(0x600)
        def w16(off,v):struct.pack_into('<H',pe,off,v)
        def w32(off,v):struct.pack_into('<I',pe,off,v)
        pe[:2]=b'MZ';w32(60,0x80)
        pe[0x80:0x84]=b'PE\0\0';w16(0x84,0x14c);w16(0x86,1);w16(0x94,224)
        opt=0x98;w16(opt,0x10b);w32(opt+60,0x200);w32(opt+92,16)
        w32(opt+104,0x1000);w32(opt+108,40)
        section=opt+224;pe[section:section+6]=b'.idata'
        w32(section+8,0x400);w32(section+12,0x1000);w32(section+16,0x400);w32(section+20,0x200)
        w32(0x200,0x1040);w32(0x20c,0x1080);w32(0x210,0x1060)
        for off in (0x240,0x260):
            w32(off,0x10a0);w32(off+4,0x80000007)
        pe[0x280:0x289]=b'd3d8.dll\0'
        symbol=b'Direct3DCreate8\0';pe[0x2a2:0x2a2+len(symbol)]=symbol
        fixture=root/'fixture.exe';fixture.write_bytes(pe)
        def inspect_pe(ok):
            p=subprocess.run([str(local),'--inspect-imports',str(fixture)],capture_output=True,timeout=30)
            assert (p.returncode==0)==ok,(p.stdout,p.stderr)
            return p.stdout.decode('utf-8').replace('\r\n','\n')
        s=inspect_pe(True)
        assert 'module=d3d8.dll\n' in s and 'name=Direct3DCreate8\n' in s
        assert 'ordinal=7\n' in s and 'import_symbols=2\n' in s
        assert 'direct3dcreate8_static_import=1\n' in s
        assert fixture.read_bytes()==pe
        w32(0x20c,0x5000);fixture.write_bytes(pe)
        inspect_pe(False)
        w32(0x20c,0x1080);w32(opt+108,20);fixture.write_bytes(pe)
        inspect_pe(False)
        w32(opt+108,40);w32(0x240,0x1400);fixture.write_bytes(pe)
        inspect_pe(False)
    print('Read-only PE import report, named/ordinal imports and malformed bounds checks passed')


if sys.platform=='win32':
    import shutil
    with tempfile.TemporaryDirectory() as folder:
        root=pathlib.Path(folder)
        local=root/'SpiderMan2k2Fix.exe';shutil.copyfile(exe,local)
        ini=root/'SpiderMan2k2Fix.ini'
        def graphics_report(config,ok=True):
            ini.write_text(config)
            p=subprocess.run([str(local),'--diagnose-graphics'],capture_output=True,timeout=30)
            assert (p.returncode==0)==ok,(p.stdout,p.stderr)
            assert ini.read_text()==config
            return p.stdout.decode('utf-8').replace('\r\n','\n')
        s=graphics_report('[Debug]\nLog=0\n')
        assert 'graphics_aspect_ratio=auto\n' in s and 'graphics_fps_limit_requested=0\n' in s
        assert 'graphics_applied_in_game=0\n' in s and 'graphics_frame_budget_ns=0\n' in s
        s=graphics_report('[Graphics]\nAspectRatio=4:3\nFPSLimit=60\n')
        assert 'graphics_aspect_ratio=4:3\n' in s and 'graphics_fps_limit_requested=60\n' in s
        assert 'graphics_frame_budget_ns=16666667\n' in s
        s=graphics_report('[Graphics]\nFPSLimit=0\n')
        assert 'graphics_fps_limit_requested=0\n' in s and 'graphics_frame_budget_ns=0\n' in s
        for bad in ['FPSLimit=-1','FPSLimit=30','FPSLimit=120','FPSLimit=241','FPSLimit=60x','AspectRatio=stretch']:
            graphics_report('[Graphics]\n'+bad+'\n',False)
        assert not (root/'game').exists()
    print('Graphics configuration defaults, validation and read-only report tests passed')
