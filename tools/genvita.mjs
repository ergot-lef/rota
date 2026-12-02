// Génère les ressources de Rota : carte de base (SVG -> PNG) + données pays en C.
import { createRequire } from 'module';
import fs from 'fs';
const require = createRequire('./package.json');
const topo = require('topojson-client');
const d3 = require('d3-geo');
const iso = require('i18n-iso-countries');
iso.registerLocale(require('i18n-iso-countries/langs/fr.json'));
const M = './node_modules/';
const OUT = process.argv[2];

const world = JSON.parse(fs.readFileSync(M + 'world-atlas/countries-110m.json', 'utf8'));
const geoms = world.objects.countries.geometries;
const all = topo.feature(world, world.objects.countries).features;
const nb = topo.neighbors(geoms);
const keep = all.map((f, i) => i).filter(i => all[i].id !== '010' && all[i].id !== undefined);
const idx = new Map(keep.map((i, k) => [i, k]));

const proj = d3.geoNaturalEarth1().fitExtent([[10, 50], [950, 506]], { type: 'FeatureCollection', features: keep.map(i => all[i]) });
const path = d3.geoPath(proj).digits(1);

const pops = JSON.parse(fs.readFileSync(M + 'country-json/src/country-by-population.json'));
const nums = JSON.parse(fs.readFileSync(M + 'country-json/src/country-by-iso-numeric.json'));
const conts = JSON.parse(fs.readFileSync(M + 'country-json/src/country-by-continent.json'));
const byNum = {};
for (const n of nums) byNum[String(n.iso).padStart(3, '0')] = n.country;
const popOf = name => (pops.find(p => p.country === name) || {}).population;
const contOf = name => (conts.find(p => p.country === name) || {}).continent;
const REG = { 'Africa': 0, 'Asia': 1, 'Europe': 2, 'North America': 3, 'South America': 4, 'Oceania': 5 };

// Densité d'objets connectés (0..1), à la louche, pour l'IA et la crypto.
const tech = { '840': 1, '392': 1, '410': 1, '158': .9, '826': .9, '276': .9, '250': .85, '528': .9, '752': .9, '578': .9, '208': .9, '124': .9, '036': .85, '156': .8, '380': .75, '724': .75, '056': .85, '756': .9, '040': .85, '372': .85, '376': .85, '784': .85, '643': .6, '076': .55, '484': .5, '356': .45, '710': .45, '682': .7 };
// Hubs aériens : pays -> ville (lon, lat)
const hubs = { '840': [-74, 40.7], '826': [-0.4, 51.5], '250': [2.5, 49], '276': [8.6, 50], '156': [116.6, 40], '392': [139.8, 35.6], '410': [126.4, 37.5], '784': [55.4, 25.3], '076': [-46.5, -23.4], '356': [72.9, 19.1], '036': [151.2, -33.9], '643': [37.4, 55.9], '710': [28.2, -26.1], '566': [3.3, 6.6], '818': [31.4, 30.1], '484': [-99.1, 19.4], '124': [-79.6, 43.7], '792': [28.8, 41.3], '764': [100.7, 13.7], '360': [106.7, -6.1], '724': [-3.6, 40.5], '380': [12.2, 41.8], '528': [4.8, 52.3], '032': [-58.5, -34.8] };

const P = (lon, lat) => proj([lon, lat]).map(v => Math.round(v));
function rnd(seed) { let s = seed; return () => (s = (s * 1664525 + 1013904223) >>> 0) / 4294967296; }

const C = [];
keep.forEach((i, k) => {
  const f = all[i];
  const ename = byNum[f.id];
  const SHORT = { '840': 'États-Unis', '834': 'Tanzanie', '826': 'Royaume-Uni', '643': 'Russie', '180': 'RD Congo', '178': 'Congo', '410': 'Corée du Sud', '408': 'Corée du Nord', '364': 'Iran', '760': 'Syrie', '418': 'Laos', '862': 'Venezuela', '068': 'Bolivie', '498': 'Moldavie', '704': 'Viêt Nam', '807': 'Macédoine du Nord', '260': 'Terres australes' };
  const frname = SHORT[f.id] || iso.getName(iso.numericToAlpha2(f.id) || 'XX', 'fr', {select: 'alias'}) || iso.getName(iso.numericToAlpha2(f.id) || 'XX', 'fr') || f.properties.name;
  const POPX = { '643': 144e6, '398': 18.3e6, '180': 84e6, '104': 54e6, '158': 23.6e6, '434': 6.7e6, '178': 5.2e6, '144': 21.7e6, '499': 0.6e6, '242': 0.9e6, '260': 1e4 };
  let pop = POPX[f.id] || popOf(ename); if (!pop) pop = 2e6;
  const region = REG[contOf(ename)] ?? 1;
  const b = path.bounds(f), area = path.area(f);
  const n = Math.max(3, Math.min(70, Math.round(Math.sqrt(area) / 3.2)));
  const [[lo0, la0], [lo1, la1]] = d3.geoBounds(f);
  const r = rnd(k * 7919 + 13), dots = [];
  let tries = 0;
  while (dots.length < n && tries < 20000) {
    tries++;
    const lon = lo1 < lo0 ? lo0 + r() * (lo1 + 360 - lo0) : lo0 + r() * (lo1 - lo0);
    const lat = la0 + r() * (la1 - la0);
    const L = lon > 180 ? lon - 360 : lon;
    if (d3.geoContains(f, [L, lat])) { const p = P(L, lat); if (p[1] > 46 && p[1] < 508) dots.push(p); }
  }
  if (!dots.length) { const c = path.centroid(f); dots.push([Math.round(c[0]), Math.round(c[1])]); }
  const c = path.centroid(f);
  const neigh = nb[i].filter(j => idx.has(j)).map(j => idx.get(j));
  const hub = hubs[f.id] ? P(...hubs[f.id]) : null;
  C.push({ id: f.id, name: frname, pop: Math.round(pop / 1e5) / 10, region, tech: tech[f.id] ?? 0.25, cx: Math.round(c[0]), cy: Math.round(c[1]), dots, neigh, hub, d: path(f) });
});

