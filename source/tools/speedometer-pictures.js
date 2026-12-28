// Usage: node speedometer-pictures.js FOLDER LANGUAGE (its number), with a throwaway copy of the sources and dist in FOLDER.
// Then compile FOLDER/test.cpp as build.cmd does, run "test.exe m" there and open FOLDER/v.html.
const fs = require('fs'), path = require('path');
const dir = path.resolve(process.argv[2]), f = dir + '/test.cpp';
const L = fs.readFileSync(f, 'utf8').split(/\r?\n/), k = L.findIndex(l => l.includes('// tools/ puts its code'));
if (k < 0 || fs.existsSync(dir + '/build.cmd')) throw 'Give it a copy of the sources, without build.cmd';
const url = 'file:///' + dir.replace(/\\/g, '/') + '/';
const LANG = process.argv[3] || 1; // the number of the language
L.splice(k+1,0,`{ openMenu(false); for(int i=0;i<60;i++){hud(nullptr,&d);Sleep(20);}
 svg.open("hud.svg"); svg << "<svg xmlns='http://www.w3.org/2000/svg' width='2000' height='1500'><rect width='2000' height='1500' fill='#3a4750'/>\\n"; painting=false;
 for(int face=0;face<faceCount+2;face++) for(int craft=0;craft<3;craft++){
  cfg={};looks={};riding=craft;motion={};V(Language)=${LANG};V(CheckForUpdates)=0; V(Font)=face%faceCount;V(FuelIcon)=2;V(FuelStyle)=1;V(FuelLabel)=1;V(Numeric)=1;V(Units)=face%2;V(Info)=1; if(face>=faceCount){V(Language)=0;V(Font)=face==faceCount?0:2;}
  motion.shown=128;motion.bar=.6;motion.climbing.way=face%2?1:-1;motion.climbing.warn=true;
  Sample s;s.id=1;s.speed=40;s.rpm=4800;s.norm=.6;s.fuel=.5;s.altitude=300;strcpy_s(s.label,"Ocean Dr");
  Canvas c{&d,20.+craft*330+(face%2)*1000,10.+face/2*245,1.0,1}; c.z=1; c.paint(s,craft==Aircraft?-1:.6); }
 svg << "</svg>"; svg.close(); puts("SHOT"); fflush(stdout); _exit(0); }`);
fs.writeFileSync(f, L.join('\n'));
fs.writeFileSync(dir + '/v.html', "<body style='margin:0'><img src='" + url + "hud.svg'>");
