import matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, Circle, FancyBboxPatch, Polygon
BODY="#8B1A1A"; FILL="#FFFFD0"; WIRE="#1E6B1E"; PIN="#1A1A8B"; TXT="#202020"
fig=plt.figure(figsize=(22,14),dpi=120); ax=fig.add_axes([0,0,1,1]); ax.set_xlim(0,330); ax.set_ylim(0,210); ax.axis("off")
fig.patch.set_facecolor("#F4F4EC")
# sheet + grid dots
ax.add_patch(Rectangle((3,3),324,204,fill=False,ec="#7a7a7a",lw=1.2))
import numpy as np
gx,gy=np.meshgrid(np.arange(5,326,5),np.arange(5,206,5)); ax.plot(gx,gy,".",ms=0.8,color="#c8c8c0")
def w(*pts,c=WIRE,lw=1.6):
    xs=[p[0] for p in pts]; ys=[p[1] for p in pts]; ax.plot(xs,ys,color=c,lw=lw,solid_capstyle="round",zorder=3)
def dot(x,y): ax.add_patch(Circle((x,y),0.8,color=WIRE,zorder=4))
def t(x,y,s,**k):
    k.setdefault("fontsize",9); k.setdefault("color",TXT); k.setdefault("family","DejaVu Sans"); ax.text(x,y,s,zorder=6,**k)
def state(x,y,high):  # proteus live pin-state square
    ax.add_patch(Rectangle((x-1.1,y-1.1),2.2,2.2,color="#E02020" if high else "#2050E0",zorder=7))
def gnd(x,y):
    w((x,y),(x,y-3)); 
    for i,l in enumerate((4,2.6,1.2)): w((x-l/2*1.0-0.0,y-3-i*1.1),(x+l/2,y-3-i*1.1),c=BODY,lw=1.4)
def vcc(x,y,lab="+5V"):
    w((x,y),(x,y+3)); ax.add_patch(Polygon([(x-2,y+3),(x+2,y+3),(x,y+5.5)],closed=True,fc=FILL,ec=BODY,lw=1.2,zorder=5)); t(x,y+6.3,lab,ha="center",fontsize=8.5,color=BODY,weight="bold")
def netlab(x,y,s,side="L"):  # proteus-style label flag
    L=len(s)*1.75+3
    if side=="L": pts=[(x,y),(x-2,y+2),(x-2-L,y+2),(x-2-L,y-2),(x-2,y-2)]; tx=x-2-L/2
    else: pts=[(x,y),(x+2,y+2),(x+2+L,y+2),(x+2+L,y-2),(x+2,y-2)]; tx=x+2+L/2
    ax.add_patch(Polygon(pts,closed=True,fc="#E8F2FF",ec=PIN,lw=1,zorder=5)); t(tx,y,s,ha="center",va="center",fontsize=7.6,color=PIN,weight="bold")
def comp_label(x,y,ref,val,ha="left"):
    t(x,y,ref,fontsize=9,weight="bold",color=TXT,ha=ha); t(x,y-3.2,val,fontsize=8.5,color="#555",ha=ha)
def res(x1,y,x2,ref,val,vertical=False):
    if not vertical:
        m=(x1+x2)/2; w((x1,y),(m-4,y)); w((m+4,y),(x2,y)); ax.add_patch(Rectangle((m-4,y-1.3),8,2.6,fc=FILL,ec=BODY,lw=1.3,zorder=5)); comp_label(m-4,y+4.2,ref,val)
def button(x,y,ref,lab):  # horizontal push button from (x,y) to (x+10,y)
    w((x,y),(x+2.5,y)); w((x+7.5,y),(x+10,y))
    ax.add_patch(Circle((x+2.8,y),0.6,fc="white",ec=BODY,zorder=5)); ax.add_patch(Circle((x+7.2,y),0.6,fc="white",ec=BODY,zorder=5))
    w((x+2.5,y+1.6),(x+7.5,y+1.6),c=BODY,lw=1.4); w((x+5,y+1.6),(x+5,y+3.4),c=BODY,lw=1.4); w((x+3.6,y+3.4),(x+6.4,y+3.4),c=BODY,lw=1.4)
    pass
