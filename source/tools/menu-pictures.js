// Usage: node menu-pictures.js FOLDER, with a throwaway copy of the sources and dist in FOLDER.
// Then compile FOLDER/test.cpp as build.cmd does, run "test.exe m" there and open FOLDER/v.html:
// a row for each language after English, Chinese as rectangles, so give it a moment.
const fs = require('fs'), path = require('path');
const dir = path.resolve(process.argv[2]), f = dir + '/test.cpp';
const L = fs.readFileSync(f, 'utf8').split(/\r?\n/), k = L.findIndex(l => l.includes('// tools/ puts its code'));
if (k < 0 || fs.existsSync(dir + '/build.cmd')) throw 'Give it a copy of the sources, without build.cmd';
const url = 'file:///' + dir.replace(/\\/g, '/') + '/';
const count = (fs.readFileSync(dir + '/language.hpp', 'utf8').match(/const Tongue tongues\[\] = \{([\s\S]*?)\n\};/)[1].match(/\n    \{/g)).length;
const looks = ['setTab(General);focusOn("Language");', 'setTab(General);focusOn("SpeedCurve");', 'setTab(RpmBar);openSection[RpmBar]=-1;focusRow=0;', 'setTab(Effects);focusRow=0;', 'setTab(Other);focusOn("AirOwn");'];
let code = 'receive(nullptr,{},view("-1"));V(AirOwn)=V(BoatOwn)=1;', page = '';
for (let l = 0; l < count; l++)
  looks.forEach((s, i) => {
    code += `V(Language)=${l};${s}for(int i=0;i<60;i++)hud(nullptr,&d);shoot("${l}-${i}.svg",1920,1080);`;
    page += `<div style='position:absolute;left:${i * 670}px;top:${l * 1090}px;width:660px;height:1080px;overflow:hidden'><img src='${url}${l}-${i}.svg' width=1920></div>`;
  });
L.splice(k + 1, 0, code + 'puts("SHOT");fflush(stdout);_exit(0);');
fs.writeFileSync(f, L.join('\n'));
fs.writeFileSync(dir + '/v.html', "<meta charset=utf-8><body style='margin:0;background:#333'>" + page);
