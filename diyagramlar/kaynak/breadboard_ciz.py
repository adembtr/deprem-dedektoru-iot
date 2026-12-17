# Fritzing tarzi breadboard kablolama gorunumu (4_breadboard.svg) uretir
top = ["3V3","GND","TX","RX","D8","D7","D6","D5","GND","3V3","D4","D3","D2","D1","D0"]
bot = ["VIN","GND","RST","EN","3V3","GND","CLK","SD0","CMD","SD1","SD2","SD3","VU","GND","A0"]
X = lambda i: 115 + i*24
def px(row, name, n=1):
    lst = top if row == 't' else bot
    return X([i for i, v in enumerate(lst) if v == name][n-1])
o = []; a = o.append
a('<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="760" viewBox="0 0 1200 760" font-family="DejaVu Sans, Arial, sans-serif">')
a('<defs><pattern id="delik" width="12" height="12" patternUnits="userSpaceOnUse"><rect x="4" y="4" width="4" height="4" fill="#B9B9B2"/></pattern></defs>')
a('<rect width="1200" height="760" fill="#fff"/>')
a('<rect x="60" y="330" width="1080" height="380" rx="10" fill="#EFEFEA" stroke="#C9C9C0" stroke-width="2"/>')
for y in (342, 662):
    a(f'<rect x="80" y="{y}" width="1040" height="36" fill="url(#delik)"/>')
    a(f'<line x1="80" y1="{y}" x2="1120" y2="{y}" stroke="#C0392B" stroke-width="2"/><line x1="80" y1="{y+36}" x2="1120" y2="{y+36}" stroke="#2F6FB0" stroke-width="2"/>')
a('<text x="68" y="358" font-size="13" fill="#C0392B">+</text><text x="68" y="378" font-size="13" fill="#2F6FB0">−</text><text x="68" y="678" font-size="13" fill="#C0392B">+</text><text x="68" y="698" font-size="13" fill="#2F6FB0">−</text>')
a('<rect x="80" y="392" width="1040" height="110" fill="url(#delik)"/><rect x="80" y="514" width="1040" height="140" fill="url(#delik)"/>')
a('<rect x="80" y="503" width="1040" height="10" fill="#DADAD2"/>')
RED, BLK, YEL, GRN, ORG, PUR, BLU = "#D63A2F", "#222", "#E0B000", "#2E9E50", "#E67E22", "#8E44AD", "#2F6FB0"
yt, yb = 440, 590
def path(d, c, w=5):
    return f'<path d="{d}" stroke="{c}" stroke-width="{w}" fill="none" stroke-linecap="round" stroke-linejoin="round"/>'
def bez(x1, y1, x2, y2, c, w=5, k=0.5):
    my = y1 + (y2 - y1) * k
    return path(f"M{x1},{y1} C{x1},{my} {x2},{my} {x2},{y2}", c, w)
alt, ust = [], []   # alt: kartin altinda kalan (raylar), ust: kartin ustunden gecen kablolar
alt.append(bez(px('b', 'VU'), yb, px('b', 'VU'), 668, RED))   # VU = USB 5 V
alt.append(bez(px('b', 'GND'), yb, 160, 690, BLK))
alt.append(path("M1100,668 C1150,600 1150,420 1100,352", RED))
alt.append(path("M1080,692 C1170,600 1170,420 1080,374", BLK))
alt.append(bez(868, 498, 868, 352, RED))                       # buzzer + -> ust + ray (buzzerin altinda)
mpu = {"VCC": 350, "GND": 375, "SCL": 400, "SDA": 425, "XDA": 450, "XCL": 475, "AD0": 500, "INT": 525}
ust.append(bez(px('t', '3V3', 2), yt, mpu["VCC"], 252, RED))
ust.append(bez(px('t', 'GND', 2), yt, mpu["GND"], 252, BLK))
ust.append(bez(px('t', 'D1'), yt, mpu["SCL"], 252, YEL))
ust.append(bez(px('t', 'D2'), yt, mpu["SDA"], 252, GRN))
ust.append(bez(px('t', 'D3'), yt, 700, 232, BLU, k=0.6))
ust.append(bez(760, 232, 800, 378, BLK))
ust.append(path(f"M{px('t','D5')},{yt} V412 Q{px('t','D5')},402 {px('t','D5')+10},402 H588 Q600,402 600,414 V470", ORG))
ust.append(path("M680,470 C700,470 705,522 760,522 L760,512", ORG))
ust.append(path("M772,512 C772,548 892,548 892,498", "#A0522D"))
ust.append(bez(748, 512, 748, 696, BLK))
ust.append(path(f"M{px('t','D6')},{yt} V396 Q{px('t','D6')},388 {px('t','D6')+10},388 H535 Q545,388 545,398 V600 Q545,610 555,610 H560", PUR))
ust.append(path("M640,610 C655,610 670,615 684,628", PUR))
ust.append(bez(696, 630, 715, 696, BLK))
o += alt
# NodeMCU
a('<rect x="92" y="418" width="380" height="194" rx="10" fill="#1F2430" stroke="#0E1117" stroke-width="2"/>')
a('<rect x="66" y="495" width="34" height="40" rx="4" fill="#C8CDD3" stroke="#7C8590" stroke-width="2"/><text x="58" y="560" font-size="12" fill="#4A5A6A">USB</text>')
a('<rect x="342" y="462" width="120" height="108" rx="4" fill="#B9C0C8" stroke="#8A939C" stroke-width="2"/>')
a('<text x="402" y="545" text-anchor="middle" font-size="14" fill="#2A2F38" font-weight="bold">ESP-12E</text>')
a('<path d="M450,470 v18 h-8 v-10 h-8 v10 h-8 v-10 h-8 v10 h-8" stroke="#D4AF37" stroke-width="2" fill="none"/>')
a('<rect x="160" y="490" width="44" height="44" fill="#111" stroke="#555"/><text x="182" y="548" text-anchor="middle" font-size="10" fill="#ccc">CH340</text>')
a('<text x="222" y="518" font-size="15" fill="#fff" font-weight="bold">NodeMCU v3</text>')
for i, (t, b) in enumerate(zip(top, bot)):
    x = X(i)
    a(f'<rect x="{x-6}" y="{yt-6}" width="12" height="12" fill="#D4AF37" stroke="#8A6D1E"/><rect x="{x-6}" y="{yb-6}" width="12" height="12" fill="#D4AF37" stroke="#8A6D1E"/>')
    a(f'<text x="{x}" y="{yt+22}" text-anchor="middle" font-size="9" fill="#E8E8E8">{t}</text><text x="{x}" y="{yb-12}" text-anchor="middle" font-size="9" fill="#E8E8E8">{b}</text>')
