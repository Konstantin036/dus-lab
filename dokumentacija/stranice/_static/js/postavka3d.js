/* 3D prikaz: LaunchPad ploca (pocetna stranica) i cela C-HIL postavka (Rad sa C-HIL okruzenjem).
   Mere su u milimetrima. Ploca: Gerber fajlovi i spisak polozaja komponenti iz TI paketa
   LAUNCHXL-F28379D R2.0. HIL404 i kartica: mehanicki crtezi iz Typhoon HIL dokumentacije, detalj
   koji crtez ne prikazuje ostaje ravna povrsina.
   three.js se ucitava tek kada scena udje u ekran. Pod prefers-reduced-motion iskljucuje se samo
   automatsko njihanje, dok okretanje i uvecanje ostaju aktivni; bez WebGL-a ostaje staticna slika. */

const STATIC = new URL("../", import.meta.url);
const THREE_URL = new URL("vendor/three/three.module.min.js", STATIC).href;
const TEX_GORE = new URL("3d/launchpad-gore.webp", STATIC).href;
const TEX_DOLE = new URL("3d/launchpad-dole.webp", STATIC).href;

/* ---- LaunchPad: koordinate iz spiska polozaja (mm, ishodiste kao u Gerber fajlovima) ---- */

const LP = { x0: 29.21, y0: 40.259, w: 129.794, h: 58.42, t: 1.6 };
LP.cx = LP.x0 + LP.w / 2;
LP.cy = LP.y0 + LP.h / 2;
const PIN_GORE = 8.31;          // izvod uticnice iznad ploce: 9.91 mm minus debljina ploce

/* pin hedera po broju BoosterPack pina (1..40): J1 1-10, J2 11-20, J3 21-30, J4 31-40 */
function bpPin(n) {
  if (n <= 10) return [60.96 + (n - 1) * 2.54, 46.609];
  if (n <= 20) return [83.82 - (n - 11) * 2.54, 92.329];
  if (n <= 30) return [60.96 + (n - 21) * 2.54, 49.149];
  return [83.82 - (n - 31) * 2.54, 89.789];
}

/* telo: [x, y, sirina po x, duzina po y, visina, boja] */
const TELA = [
  [104.243, 76.378, 16, 16, 1.4, "ic"],          // U14 TMS320F28379D, BGA-337
  [43.18, 83.693, 9, 9, 1.0, "ic"],              // U6 FT2232H, QFN-64
  [49.708, 67.437, 7.5, 10.3, 2.65, "ic"],       // U5 ISO7240C
  [49.53, 56.261, 7.5, 10.3, 2.65, "ic"],        // U7 ISO7231C
  [144.145, 78.867, 4.4, 5.0, 1.2, "ic"],        // U2 TXB0106
  [144.145, 70.104, 3.9, 4.9, 1.75, "ic"],       // U3 SN65HVD234
  [66.294, 77.902, 3, 3, 1.1, "ic"],             // U13 REF5030
  [66.421, 67.056, 3, 3, 1.1, "ic"],             // U11 OPA350
  [66.421, 71.501, 3, 3, 1.1, "ic"],             // U19 OPA350
  [105.41, 52.959, 3, 3, 1.1, "ic"],             // U1 THS4531
  [120.511, 78.36, 4.65, 11.05, 3.5, "metal"],   // Q1 kristal HC-49/US
  [33.274, 74.803, 4.7, 11.4, 3.3, "metal"],     // Q3 kristal HC-49/US SMD
  [34.161, 50.927, 9.2, 7.7, 3.9, "metal"],      // CON1 mini USB B
  [96.385, 93.556, 6, 6, 3.5, "plastika"],       // S3 Reset (B3F-3152)
  [80.138, 63.9, 6.5, 7.6, 3.85, "plastika"],    // S1 Boot (219-3MST)
];

/* LED diode 0805: [x, y, boja] (D9 crvena GPIO34, D10 plava GPIO31, ostale na delu XDS100v2) */
const LED = [
  [55.245, 83.439, 0xd8202a], [55.245, 85.852, 0x2f6fe0], [55.296, 81.077, 0x2fb04a],
  [39.624, 70.993, 0x2fb04a], [31.877, 93.218, 0x2f6fe0], [31.877, 91.44, 0xd8202a],
];

/* muski hederi: [x centra, y centra, broj pinova, redova, smer "x" ili "y", kratkospojnik] */
const HEDERI = [
  [50.8, 46.609, 2, 1, "x", true], [50.851, 96.19, 2, 1, "x", true], [50.898, 92.163, 2, 1, "x", true],
  [119.251, 45.788, 2, 1, "x", true], [119.251, 49.266, 2, 1, "x", true], [151.086, 59.969, 2, 1, "y", false],
  [154.94, 92.329, 3, 1, "x", false], [154.94, 46.609, 3, 1, "x", false], [157.48, 54.229, 3, 1, "y", false],
  [157.48, 82.169, 5, 1, "y", false], [157.48, 66.929, 5, 1, "y", false], [91.114, 48.113, 4, 2, "x", false],
];

/* uticnice 2x10 sa donje strane: centar para (J1/J3, J2/J4, J5/J7, J6/J8) */
const UTICNICE = [[72.39, 47.879], [72.39, 91.059], [135.89, 47.879], [135.89, 91.059]];

/* tacke za oznake na pocetnoj stranici (id iz HTML-a -> polozaj); J4.39 je odmah ispred J2.19,
   pa je njena tacka na sredini izvoda, a ne na vrhu (visina je deo izvoda iznad ploce) */