def buzzer(x,y,ref,lab):  # x,y = + terminal on top
    ax.add_patch(Rectangle((x-3,y-9),6,6,fc=FILL,ec=BODY,lw=1.3,zorder=5)); ax.add_patch(Polygon([(x-3,y-3),(x-6,y),(x+6,y),(x+3,y-3)],fc=FILL,ec=BODY,lw=1.3,zorder=5))
    w((x,y),(x,y+2)); t(x+7,y-3,ref,fontsize=8.5,weight="bold"); t(x+7,y-6.3,lab,fontsize=7.5,color="#555"); t(x-1.8,y-7.5,"+",fontsize=8,color=BODY)
    w((x,y-9),(x,y-11)); gnd(x,y-11)
def cap_v(x,ytop,ref,val):  # vertical cap from ytop down, bottom to GND
    w((x,ytop),(x,ytop-3.5)); w((x-2.5,ytop-3.5),(x+2.5,ytop-3.5),c=BODY,lw=1.8); w((x-2.5,ytop-4.8),(x+2.5,ytop-4.8),c=BODY,lw=1.8); w((x,ytop-4.8),(x,ytop-8)); gnd(x,ytop-8)
    t(x+3,ytop-3.4,ref,fontsize=8,weight="bold"); t(x+3,ytop-6.4,val,fontsize=7.5,color="#555")

# ===================== ATmega32 (U1) =====================
cx0,cx1,ctop=140,178,182; P=5
rightpins=[]
for i in range(8): rightpins.append((40-i,["PA0/ADC0","PA1/ADC1","PA2/ADC2","PA3/ADC3","PA4/ADC4","PA5/ADC5","PA6/ADC6","PA7/ADC7"][i]))
rightpins.append(None)
for i in range(8): rightpins.append((22+i,["PC0/SCL","PC1/SDA","PC2/TCK","PC3/TMS","PC4/TDO","PC5/TDI","PC6/TOSC1","PC7/TOSC2"][i]))
rightpins.append(None)
for i in range(8): rightpins.append((14+i,["PD0/RXD","PD1/TXD","PD2/INT0","PD3/INT1","PD4/OC1B","PD5/OC1A","PD6/ICP1","PD7/OC2"][i]))
leftpins=[(13,"XTAL1"),(12,"XTAL2"),None,None,None,(9,"RESET"),None,(32,"AREF"),(30,"AVCC"),None]+[(i+1,n) for i,n in enumerate(["PB0/T0/XCK","PB1/T1","PB2/AIN0/INT2","PB3/AIN1/OC0","PB4/SS","PB5/MOSI","PB6/MISO","PB7/SCK"])]
nrows=max(len(rightpins),len(leftpins)); cbot=ctop-(nrows+1)*P
ax.add_patch(Rectangle((cx0,cbot),cx1-cx0,ctop-cbot,fc=FILL,ec=BODY,lw=2,zorder=4))
t((cx0+cx1)/2,ctop+5.2,"U1",ha="center",fontsize=11,weight="bold"); t((cx0+cx1)/2,cbot-5,"ATMEGA32A",ha="center",fontsize=10.5,weight="bold"); t((cx0+cx1)/2,cbot-8.6,"16 MHz · bemo.hex",ha="center",fontsize=8,color="#555")
L={}; R={}
for i,p in enumerate(leftpins):
    if not p: continue
    y=ctop-(i+1)*P; n,nm=p; w((cx0-6,y),(cx0,y),c=BODY,lw=1.4); t(cx0+1.2,y,nm,va="center",fontsize=7.3,color=PIN); t(cx0-1,y+1.1,str(n),ha="right",fontsize=6.5,color="#666"); L[nm.split("/")[0]]=(cx0-6,y)