o += ust
# MPU6050
a('<rect x="330" y="95" width="215" height="160" rx="8" fill="#1F5FA8" stroke="#123E70" stroke-width="2"/><rect x="410" y="140" width="40" height="40" fill="#151515"/>')
a('<text x="437" y="125" text-anchor="middle" font-size="15" fill="#fff" font-weight="bold">GY-521 MPU6050</text>')
for n, x in mpu.items():
    a(f'<rect x="{x-6}" y="243" width="12" height="12" fill="#D4AF37" stroke="#8A6D1E"/><text x="{x}" y="236" text-anchor="middle" font-size="9" fill="#fff">{n}</text>')
# buton
a('<rect x="690" y="175" width="80" height="50" rx="4" fill="#3A3A3A" stroke="#111" stroke-width="2"/><circle cx="730" cy="200" r="15" fill="#151515" stroke="#666"/>')
a('<path d="M700,225 v9 M760,225 v9" stroke="#999" stroke-width="3"/><text x="730" y="165" text-anchor="middle" font-size="14" fill="#1E2A36">S1 buton</text>')
def resistor(x1, y, bands, label):
    a(f'<line x1="{x1}" y1="{y}" x2="{x1+80}" y2="{y}" stroke="#9A9A9A" stroke-width="3"/><rect x="{x1+16}" y="{y-9}" width="48" height="18" rx="8" fill="#E2C68E" stroke="#A88B50"/>')
    for j, c in enumerate(bands):
        a(f'<rect x="{x1+24+j*9}" y="{y-9}" width="5" height="18" fill="{c}"/>')
    a(f'<text x="{x1+40}" y="{y-16}" text-anchor="middle" font-size="13" fill="#1E2A36">{label}</text>')
resistor(600, 470, ["#6B3E1F", "#111", "#C0392B", "#D4AF37"], "R1 1 kΩ")
resistor(560, 610, ["#C0392B", "#C0392B", "#6B3E1F", "#D4AF37"], "R2 220 Ω")
a('<path d="M742,478 h36 v22 h-36 z" fill="#1A1A1A"/><path d="M742,478 a18,16 0 0 1 36,0 z" fill="#1A1A1A"/>')
a('<path d="M748,500 v12 M760,500 v12 M772,500 v12" stroke="#9A9A9A" stroke-width="3"/>')
a('<text x="760" y="452" text-anchor="middle" font-size="13" fill="#1E2A36">Q1 2N2222</text><text x="760" y="494" text-anchor="middle" font-size="8" fill="#ddd">E B C</text>')
a('<circle cx="880" cy="452" r="36" fill="#1A1A1A" stroke="#000" stroke-width="2"/><circle cx="880" cy="452" r="6" fill="#444"/><text x="856" y="438" font-size="13" fill="#fff">+</text>')
a('<text x="924" y="440" font-size="13" fill="#1E2A36">BZ1 aktif</text><text x="924" y="457" font-size="13" fill="#1E2A36">buzzer</text>')
a('<path d="M868,488 v10 M892,488 v10" stroke="#9A9A9A" stroke-width="3"/>')
a('<path d="M684,612 v18 M696,612 v18" stroke="#9A9A9A" stroke-width="3"/><path d="M678,612 v-14 a12,12 0 0 1 24,0 v14 z" fill="#E74C3C" stroke="#A93226" stroke-width="2"/>')
a('<text x="690" y="578" text-anchor="middle" font-size="13" fill="#1E2A36">LED1 kırmızı</text>')
L = [(RED, "5 V / 3,3 V"), (BLK, "GND"), (YEL, "D1 → SCL"), (GRN, "D2 → SDA"), (BLU, "D3 → buton"), (ORG, "D5 → R1 → Q1 (buzzer)"), (PUR, "D6 → R2 → LED1")]
a('<rect x="880" y="40" width="290" height="250" rx="8" fill="#FAFAFA" stroke="#C9C9C0"/><text x="900" y="68" font-size="15" font-weight="bold" fill="#1E2A36">Kablo renkleri</text>')
for j, (c, t) in enumerate(L):
    y = 95 + j*27
    a(f'<line x1="900" y1="{y}" x2="940" y2="{y}" stroke="{c}" stroke-width="6" stroke-linecap="round"/><text x="952" y="{y+5}" font-size="14" fill="#1E2A36">{t}</text>')
a('</svg>')
open('4_breadboard.svg', 'w', encoding='utf-8').write('\n'.join(o))