const LP_TACKE = {
  adcin14: { pin: 23 }, adcinc3: { pin: 24 }, gpio159: { pin: 32 },
  gpio1: { pin: 39, visina: 0.6 }, gpio61: { pin: 19 }, led: { xy: [55.245, 84.65], z: 0.9 },
};

function lpPos(T, x, y, z) {
  return new T.Vector3(x - LP.cx, z, -(y - LP.cy));
}

function materijali(T) {
  const m = (c, r, mt) => new T.MeshStandardMaterial({ color: c, roughness: r, metalness: mt });
  return {
    ic: m(0x1d1f22, 0.55, 0), metal: m(0xb9bcc0, 0.35, 0.8), plastika: m(0x18191b, 0.6, 0),
    zlato: m(0xd6b25a, 0.3, 0.9), ivica: m(0x7c1418, 0.7, 0), dugme: m(0xe8e6e0, 0.5, 0),
  };
}

function kutija(T, mat, w, h, d) {
  return new T.Mesh(new T.BoxGeometry(w, h, d), mat);
}

/* LaunchPad: ploca sa teksturama i jednostavna tela; ishodiste u centru ploce, y = 0 donja strana */
function launchpad(T, renderer, M) {
  const g = new T.Group();
  const tex = (t, flip) => {
    t.colorSpace = T.SRGBColorSpace;
    t.anisotropy = renderer.capabilities.getMaxAnisotropy();
    if (flip) {
      t.repeat.set(-1, -1);
      t.offset.set(1, 1);
    }
    return t;
  };
  const gore = new T.MeshStandardMaterial({ map: tex(M.texGore), roughness: 0.55, metalness: 0.05 });
  const dole = new T.MeshStandardMaterial({ map: tex(M.texDole.clone(), true), roughness: 0.6 });
  const ploca = new T.Mesh(new T.BoxGeometry(LP.w, LP.t, LP.h),
    [M.ivica, M.ivica, gore, dole, M.ivica, M.ivica]);
  ploca.position.y = LP.t / 2;
  ploca.castShadow = ploca.receiveShadow = true;
  g.add(ploca);

  for (const [x, y, w, d, h, boja] of TELA) {
    const k = kutija(T, M[boja], w, h, d);
    k.position.copy(lpPos(T, x, y, LP.t + h / 2));
    k.castShadow = true;
    g.add(k);
  }
  /* dugme tastera Reset i tri klizaca prekidaca Boot */
  const taster = new T.Mesh(new T.CylinderGeometry(1.75, 1.75, 1.5, 20), M.plastika);
  taster.position.copy(lpPos(T, 96.385, 93.556, LP.t + 4.25));
  g.add(taster);
  for (let i = -1; i <= 1; i++) {
    const k = kutija(T, M.dugme, 1.4, 0.4, 1.0);
    k.position.copy(lpPos(T, 80.138 + 0.8, 63.9 + i * 2.54, LP.t + 3.95));
    g.add(k);
  }
  for (const [x, y, c] of LED) {
    const mat = new T.MeshStandardMaterial({ color: c, roughness: 0.3, emissive: c, emissiveIntensity: 0.25 });
    const k = kutija(T, mat, 2.0, 0.8, 1.25);
    k.position.copy(lpPos(T, x, y, LP.t + 0.4));
    g.add(k);
  }

  /* pinovi: jedan InstancedMesh za sve izvode */
  const pinovi = [];
  for (const [ux, uy] of UTICNICE) {
    const u = kutija(T, M.plastika, 25.4, 8.51, 5.08);
    u.position.copy(lpPos(T, ux, uy, -8.51 / 2));
    u.castShadow = true;
    g.add(u);
    for (let i = 0; i < 10; i++) {
      for (const dy of [-1.27, 1.27]) pinovi.push([ux - 11.43 + i * 2.54, uy + dy, LP.t, PIN_GORE]);
    }
  }
  for (const [x, y, n, redova, smer, kratkospojnik] of HEDERI) {
    const duz = n * 2.54, sir = redova * 2.54;
    const b = smer === "x" ? kutija(T, M.plastika, duz, 2.5, sir) : kutija(T, M.plastika, sir, 2.5, duz);
    b.position.copy(lpPos(T, x, y, LP.t + 1.25));
    b.castShadow = true;
    g.add(b);
    for (let i = 0; i < n; i++) {
      for (let r = 0; r < redova; r++) {
        const a = (i - (n - 1) / 2) * 2.54, c = (r - (redova - 1) / 2) * 2.54;
        pinovi.push(smer === "x" ? [x + a, y + c, LP.t + 2.5, 6.0] : [x + c, y + a, LP.t + 2.5, 6.0]);
      }
    }
    if (kratkospojnik) {
      const s = smer === "x" ? kutija(T, M.plastika, 5.0, 6.0, 2.5) : kutija(T, M.plastika, 2.5, 6.0, 5.0);
      s.position.copy(lpPos(T, x, y, LP.t + 2.5 + 3.0));
      g.add(s);
    }
  }
  const pin = new T.InstancedMesh(new T.BoxGeometry(0.64, 1, 0.64), M.zlato, pinovi.length);
  const mtx = new T.Matrix4();
  pinovi.forEach(([x, y, z, h], i) => {
    mtx.compose(lpPos(T, x, y, z + h / 2), new T.Quaternion(), new T.Vector3(1, h, 1));
    pin.setMatrixAt(i, mtx);
  });
  g.add(pin);

  const tacke = {};
  for (const [id, t] of Object.entries(LP_TACKE)) {
    tacke[id] = t.pin ? (([x, y]) => lpPos(T, x, y, LP.t + PIN_GORE * (t.visina || 1)))(bpPin(t.pin))
      : lpPos(T, t.xy[0], t.xy[1], LP.t + t.z);
  }
  return { g, tacke };
}