for i,p in enumerate(rightpins):
    if not p: continue
    y=ctop-(i+1)*P; n,nm=p; w((cx1,y),(cx1+6,y),c=BODY,lw=1.4); t(cx1-1.2,y,nm,va="center",ha="right",fontsize=7.3,color=PIN); t(cx1+1,y+1.1,str(n),fontsize=6.5,color="#666"); R[nm.split("/")[0]]=(cx1+6,y)
t((cx0+cx1)/2,cbot+2.5,"VCC=10  GND=11,31 (hidden)",ha="center",fontsize=6.5,color="#777")

# ---- crystal + caps
x1,y1=L["XTAL1"]; x2,y2=L["XTAL2"]; yc=194
w((x1,y1),(124,y1),(124,yc)); w((x2,y2),(104,y2),(104,yc))
w((104,yc),(110.5,yc)); w((117.5,yc),(124,yc))
ax.add_patch(Rectangle((110.5,yc-2.2),7,4.4,fc=FILL,ec=BODY,lw=1.3,zorder=5)); w((109.8,yc-2.6),(109.8,yc+2.6),c=BODY,lw=1.5); w((118.2,yc-2.6),(118.2,yc+2.6),c=BODY,lw=1.5)
t(114,yc+4,"X1  16MHz",ha="center",fontsize=8.5,weight="bold")
dot(124,yc); dot(104,y2)
w((124,yc),(132,yc)); cap_v(132,yc,"C1","22pF")
w((104,y2),(98,y2)); cap_v(98,y2,"C2","22pF")
# ---- reset
xr,yr=L["RESET"]; res(106,yr,xr,"R1","10k"); vcc(106,yr)
state(xr+3,yr,True)
xv,yv=L["AVCC"]; w((xv,yv),(126,yv)); vcc(126,yv)
xr2,yr2=L["AREF"]; t(xr2-1,yr2+1.6,"",fontsize=6)
# ---- PORTB to TFT net labels
for k,lab,hi in [("PB0","TFT_RST",True),("PB1","TFT_DC",True),("PB3","TFT_BL",True),("PB4","TFT_CS",False),("PB5","TFT_MOSI",True),("PB7","TFT_SCK",False)]:
    x,y=L[k]; w((x,y),(x-8,y)); netlab(x-8,y,lab,"L"); state(x+3,y,hi)
x,y=L["PB6"]; t(x-1,y,"ISP",ha="right",va="center",fontsize=7,color="#888")

# ---- buttons on PA1..PA4, PD2, PD3
bx=200
for k,ref,lab in [("PA1","BTN1","D-PAD 1"),("PA2","BTN2","D-PAD 2"),("PA3","BTN3","D-PAD 3"),("PA4","BTN4","D-PAD 4")]:
    x,y=R[k]; w((x,y),(bx,y)); button(bx,y,ref,lab); w((bx+10,y),(bx+16,y)); state(x-3,y,True); t(bx+19,y,ref+"  "+lab,va="center",fontsize=7.8,weight="bold")
yg=R["PA1"][1]; w((bx+16,yg),(bx+16,R["PA4"][1])); dot(bx+16,R["PA2"][1]); dot(bx+16,R["PA3"][1]); w((bx+16,R["PA4"][1]),(bx+16,R["PA4"][1]-4)); gnd(bx+16,R["PA4"][1]-4)
t(bx+20,R["PA4"][1]-8,"internal pull-ups (no external R)",fontsize=7,color="#777")
x,y=R["PA0"]; t(x+1,y,"✕ PA0 damaged – unused",va="center",fontsize=7,color="#B03030")
for k,ref,lab in [("PD2","BTN5","BLUE 1  (INT0 · wake)"),("PD3","BTN6","BLUE 2  (INT1)")]:
    x,y=R[k]; w((x,y),(bx,y)); button(bx,y,ref,lab); w((bx+10,y),(bx+16,y)); state(x-3,y,True); t(bx+19,y,ref+"  "+lab,va="center",fontsize=7.8,weight="bold")
