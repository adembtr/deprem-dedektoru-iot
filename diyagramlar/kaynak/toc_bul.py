import subprocess,sys,json,re
pdf=sys.argv[1]; out=sys.argv[2]
js=open(sys.argv[3] if len(sys.argv)>3 else 'rapor.js',encoding='utf-8').read()  # 3. arguman: rapor ureticisi
bas=[m.group(2) for m in re.finditer(r"\bH([12])\('([^']+)'\)",js)]
n=int(re.search(r'Pages:\s+(\d+)',subprocess.run(['pdfinfo',pdf],capture_output=True,text=True).stdout).group(1))
sayfa={}
for p in range(3,n+1):
    t=subprocess.run(['pdftotext','-f',str(p),'-l',str(p),'-layout',pdf,'-'],capture_output=True,text=True).stdout
    lines=[re.sub(r'\s+',' ',l).strip() for l in t.splitlines()]
    for b in bas:
        if b not in sayfa and b in lines: sayfa[b]=p
eksik=[b for b in bas if b not in sayfa]
print('eksik:',eksik)
json.dump(sayfa,open(out,'w',encoding='utf-8'),ensure_ascii=False,indent=0)
for b in bas: print(sayfa.get(b),b)
for p in range(1,n+1):
    t=subprocess.run(['pdftotext','-f',str(p),'-l',str(p),pdf,'-'],capture_output=True,text=True).stdout
    print(p,len(t.split()),end=' | ')