/* ---- HIL404 (crtez "HIL404 dimensions [mm]") ---- */
/* ishodiste: sredina prednje strane na podu, x udesno, z ka posmatracu, kuciste iza z = 0 */
const HIL = { w: 292, d: 196, din: [[36.8, 125.9], [166.2, 255.2]], dinY: [20.9, 32.5] };

function hil404(T, M) {
  const g = new T.Group();
  const x = (v) => v - HIL.w / 2;
  const telo = kutija(T, M.kuciste, 246.8, 52.2, HIL.d);
  telo.position.set(0, 8.3 + 26.1, -HIL.d / 2);
  telo.castShadow = telo.receiveShadow = true;
  g.add(telo);
  for (const [a, b] of [[0, 22.6], [269.4, 292]]) {
    const k = kutija(T, M.kapa, b - a, 52.9, HIL.d);
    k.position.set(x((a + b) / 2), 10.7 + 26.45, -HIL.d / 2);
    k.castShadow = true;
    g.add(k);
  }
  for (const [a, b] of [[20.2, 60.5], [231.5, 271.8]]) {
    const n = kutija(T, M.plastika, b - a, 8.3, HIL.d - 30);
    n.position.set(x((a + b) / 2), 4.15, -HIL.d / 2);
    g.add(n);
  }
  /* dva DIN41612 konektora na prednjoj strani (levo Analog I/O, desno Digital I/O) */
  const din = [];
  for (const [a, b] of HIL.din) {
    const k = kutija(T, M.plastika, b - a, HIL.dinY[1] - HIL.dinY[0], 4);
    k.position.set(x((a + b) / 2), (HIL.dinY[0] + HIL.dinY[1]) / 2, 1);
    g.add(k);
    din.push(x((a + b) / 2));
  }
  /* kruzni element sa crteza, bez pretpostavke o nameni */
  const krug = new T.Mesh(new T.RingGeometry(2.6, 3.5, 32), M.plastika);
  krug.position.set(x(251.6), 48, 0.05);
  g.add(krug);
  return { g, din };
}

/* ---- HIL TI LaunchPad Interface (crtez "dimensions [mm]") ---- */
/* ishodiste: levi gornji ugao glavnog dela (ivica ka HIL-u), x udesno, z ka posmatracu */
const KARTICA = { w: 263, d: 121, jezik: 32, konektor: 6.5, jezici: [[19, 113.8], [149.9, 245.6]] };

function kartica(T, M) {
  const g = new T.Group();
  const s = new T.Shape();
  const [[l1, d1], [l2, d2]] = KARTICA.jezici;
  /* obris u ravni x-z: glavni deo i dva jezika ka konektorima (z < 0) */
  s.moveTo(0, 0);
  s.lineTo(l1, 0); s.lineTo(l1, -KARTICA.jezik); s.lineTo(d1, -KARTICA.jezik); s.lineTo(d1, 0);
  s.lineTo(l2, 0); s.lineTo(l2, -KARTICA.jezik); s.lineTo(d2, -KARTICA.jezik); s.lineTo(d2, 0);
  s.lineTo(KARTICA.w, 0); s.lineTo(KARTICA.w, KARTICA.d); s.lineTo(0, KARTICA.d); s.lineTo(0, 0);
  const geo = new T.ExtrudeGeometry(s, { depth: 1.6, bevelEnabled: false });
  geo.rotateX(Math.PI / 2);        // oblik u x-z, debljina na dole
  const ploca = new T.Mesh(geo, M.kartica);
  ploca.position.y = 0;
  ploca.receiveShadow = ploca.castShadow = true;
  g.add(ploca);
  /* DIN41612 uticnice na jezicima */
  for (const [a, b] of KARTICA.jezici) {
    const k = kutija(T, M.plastika, (b - a) - 8, 11.6, KARTICA.konektor + 4);
    k.position.set((a + b) / 2, 5.8, -KARTICA.jezik - KARTICA.konektor / 2 + 2);
    k.castShadow = true;
    g.add(k);
  }
  /* 10 BNC konektora (raspored sa crteza) */
  const bnc = [[45, 200], [112, 200], [45, 265], [112, 265], [178, 265],
    [45, 330], [112, 330], [178, 330], [45, 398], [112, 398]];
  for (const [px, py] of bnc) {
    const bx = (px - 18) * 0.3795, bz = (py - 140) * 0.3795;
    const baza = kutija(T, M.metal, 11.4, 4, 11.4);
    baza.position.set(bx, 2, bz);
    const valjak = new T.Mesh(new T.CylinderGeometry(4.8, 4.8, 11, 24), M.metal);
    valjak.position.set(bx, 4 + 5.5, bz);
    baza.castShadow = valjak.castShadow = true;
    g.add(baza, valjak);
  }
  return g;
}