w((bx+16,R["PD2"][1]),(bx+16,R["PD3"][1]-4)); dot(bx+16,R["PD3"][1]); gnd(bx+16,R["PD3"][1]-4)
# ---- buzzers
x,y=R["PD5"]; w((x,y),(228,y)); w((228,y),(228,y-2)); buzzer(228,y-2,"BZ1","melody"); state(x-3,y,True)
x,y=R["PD7"]; w((x,y),(200,y)); w((200,y),(200,y-2)); buzzer(200,y-2,"BZ2","bass"); state(x-3,y,False)

# ===================== TFT module (LCD1) with simulated screen =====================
tx0,ty0,tx1,ty1=14,18,90,102
ax.add_patch(FancyBboxPatch((tx0,ty0),tx1-tx0,ty1-ty0,boxstyle="round,pad=0.5,rounding_size=2",fc="#2B3A55",ec=BODY,lw=2,zorder=4))
sx0,sy0,sw,sh=tx0+8,ty0+6,(ty1-ty0-12)*172/320,ty1-ty0-12
sx0=tx0+6
ax.add_patch(Rectangle((sx0,sy0),sw,sh,fc="#000014",ec="#111",lw=1,zorder=5))
cols=["#FF3030","#FF9000","#FFE000","#30E030","#00E0E0","#3070FF","#B040FF","#FF40B0"]
for i in range(8):
    ax.add_patch(Rectangle((sx0+i*sw/8,sy0+sh-1.4),sw/8,1.4,color=cols[i],zorder=6)); ax.add_patch(Rectangle((sx0+i*sw/8,sy0),sw/8,1.4,color=cols[7-i],zorder=6))
for i,ch in enumerate("BEMO"): t(sx0+sw*(0.2+i*0.2),sy0+sh*0.84,ch,ha="center",va="center",fontsize=17,weight="bold",color=cols[i+1],family="DejaVu Sans Mono")
t(sx0+sw/2,sy0+sh*0.73,"RETRO ARCADE",ha="center",fontsize=6,color="#8a8a8a",family="DejaVu Sans Mono")
for i,(g,hi) in enumerate([("SNAKE",126),("TETRIS",3410),("SPACE INVADER",880)]):
    yy=sy0+sh*(0.56-i*0.13)
    if i==0: ax.add_patch(Rectangle((sx0+2,yy-2.6),sw-4,5.6,fc="#000090",ec="#00E0E0",lw=1.2,zorder=6))
    t(sx0+3.3,yy+0.2,g,va="center",fontsize=6.2,color="#FFE000" if i==0 else "white",family="DejaVu Sans Mono",weight="bold")
    t(sx0+sw-2.5,yy+0.2,f"HI {hi}",va="center",ha="right",fontsize=5,color="#FFB040",family="DejaVu Sans Mono")
t(sx0+sw/2,sy0+sh*0.13,"UP/DOWN CHOOSE  BLUE1 PLAY",ha="center",fontsize=3.7,color="#00E0E0",family="DejaVu Sans Mono")
t(sx0+sw/2,sy0+sh*0.07,"BLUE 2: RESET HI SCORE",ha="center",fontsize=3.7,color="#8a8a8a",family="DejaVu Sans Mono")
t((tx0+tx1)/2,ty1+5.5,"LCD1",ha="center",fontsize=11,weight="bold")
t((tx0+tx1)/2,ty0-5,"TFT 1.47\"  ST7789V3  172×320  (SPI)",ha="center",fontsize=8.5,weight="bold")
t((tx0+tx1)/2,ty0-8.6,"in Proteus: any SPI TFT model on the same nets",ha="center",fontsize=7.3,color="#777")
tp=[("VCC",None),("GND",None),("SCL","TFT_SCK"),("SDA","TFT_MOSI"),("RES","TFT_RST"),("DC","TFT_DC"),("CS","TFT_CS"),("BLK","TFT_BL")]
for i,(pn,net) in enumerate(tp):
    y=ty1-10-i*9.5; x=tx1
    t(x-1.5,y,pn,ha="right",va="center",fontsize=7.5,color="white",weight="bold",family="DejaVu Sans Mono"); w((x,y),(x+8,y),c=BODY,lw=1.4)
    if net: netlab(x+8,y,net,"R")
    elif pn=="VCC": vcc(x+8,y,"+5V*")
    else: gnd(x+8,y)
