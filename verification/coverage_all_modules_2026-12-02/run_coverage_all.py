import subprocess, sys, re, os, glob, json
ROOT='.'; os.chdir(ROOT)
OBJ=ROOT+'/_cov_obj'; BIN=ROOT+'/_cov_bin'; os.makedirs(OBJ,exist_ok=True); os.makedirs(BIN,exist_ok=True)
INC=['-I'+d for d in ['diagnostic_service','communication_interface','fault_management','ecu_core','sensor_acquisition',
     'watchdog_health_monitoring','startup_lifecycle','runtime_supervision','software_clock_scheduler','operating_mode_management','.']]
prod=[l.strip() for l in open('verification/coverage_all_modules_2026-12-02/production_files.txt') if l.strip() and 'libc_link_test' not in l]
idx={}; objs={}
for f in prod:
    o=OBJ+'/'+f.replace('/','__').replace('.c','.o')
    r=subprocess.run(['gcc','-std=c11','-O0','-g','--coverage','-w','-c',*INC,f,'-o',o],capture_output=True,text=True)
    if r.returncode: print('COMPILE FAIL',f,r.stderr[:200]); continue
    objs[f]=o
    for l in subprocess.run(['nm',o],capture_output=True,text=True).stdout.splitlines():
        p=l.split()
        if len(p)==3 and p[1] in 'TDBR' and p[2] not in idx: idx[p[2]]=o
tests=[l.strip().lstrip('./') for l in open('verification/coverage_all_modules_2026-12-02/test_files.txt') if l.strip() and 'test_arm_runtime' not in l]
tests+=['coverage/issue11_fresh_20261201/warning_branch/test_warning_recovery.c',
        'coverage/issue11_fresh_20261201/fault_injection/test_sensor_fault_injection.c',
        'coverage/issue11_fresh_20261201/boundary_tests/test_diagnostic_boundaries.c']
helpers={'test_uart_backend.h':'communication_interface/test_uart_backend.c','test_uart_mock.h':'communication_interface/test_uart_mock.c'}
results=[]
for t in tests:
    name=os.path.basename(t)[:-2]
    if name in ('test_uart_backend','test_uart_mock'): continue
    src=open(t).read()
    extra=[c for h,c in helpers.items() if h in src]
    links=[]
    ok=False; msg=''
    for _ in range(25):
        r=subprocess.run(['gcc','-std=c11','-O0','-g','--coverage','-w',*INC,t,*extra,*links,'-o',BIN+'/'+name],capture_output=True,text=True)
        if r.returncode==0: ok=True; break
        und=set(re.findall(r"undefined reference to `([^']+)'",r.stderr))
        if not und: msg=r.stderr[:300]; break
        add=[idx[s] for s in und if s in idx and idx[s] not in links]
        if not add: msg='unresolved '+','.join(sorted(und)); break
        links+=sorted(set(add))
    if not ok: results.append((t,'BUILD FAIL',msg)); continue
    try:
        r=subprocess.run([BIN+'/'+name],capture_output=True,text=True,timeout=20,cwd=BIN)
        out=r.stdout+r.stderr
        open(BIN+'/'+name+'.log','w').write(out)
        results.append((t,'exit=%d'%r.returncode,' | '.join(l for l in out.splitlines()[-4:] if l.strip())[:160]))
    except subprocess.TimeoutExpired:
        results.append((t,'TIMEOUT',''))
for t,s,m in results: print(f'{s:10} {t}  :: {m}')