/* ---- racunar (prenosni, jednostavna tela bez oznaka) ---- */
function racunar(T, M) {
  const g = new T.Group();
  const baza = kutija(T, M.racunar, 310, 16, 215);
  baza.position.y = 8;
  const ekran = new T.Group();
  const poklopac = kutija(T, M.racunar, 310, 205, 6);
  poklopac.position.set(0, 102.5, -3);
  const panel = kutija(T, M.ekran, 290, 180, 1);
  panel.position.set(0, 104, 0.2);
  ekran.add(poklopac, panel);
  ekran.position.set(0, 16, -107);
  ekran.rotation.x = -0.28;
  baza.castShadow = poklopac.castShadow = true;
  g.add(baza, ekran);
  return g;
}

/* ---- scena ---- */

function svetla(T, scena, velicina) {
  scena.add(new T.HemisphereLight(0xffffff, 0x8a8f96, 1.6));
  const sunce = new T.DirectionalLight(0xffffff, 2.0);
  sunce.position.set(-0.4 * velicina, velicina, 0.6 * velicina);
  sunce.castShadow = true;
  sunce.shadow.mapSize.set(1024, 1024);
  const c = sunce.shadow.camera;
  c.left = c.bottom = -velicina * 0.7;
  c.right = c.top = velicina * 0.7;
  c.far = velicina * 3;
  sunce.shadow.radius = 4;
  scena.add(sunce);
  const pod = new T.Mesh(new T.PlaneGeometry(velicina * 4, velicina * 4),
    new T.ShadowMaterial({ opacity: 0.18 }));
  pod.rotation.x = -Math.PI / 2;
  pod.receiveShadow = true;
  scena.add(pod);
  return pod;
}

function scenaLaunchpad(T, renderer, M) {
  const scena = new T.Scene();
  const lp = launchpad(T, renderer, M);
  lp.g.position.y = 12;
  scena.add(lp.g);
  const pod = svetla(T, scena, 160);
  pod.position.y = 12 - 8.6;
  const tacke = {};
  for (const [id, v] of Object.entries(lp.tacke)) tacke[id] = v.clone().add(lp.g.position);
  return { scena, tacke, cilj: new T.Vector3(0, 14, -6), daljina: 205, nagib: 0.8, zumMax: 4, putanje: [] };
}