t(tx1+3,ty0+1,"* 5V only if the module has its own regulator,\n   otherwise 3.3V + level shifting on SCL/SDA/RES/DC/CS",fontsize=7,color="#B03030")

# ===================== power =====================
px,py=16,180
ax.add_patch(Rectangle((px,py-10),10,14,fc=FILL,ec=BODY,lw=1.4,zorder=5)); w((px+3,py+4),(px+3,py+6),c=BODY)
t(px+5,py-3,"+  −",ha="center",fontsize=9,color=BODY,weight="bold"); comp_label(px-1,py+12,"BAT1","LiPo 3.7V")
w((px+3,py+6),(px+3,py+8)); w((px+3,py+8),(38,py+8))
# switch
w((38,py+8),(41,py+8)); ax.add_patch(Circle((41.4,py+8),0.6,fc="white",ec=BODY,zorder=5)); w((41.8,py+8.3),(47,py+11),c=BODY,lw=1.5); ax.add_patch(Circle((47.4,py+8),0.6,fc="white",ec=BODY,zorder=5)); w((47.8,py+8),(54,py+8))
t(44.5,py+13.5,"SW1  ON/OFF",ha="center",fontsize=8.5,weight="bold")
ax.add_patch(Rectangle((54,py-6),30,20,fc=FILL,ec=BODY,lw=1.6,zorder=5)); t(69,py+8,"U2",ha="center",fontsize=9,weight="bold"); t(69,py+3,"Type-C charger\n+ 5V boost",ha="center",va="center",fontsize=7.6)
t(55,py+8,"BAT+",fontsize=6.5,color=PIN,va="center"); t(83,py+8,"OUT+",fontsize=6.5,color=PIN,ha="right",va="center"); t(83,py-3,"GND",fontsize=6.5,color=PIN,ha="right",va="center")
w((84,py+8),(90,py+8)); vcc(90,py+8); w((84,py-3),(90,py-3)); gnd(90,py-3)

w((px+5,py-10),(px+5,py-13)); gnd(px+5,py-13)
ax.add_patch(Rectangle((60,py-14),18,5,fc="#E8E8E8",ec=BODY,lw=1.2,zorder=5)); t(69,py-11.6,"J1 USB-C",ha="center",va="center",fontsize=7.2); w((69,py-9),(69,py-6),c=BODY)

# legend + title block
X0,Y0=262,8
ax.add_patch(Rectangle((X0,Y0),62,42,fc="white",ec="#555",lw=1.2,zorder=5)); w((X0,Y0+33),(X0+62,Y0+33),c="#555",lw=1)
t(X0+2.5,Y0+37,"BEMO — Handheld Console",fontsize=10.5,weight="bold")
for i,l in enumerate(["ATmega32A @ 16 MHz · bemo.hex","Snake · Tetris · Space Invader","Microcontroller & Interfacing — ECU","Drawn: Mohamed Hossam   Rev B · 2026-12-05"]):
    t(X0+2.5,Y0+28.5-i*4.3,l,fontsize=7.5)
state(X0+4,Y0+6,True); t(X0+6.5,Y0+6,"HIGH",va="center",fontsize=7.3); state(X0+18,Y0+6,False); t(X0+20.5,Y0+6,"LOW",va="center",fontsize=7.3)
t(X0+29,Y0+6,"live pin state (idle)",va="center",fontsize=6.8,color="#666")
fig.savefig("BEMO_Proteus_Schematic.png",facecolor=fig.get_facecolor())
