// Usage: node menu-pictures.js FOLDER, with a throwaway copy of the sources and dist in FOLDER.
// Then compile FOLDER/test.cpp as build.cmd does, run "test.exe m" there and open FOLDER/v.html.
const fs = require('fs'), path = require('path');
const dir = path.resolve(process.argv[2]), f = dir + '/test.cpp';
const L = fs.readFileSync(f, 'utf8').split(/\r?\n/), k = L.findIndex(l => l.includes('// tools/ puts its code'));
if (k < 0 || fs.existsSync(dir + '/build.cmd')) throw 'Give it a copy of the sources, without build.cmd';
const url = 'file:///' + dir.replace(/\\/g, '/') + '/';
const s=(n,pre)=>pre+`for(int i=0;i<60;i++)hud(nullptr,&d);shoot("${n}.svg",1920,1080);`;
L.splice(k+1,0,'receive(nullptr,{},view("-1"));'+s('en','setTab(General);focusOn("Language");')+s('zh1','V(Language)=1;setTab(General);focusOn("Language");')+s('zh2','setTab(RpmBar);openSection[RpmBar]=-1;focusRow=0;')+s('zh3','setTab(Effects);focusRow=0;')+'V(AirOwn)=1;'+s('zh4','setTab(Other);focusOn("AirOwn");')+'puts("SHOT");fflush(stdout);_exit(0);');
fs.writeFileSync(f, L.join('\n'));
fs.writeFileSync(dir + '/v.html', "<meta charset=utf-8><body style='margin:0;background:#333'>" + ['en', 'zh1', 'zh2', 'zh3', 'zh4'].map((n, i) => `<div style='position:absolute;left:${i * 670}px;top:0;width:660px;height:1080px;overflow:hidden'><img src='${url}${n}.svg' width=1920></div>`).join(''));