function scenaPostavka(T, renderer, M) {
  const scena = new T.Scene();
  const hil = hil404(T, M);
  scena.add(hil.g);

  /* kartica: jezici ulaze u konektore, gornja strana u visini donje ivice konektora (21 mm) */
  const k = kartica(T, M);
  const [[a1, b1], [a2, b2]] = KARTICA.jezici;
  const kx = -((a1 + b1) / 2 + (a2 + b2) / 2) / 2;      // sredina izmedju jezika naspram sredine HIL-a
  const kz = KARTICA.jezik + KARTICA.konektor;
  k.position.set(kx, HIL.dinY[0], kz);
  scena.add(k);

  /* LaunchPad na hederima kartice, USB konektor desno kao na slikama kartice; centar grupe hedera
     je na (186.7, 71.4) mm od ugla kartice */
  const lp = launchpad(T, renderer, M);
  const hx = (60.96 + 147.32) / 2, hy = (46.609 + 92.329) / 2;
  lp.g.rotation.y = Math.PI;
  lp.g.position.set(kx + 186.7 + (hx - LP.cx), HIL.dinY[0] + 2.5 + 8.51, kz + 71.4 - (hy - LP.cy));
  scena.add(lp.g);
  lp.g.updateMatrixWorld();
  const naLP = (x, y, z) => lp.g.localToWorld(lpPos(T, x, y, z));
  for (const [ux, uy] of UTICNICE) {
    const h = kutija(T, M.plastika, 25.4, 2.5, 5.08);
    h.position.copy(naLP(ux, uy, 0)).setY(HIL.dinY[0] + 1.25);
    scena.add(h);
  }

  /* racunar: jednostavno telo desno od postavke, umanjeno da ne zaklanja postavku */
  const pc = racunar(T, M);
  pc.scale.setScalar(0.55);
  pc.position.set(270, 0, 40);
  pc.rotation.y = -0.5;
  scena.add(pc);
  pc.updateMatrixWorld();

  /* USB kabl od CON1 do leve strane racunara */
  const usb = naLP(LP.x0, 50.927, LP.t + 1.95);
  const port = pc.localToWorld(new T.Vector3(-158, 8, 40));
  const utikac = kutija(T, M.plastika, 16, 4.5, 8);
  utikac.position.copy(usb).add(new T.Vector3(8, 0, 0));
  scena.add(utikac);
  /* glatka kriva: izlazi iz utikaca u pravcu x, ulazi u racunar upravno na njegovu levu stranu */
  const izPorta = new T.Vector3(-1, 0, 0).applyAxisAngle(new T.Vector3(0, 1, 0), pc.rotation.y);
  const pocetak = usb.clone().add(new T.Vector3(16, 0, 0));
  const kabl = new T.CubicBezierCurve3(pocetak, pocetak.clone().add(new T.Vector3(40, -6, 0)),
    port.clone().addScaledVector(izPorta, 60), port);
  const kablMesh = new T.Mesh(new T.TubeGeometry(kabl, 64, 2, 8), M.kabl);
  kablMesh.castShadow = true;
  scena.add(kablMesh);

  /* kabl od racunara do zadnje strane HIL404 uredjaja */
  const portHil = pc.localToWorld(new T.Vector3(-158, 8, -45));
  const hilPozadi = new T.Vector3(95, 26, -HIL.d);
  const utikacHil = kutija(T, M.plastika, 8, 6, 14);
  utikacHil.position.copy(hilPozadi).add(new T.Vector3(0, 0, -7));
  scena.add(utikacHil);
  const kablHil = new T.CatmullRomCurve3([
    portHil,
    portHil.clone().addScaledVector(izPorta, 26).setY(3),
    new T.Vector3(176, 3, -125),
    new T.Vector3(156, 10, -222),
    hilPozadi.clone().add(new T.Vector3(0, 0, -14)),
  ]);
  const kablHilMesh = new T.Mesh(new T.TubeGeometry(kablHil, 64, 2.2, 8), M.kabl);
  kablHilMesh.castShadow = true;
  scena.add(kablHilMesh);

  svetla(T, scena, 520);

  /* putanje signala: luk od pina na LaunchPad-u do konektora HIL-a (levo Analog I/O, desno
     Digital I/O), svetli oreol ispod linije i strelica u smeru signala na delu luka blizu
     odredista, iznad pinova i konektora */
  const p = (n) => (([x, y]) => naLP(x, y, LP.t + PIN_GORE))(bpPin(n));
  const din = (i, dx) => new T.Vector3(hil.din[i] + dx, (HIL.dinY[0] + HIL.dinY[1]) / 2, 3.5);
  const putanje = [
    { id: "ad", pin: p(23), kon: din(0, 24), h: 60, kaPinu: true, t: 0.85 },
    { pin: p(24), kon: din(0, 30), h: 60, kaPinu: true },
    { id: "da", pin: p(32), kon: din(0, -10), h: 130, kaPinu: false, t: 0.55 },
    { id: "radi", pin: p(39), kon: din(1, 10), h: 30, kaPinu: false, t: 0.35 },
    { id: "spreman", pin: p(19), kon: din(1, 18), h: 170, kaPinu: true, t: 0.6 },
  ];
  const oreol = new T.MeshBasicMaterial({ color: M.boje.oreol, side: T.BackSide });
  const gore = new T.Vector3(0, 1, 0);
  const tacke = {};
  for (const pt of putanje) {
    const boja = pt.kaPinu ? M.boje.kaMcu : M.boje.kaHil;
    const mat = new T.MeshBasicMaterial({ color: boja });
    pt.kriva = new T.CubicBezierCurve3(pt.pin, pt.pin.clone().add(new T.Vector3(0, pt.h * 1.4, 0)),
      pt.kon.clone().add(new T.Vector3(0, pt.h, 50)), pt.kon);
    scena.add(new T.Mesh(new T.TubeGeometry(pt.kriva, 64, 2.8, 8), oreol));
    scena.add(new T.Mesh(new T.TubeGeometry(pt.kriva, 64, 1.9, 8), mat));
    const ts = pt.kaPinu ? 0.2 : 0.8;
    const smer = pt.kriva.getTangent(ts).multiplyScalar(pt.kaPinu ? -1 : 1);
    const strelica = new T.Mesh(new T.ConeGeometry(4.2, 12, 16), mat);
    strelica.quaternion.setFromUnitVectors(gore, smer);
    strelica.position.copy(pt.kriva.getPoint(ts));
    scena.add(strelica);
    pt.strelica = strelica.position;
    pt.uzorak = pt.kriva.getPoints(48);
    pt.tacke = [0, 1, 2].map(() => {
      const s = new T.Mesh(new T.SphereGeometry(2.2, 12, 8), mat);
      scena.add(s);
      return s;
    });
    pt.tacke.forEach((m, i) => m.position.copy(pt.kriva.getPoint(pt.kaPinu ? 1 - i / 3 : i / 3)));
    if (pt.id) tacke[pt.id] = pt.kriva.getPoint(pt.t);
  }
  tacke.racunar = pc.localToWorld(new T.Vector3(90, 0, 150));
  tacke.launchpad = naLP(LP.cx, LP.y0 + LP.h, LP.t).add(new T.Vector3(10, 0, 55));
  tacke.kartica = new T.Vector3(kx + 15, HIL.dinY[0], kz + 118);
  tacke.hil = new T.Vector3(-120, 90, -185);
  /* cilj je sredina postavke sa racunarom, okret ogranicava prevlacenje levo-desno [rad] */
  return { scena, tacke, cilj: new T.Vector3(115, 0, -5), daljina: 930, nagib: 0.78, zumMax: 5, putanje,
    kabl: kabl.getPoints(32).concat(kablHil.getPoints(32)) };
}

/* ---- pokretanje ---- */

/* probni kontekst se odmah oslobadja, da na ekranu ostane samo kontekst scene */
function imaWebGL() {
  try {
    if (!window.WebGL2RenderingContext) return false;
    const gl = document.createElement("canvas").getContext("webgl2");
    if (!gl) return false;
    const ext = gl.getExtension("WEBGL_lose_context");
    if (ext) ext.loseContext();
    return true;
  } catch (e) {
    return false;
  }
}

/* boja iz CSS promenljive teme (npr. --dus3d-ka-mcu), kao rgb() niz koji three.js cita */
function bojaTeme(fig, ime) {
  const el = document.createElement("span");
  el.style.color = `var(${ime})`;
  fig.appendChild(el);
  const c = getComputedStyle(el).color;
  el.remove();
  return c;
}