// Voisins "maritimes" : pays sans voisin terrestre -> 2 plus proches
C.forEach((c, k) => {
  if (c.neigh.length) return;
  const d = C.map((o, j) => [j, (o.cx - c.cx) ** 2 + (o.cy - c.cy) ** 2]).filter(x => x[0] !== k).sort((a, b) => a[1] - b[1]);
  c.neigh = [d[0][0], d[1][0]];
});

// --- Carte de base SVG
let land = '';
for (const c of C) land += `<path d="${c.d}" fill="#111A2C" stroke="#24406A" stroke-width="0.6"/>`;
const hubList = C.filter(c => c.hub);
let cables = '';
const pairs = [['840', '250'], ['840', '826'], ['250', '356'], ['840', '076'], ['392', '156'], ['036', '360'], ['710', '076'], ['784', '356'], ['484', '840'], ['764', '360']];
for (const [a, b] of pairs) {
  const A = C.find(c => c.id === a).hub, B = C.find(c => c.id === b).hub;
  const mx = (A[0] + B[0]) / 2, my = (A[1] + B[1]) / 2 + 18;
  cables += `<path d="M${A[0]} ${A[1]} Q ${mx} ${my} ${B[0]} ${B[1]}"/>`;
}
const svg = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 960 544" width="960" height="544">
<defs><pattern id="g" width="32" height="32" patternUnits="userSpaceOnUse"><path d="M32 0H0V32" fill="none" stroke="#0E1828" stroke-width="1"/></pattern></defs>
<rect width="960" height="544" fill="#070B14"/><rect width="960" height="544" fill="url(#g)"/>
<g stroke="#1E5A80" stroke-width="1" fill="none" stroke-dasharray="2 4">${cables}</g>
<g stroke-linejoin="round">${land}</g>
<g fill="#FFD27A" opacity="0.8">${hubList.map(c => `<circle cx="${c.hub[0]}" cy="${c.hub[1]}" r="1.8"/>`).join('')}</g>
</svg>`;
fs.writeFileSync(OUT + '/map.svg', svg);

// --- Données C
const esc = s => s.replace(/\\/g, '\\\\').replace(/"/g, '\\"');
let dotsArr = [], h = '';
h += '/* Généré par genvita.mjs — ne pas éditer à la main */\n#pragma once\n#include <stdint.h>\n\n';
h += `#define NB_PAYS ${C.length}\n\n`;
let off = 0, neighArr = [], noff = 0;
const rows = C.map(c => {
  const r = `  {"${esc(c.name)}", ${c.pop.toFixed(1)}f, ${c.region}, ${c.tech.toFixed(2)}f, ${c.cx}, ${c.cy}, ${off}, ${c.dots.length}, ${noff}, ${c.neigh.length}, ${c.hub ? c.hub[0] : -1}, ${c.hub ? c.hub[1] : -1}}`;
  for (const d of c.dots) dotsArr.push(`${d[0]},${d[1]}`);
  off += c.dots.length;
  neighArr.push(...c.neigh); noff += c.neigh.length;
  return r;
});
h += 'typedef struct { const char *nom; float pop_m; int region; float tech; int cx, cy; int dot0, ndots; int nb0, nnb; int hubx, huby; } PaysDef;\n\n';
h += `static const PaysDef PAYS_DEF[NB_PAYS] = {\n${rows.join(',\n')}\n};\n\n`;
h += `static const int16_t PAYS_DOTS[${dotsArr.length * 2}] = {${dotsArr.join(',')}};\n\n`;
h += `static const int16_t PAYS_VOISINS[${neighArr.length}] = {${neighArr.join(',')}};\n`;
fs.writeFileSync(OUT + '/pays_data.h', h);
console.log(C.length, 'pays,', off, 'points,', hubList.length, 'hubs');
console.log(C.filter(c => c.pop === 2).map(c => c.name).join(', '));
