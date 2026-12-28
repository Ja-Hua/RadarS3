import re,os,subprocess,glob,sys,json,shutil
import lizard
HW=re.compile(r'\b(Serial|Wire|SPI|digitalWrite|pinMode|ledc\w+|tft|lcd|t_|ts_|s_|touch|panel|sensor|prefs|p)\s*(\.|\()|\bdelay\(|ledcSetup')
res={}
for v,d in(('original','original/RadarS3'),('A','A_LLM/RadarS3'),('B','B_MIAT/RadarS3')):
    fs=[f for f in sorted(glob.glob(d+'/*'))]; fn=[];nloc=0
    for f in fs:
        src=open(f).read(); a=lizard.analyze_file.analyze_source_code(f.rsplit('.',1)[0]+'.cpp',src); nloc+=a.nloc; L=src.split('\n')
        for x in a.function_list:
            body='\n'.join(L[x.start_line-1:x.end_line]); body=body.replace('sensor.','wrapped_') if v=='A' and f.endswith('.ino') else body; fn.append((x.cyclomatic_complexity,x.name,os.path.basename(f),bool(HW.search(re.sub(r'"[^"]*"','',body))),x.nloc))
    cc=[f[0] for f in fn]
    allsrc='\n'.join(open(f).read() for f in fs)
    ids=sorted(set(re.findall(r'\[(R\d\d)\]',allsrc)))
    o=f'/tmp/{v}.o'; G='ext/Adafruit-GFX-Library/src'
    subprocess.run(['g++','-std=gnu++17','-O0','-w','-DARDUINO=10819','-Isim','-Iext/vl53l0x-arduino','-I'+G,'-I'+d,'-include','Arduino.h','-c','-x','c++',d+'/RadarS3.ino','-o',o],check=True)
    nm=subprocess.run(['nm','-C',o],capture_output=True,text=True).stdout
    gl=[l.split(None,2)[2] for l in nm.split('\n') if len(l.split(None,2))==3 and l.split(None,2)[1] in 'BbDd' and '::' not in l and 'guard' not in l and '__' not in l]
    res[v]=dict(files=len(fs),nloc=nloc,funcs=len(fn),cc_avg=round(sum(cc)/len(cc),2),cc_max=max(cc),cc_top=[(c,n,f) for c,n,f,_,_ in sorted(fn,reverse=True)[:4]],over10=sum(c>10 for c in cc),hwfree=sum(not f[3] for f in fn),hwfree_pct=round(100*sum(not f[3] for f in fn)/len(fn)),globals=len(gl),glist=gl,req_ids=len(ids),missing=[f'R{i:02d}' for i in range(1,21) if f'R{i:02d}' not in ids])
json.dump(res,open('out/static.json','w'),ensure_ascii=False,indent=1)
for k,r in res.items(): print(k,{a:b for a,b in r.items()})