async function pokreni(fig, mirno) {
  const T = await import(THREE_URL);
  const loader = new T.TextureLoader();
  const [texGore, texDole] = await Promise.all([loader.loadAsync(TEX_GORE), loader.loadAsync(TEX_DOLE)]);
  const prozor = fig.querySelector(".dus3d-prozor");
  const renderer = new T.WebGLRenderer({ antialias: true, alpha: true, });
  renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2));
  renderer.shadowMap.enabled = true;
  renderer.shadowMap.type = T.PCFSoftShadowMap;
  const platno = renderer.domElement;
  platno.className = "dus3d-platno";
  platno.setAttribute("aria-hidden", "true");

  const M = Object.assign(materijali(T), {
    texGore, texDole,
    kuciste: new T.MeshStandardMaterial({ color: 0xc4c7cb, roughness: 0.45, metalness: 0.6 }),
    kapa: new T.MeshStandardMaterial({ color: 0x8d9197, roughness: 0.5, metalness: 0.4 }),
    kartica: new T.MeshStandardMaterial({ color: 0x5d6873, roughness: 0.7 }),
    racunar: new T.MeshStandardMaterial({ color: 0x9aa0a6, roughness: 0.5, metalness: 0.5 }),
    ekran: new T.MeshStandardMaterial({ color: 0x1b2430, roughness: 0.3 }),
    kabl: new T.MeshStandardMaterial({ color: 0x2b2d30, roughness: 0.7 }),
    boje: {
      kaMcu: new T.Color(bojaTeme(fig, "--dus3d-ka-mcu")),
      kaHil: new T.Color(bojaTeme(fig, "--dus3d-ka-hil")),
      oreol: new T.Color(bojaTeme(fig, "--dus3d-oreol")),
    },
  });
  const s = fig.dataset.scena === "postavka" ? scenaPostavka(T, renderer, M) : scenaLaunchpad(T, renderer, M);
  const kamera = new T.PerspectiveCamera(30, 16 / 9, 2, s.daljina * 6);

  const oznake = Array.from(fig.querySelectorAll(".dus3d-oznaka"));
  const v = new T.Vector3();
  const cilj = s.cilj.clone();
  let osnova = 0, faza = 0, nagib = s.nagib, zum = 1, vuce = null;
  const AMPL = 0.38;                        // otklon spore rotacije [rad]
  const NAGIB_MIN = fig.dataset.scena === "postavka" ? 0.2 : -0.6;

  function postaviKameru() {
    /* spora rotacija samo u celom prikazu i kad sistem ne trazi smanjenje animacija */
    const ugao = osnova + (mirno || zum > 1.001 ? 0 : AMPL * Math.sin(faza));
    const d = s.daljina / zum;
    kamera.position.set(
      cilj.x + d * Math.cos(nagib) * Math.sin(ugao),
      cilj.y + d * Math.sin(nagib),
      cilj.z + d * Math.cos(nagib) * Math.cos(ugao));
    kamera.lookAt(cilj);
  }

  /* uvecanje oko tacke p (tacka ostaje na istom mestu ekrana); cilj se pri umanjenju vraca ka
     sredini scene, pa je u celom prikazu uvek isti kadar */
  function uvecaj(novi, p) {
    novi = Math.min(s.zumMax, Math.max(1, novi));
    const k = zum / novi;
    if (p) cilj.sub(p).multiplyScalar(k).add(p);
    zum = novi;
    const pomeraj = cilj.clone().sub(s.cilj);
    const max = s.daljina * 0.4 * (1 - 1 / zum);
    if (pomeraj.length() > max) cilj.copy(s.cilj).add(pomeraj.setLength(max));
    crtaj();
  }

  /* tacka scene ispod pokazivaca (presek zraka sa telima, inace sa ravni cilja) */
  const zrak = new T.Raycaster();
  function tackaIspod(e) {
    const r = platno.getBoundingClientRect();
    zrak.setFromCamera(new T.Vector2((e.clientX - r.left) / r.width * 2 - 1,
      -(e.clientY - r.top) / r.height * 2 + 1), kamera);
    const pogodak = zrak.intersectObjects(s.scena.children, true).find((x) => x.object.isMesh && !x.object.material.isShadowMaterial);
    if (pogodak) return pogodak.point;
    const p = new T.Vector3();
    return zrak.ray.intersectPlane(new T.Plane(new T.Vector3(0, 1, 0), -cilj.y), p) ? p : null;
  }

  /* mere teksta oznaka citaju se jednom (ponovo posle promene velicine ili ucitanih fontova) */
  const mere = new Map();
  const ponistiMere = () => { mere.clear(); if (mirno) crtaj(); };
  window.addEventListener("resize", ponistiMere);
  if (document.fonts) document.fonts.ready.then(ponistiMere);
  function mera(el) {
    if (!mere.has(el)) {
      const t = el.querySelector(".dus3d-tekst");
      if (!t.offsetWidth) return null;
      mere.set(el, { w: t.offsetWidth, h: t.offsetHeight,
        pomak: parseFloat(getComputedStyle(el).getPropertyValue("--pomak")) || 0 });
    }
    return mere.get(el);
  }

  function naEkran(p, w, h) {
    v.copy(p).project(kamera);
    return [(v.x + 1) * w / 2, (1 - v.y) * h / 2];
  }

  /* oznake pinova i signala: tekst moze stajati iznad ili ispod tacke, levo, desno ili na sredini
     linije, na cetiri duzine linije. Bira se polozaj koji ne pokriva linije signala, strelice,
     kabl, dugmad ni druge oznake. Polozaj iz HTML-a (isti kao na staticnoj slici) ostaje dok ga
     nesto ne pokrije, a novi se uzima samo ako je jasno bolji, da oznaka ne skace pri okretanju.
     Oznaka za koju nema slobodnog mesta, ili ciji pin je preblizu vec prikazanom pinu, privremeno
     se skriva i vraca se pri uvecanju ili okretanju. */
  const VARIJANTE = [];
  for (const duz of [34, 22, 50, 70]) {
    for (const vh of ["gr", "gl", "gc", "dr", "dl", "dc"]) VARIJANTE.push([vh[0], vh[1], duz]);
  }
  const preklop = (a, b, m) => a[0] < b[2] + m && b[0] < a[2] + m && a[1] < b[3] + m && b[1] < a[3] + m;
  const unutra = (r, [x, y], m) => x > r[0] - m && x < r[2] + m && y > r[1] - m && y < r[3] + m;
  const IVICA = 3;

  function rasporedi(polozaj, w, h) {
    const izvan = (r) => r[0] < IVICA || r[1] < IVICA || r[2] > w - IVICA || r[3] > h - IVICA;
    const linije = [], strelice = [];
    for (const pt of s.putanje) {
      for (const p of pt.uzorak) linije.push(naEkran(p, w, h));
      strelice.push(naEkran(pt.strelica, w, h));
    }
    for (const p of s.kabl || []) linije.push(naEkran(p, w, h));
    const zauzeto = [];
    const pr = prozor.getBoundingClientRect(), kr = komande.getBoundingClientRect();
    zauzeto.push({ r: [kr.left - pr.left, kr.top - pr.top, kr.right - pr.left, kr.bottom - pr.top] });
    const pinovi = oznake.filter((el) => el.tagName === "A" && polozaj.has(el));
    const tacke = [];
    for (const el of pinovi) {
      const [ax, ay] = polozaj.get(el), m = mera(el);
      if (!m || ax < 0 || ax > w || ay < 0 || ay > h
          || tacke.some(([x, y]) => Math.hypot(x - ax, y - ay) < 6)) {
        el.hidden = true;
        continue;
      }
      tacke.push([ax, ay]);
      zauzeto.push({ el, r: [ax - 6, ay - 6, ax + 6, ay + 6] });
    }
    /* nazivi uredjaja: fiksni, skrivaju se samo ako izlaze iz okvira ili pokrivaju raniji naziv ili tacku */
    for (const el of oznake) {
      const p = polozaj.get(el), m = mera(el);
      if (!p || el.tagName !== "SPAN") continue;
      if (!m) { el.hidden = true; continue; }
      const r = [p[0] - m.w / 2, p[1] - m.h / 2, p[0] + m.w / 2, p[1] + m.h / 2];
      el.hidden = izvan(r) || zauzeto.some((z) => preklop(r, z.r, 4));
      if (!el.hidden) zauzeto.push({ el, r });
    }
    for (const el of pinovi) {
      if (el.hidden) continue;
      const [ax, ay] = polozaj.get(el), m = mera(el);
      const prsten = el.dataset.oblik === "prsten" ? 11 : 5;
      const ocena = ([vv, hh, duz]) => {
        const y1 = vv === "g" ? ay - duz - m.h : ay + duz;
        const x1 = hh === "r" ? ax + m.pomak : hh === "l" ? ax - m.pomak - m.w : ax - m.w / 2;
        const r = [x1, y1, x1 + m.w, y1 + m.h];
        const stem = vv === "g" ? [ax - 1, ay - duz, ax + 1, ay - prsten] : [ax - 1, ay + prsten, ax + 1, ay + duz];
        let o = izvan(r) ? 1000 : 0;
        for (const t of linije) o += unutra(r, t, 4) ? 10 : unutra(stem, t, 1) ? 1 : 0;
        for (const t of strelice) if (unutra(r, t, 9)) o += 200;
        for (const z of zauzeto) {
          if (z.el === el) continue;
          if (preklop(r, z.r, 4)) o += 500;
          if (preklop(stem, z.r, 2)) o += 500;
        }
        return { o, r, stem };
      };
      const sada = [el.dataset.v, el.dataset.h, parseFloat(el.style.getPropertyValue("--duz")) || 34];
      let izbor = sada, najbolje = ocena(sada);
      const prag = najbolje.o - 15;
      VARIJANTE.forEach((k, i) => {
        const n = ocena(k);
        n.o += i * 0.1;
        if (n.o < prag && n.o < najbolje.o) { izbor = k; najbolje = n; }
      });
      if (najbolje.o >= 500) {
        el.hidden = true;
        continue;
      }
      if (izbor !== sada) {
        el.dataset.v = izbor[0];
        el.dataset.h = izbor[1];
        el.style.setProperty("--duz", izbor[2] + "px");
      }
      zauzeto.push({ el, r: najbolje.r }, { el, r: najbolje.stem });
    }
  }

  function crtaj() {
    const w = prozor.clientWidth, h = prozor.clientHeight;
    if (platno.width !== Math.floor(w * renderer.getPixelRatio())) renderer.setSize(w, h, false);
    kamera.aspect = w / h;
    kamera.updateProjectionMatrix();
    postaviKameru();
    renderer.render(s.scena, kamera);
    const polozaj = new Map();
    for (const el of oznake) {
      const t = s.tacke[el.dataset.id];
      if (!t) continue;
      v.copy(t).project(kamera);
      el.style.setProperty("--x", ((v.x + 1) * 50).toFixed(2) + "%");
      el.style.setProperty("--y", ((1 - v.y) * 50).toFixed(2) + "%");
      el.hidden = v.z > 1 || (fig.dataset.scena !== "postavka" && kamera.position.y < 12);
      if (!el.hidden) polozaj.set(el, [(v.x + 1) * w / 2, (1 - v.y) * h / 2]);
    }
    rasporedi(polozaj, w, h);
  }

  /* dugmad: uvecanje, umanjenje i pocetni prikaz; uputstvo kad se tockic okrene pre klika */
  const komande = document.createElement("div");
  komande.className = "dus3d-komande";
  const dugme = (znak, opis, radnja) => {
    const b = document.createElement("button");
    b.type = "button";
    b.textContent = znak;
    b.title = opis;
    b.setAttribute("aria-label", opis);
    b.addEventListener("click", radnja);
    komande.appendChild(b);
  };
  dugme("+", "Uvećaj", () => uvecaj(zum * 1.5));
  dugme("−", "Umanji", () => uvecaj(zum / 1.5));
  dugme("↺", "Početni prikaz", () => {
    osnova = 0;
    nagib = s.nagib;
    cilj.copy(s.cilj);
    uvecaj(1);
  });
  const uputstvo = document.createElement("div");
  uputstvo.className = "dus3d-uputstvo";
  uputstvo.hidden = true;
  uputstvo.textContent = "Za uvećanje točkićem miša potrebno je prvo kliknuti na scenu.";

  prozor.insertBefore(platno, prozor.firstChild);
  prozor.append(komande, uputstvo);
  fig.classList.add("dus3d-zivo");

  /* prevlacenje jednim prstom ili misem okrece (levo-desno) i menja nagib (gore-dole), dva prsta
     uvecavaju; tockic uvecava tek posle klika na scenu ili uz Ctrl, da se stranica i dalje
     normalno pomera tockicem */
  const prsti = new Map();
  let aktivno = false, razmak = 0, sakrij = 0;
  platno.addEventListener("pointerdown", (e) => {
    aktivno = true;
    prsti.set(e.pointerId, [e.clientX, e.clientY]);
    platno.setPointerCapture(e.pointerId);
    vuce = prsti.size === 1 ? [e.clientX, e.clientY] : null;
    if (prsti.size === 2) {
      const [a, b] = [...prsti.values()];
      razmak = Math.hypot(a[0] - b[0], a[1] - b[1]);
    }
  });
  platno.addEventListener("pointermove", (e) => {
    if (!prsti.has(e.pointerId)) return;
    prsti.set(e.pointerId, [e.clientX, e.clientY]);
    if (prsti.size === 2) {
      const [a, b] = [...prsti.values()];
      const novi = Math.hypot(a[0] - b[0], a[1] - b[1]);
      if (razmak > 0) uvecaj(zum * novi / razmak);
      razmak = novi;
      return;
    }
    if (!vuce) return;
    osnova -= (e.clientX - vuce[0]) * 0.008;
    nagib = Math.min(1.35, Math.max(NAGIB_MIN, nagib + (e.clientY - vuce[1]) * 0.006));
    vuce = [e.clientX, e.clientY];
    crtaj();
  });
  const pusti = (e) => {
    prsti.delete(e.pointerId);
    vuce = null;
    razmak = 0;
  };
  platno.addEventListener("pointerup", pusti);
  platno.addEventListener("pointercancel", pusti);
  fig.addEventListener("pointerleave", () => { aktivno = false; });
  platno.addEventListener("wheel", (e) => {
    if (!aktivno && !e.ctrlKey) {
      uputstvo.hidden = false;
      clearTimeout(sakrij);
      sakrij = setTimeout(() => { uputstvo.hidden = true; }, 1500);
      return;
    }
    e.preventDefault();
    uputstvo.hidden = true;
    uvecaj(zum * Math.exp(-e.deltaY * (e.deltaMode ? 0.05 : 0.0015)), tackaIspod(e));
  }, { passive: false });

  if (mirno) {
    crtaj();
  } else {
    let vidljivo = true, pre = performance.now();
    function korak(sad) {
      if (!vidljivo || document.hidden) {
        pre = sad;
        return;
      }
      const dt = Math.min(0.1, (sad - pre) / 1000);
      pre = sad;
      if (!vuce) faza += dt * 0.26;
      for (const pt of s.putanje) {
        pt.tacke.forEach((m, i) => {
          const u = ((sad / 2600) + i / 3) % 1;
          m.position.copy(pt.kriva.getPoint(pt.kaPinu ? 1 - u : u));
        });
      }
      crtaj();
    }
    renderer.setAnimationLoop(korak);
    new IntersectionObserver((e) => { vidljivo = e[0].isIntersecting; }).observe(fig);
  }
}

function init() {
  const figure = document.querySelectorAll("figure.dus3d");
  if (!figure.length) return;
  if (!imaWebGL()) return;      // bez WebGL-a ostaje staticna slika
  const mirno = window.matchMedia("(prefers-reduced-motion: reduce)").matches;
  const io = new IntersectionObserver((unosi) => {
    for (const u of unosi) {
      if (!u.isIntersecting) continue;
      io.unobserve(u.target);
      pokreni(u.target, mirno).catch(() => {});      // greska: ostaje staticna slika
    }
  }, { rootMargin: "200px" });
  figure.forEach((f) => io.observe(f));
}

init();
