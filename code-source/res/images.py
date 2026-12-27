# Dessins originaux (equipe de heros inventee, style comics) : src/fond.h, icone, jaquette. python3 res/images.py
import math,random,re
from PIL import Image,ImageDraw
D=[[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]]; h=lambda s:tuple(int(s[i:i+2],16) for i in(0,2,4)); K=h('0a0818')
C={'suit':('4a3a9c','2e2270'),'cape':('ff7a30','c43c20'),'gold':('ffd050','d08820'),'skin':('f0b890','b87858'),'dark':('30284c','1c1630'),'white':('ffffff','b8c0e0'),
   'cry':('58e0d0','1c9098'),'cryl':('c0fff0','58e0d0'),'cryd':('1c9098','0e5468'),'mag':('e83c90','98206c'),'hair':('f4f0ff','a8a0d8'),'cop':('e08848','96482c'),'copl':('ffc080','e08848'),'red':('f03c3c','a01c30'),'eye':('fff8a0','fff8a0'),'skin2':('a06848','6c4030')}
Q=6
def capitaine():
  p=[('cape','p',[(58,40),(92,40),(104,70),(134,100),(146,128),(122,120),(114,134),(92,118),(60,122),(50,80)])]
  for s in(-1,1):
    X=lambda v:75+s*v
    p+=[('suit','p',[(X(0),72),(X(13),72),(X(17),104),(X(8),104),(X(1),86)]),('gold','p',[(X(8),102),(X(18),102),(X(18),130),(X(25),136),(X(7),136)]),('suit','l',[(X(19),46),(X(31),62)],9),('gold','l',[(X(31),63),(X(17),75)],8.5)]
  p+=[('suit','p',[(54,40),(96,40),(92,58),(87,76),(63,76),(58,58)]),('suit','e',56,45,7,7),('suit','e',94,45,7,7),('gold','r',62,71,88,76),('skin','r',70,28,80,41),('skin','e',75,22,9,12),('dark','p',[(65,20),(66,9),(78,5),(87,11),(85,20),(80,14),(70,14)]),('gold','r',66,19,84,24),('skin2','r',72,29,79,30.5),
      ('gold','a',75,60,9,9,180,360,9),('gold','l',[(75,47),(75,46)],2),('gold','l',[(64,52),(63,51)],2),('gold','l',[(86,52),(87,51)],2)]
  return p
def geode():
  p=[]
  for s in(-1,1):
    X=lambda v:75+s*v
    p+=[('cryd','p',[(X(4),92),(X(26),90),(X(30),136),(X(6),136)]),('cry','p',[(X(8),104),(X(24),100),(X(28),136),(X(9),136)]),('cryd','p',[(X(34),40),(X(52),46),(X(60),82),(X(46),84),(X(34),62)]),('cry','p',[(X(44),78),(X(63),76),(X(66),104),(X(54),114),(X(42),102)]),('cryl','p',[(X(48),82),(X(58),80),(X(56),94)]),
        ('cryl','p',[(X(28),40),(X(36),8),(X(44),38)]),('cry','p',[(X(40),44),(X(56),20),(X(54),50)]),('cryd','p',[(X(18),36),(X(22),14),(X(30),36)])]
  p+=[('cry','p',[(33,40),(60,30),(90,30),(117,40),(112,72),(100,98),(50,98),(38,72)]),('cryl','p',[(42,44),(66,38),(72,60),(52,66)]),('cryd','p',[(80,62),(106,50),(100,90),(78,92)]),('cryd','p',[(60,36),(64,14),(75,6),(88,14),(91,36),(75,46)]),('cry','p',[(64,32),(67,16),(76,10),(84,18),(86,34),(75,42)]),('eye','p',[(67,24),(73,27),(68,29)]),('eye','p',[(84,24),(78,27),(83,29)])]
  return p
def orbite():
  p=[('hair','l',[(80,14),(94,24),(100,44),(96,62),(104,76)],8),('gold','a',75,72,46,13,178,362,4)]
  for s in(-1,1):
    X=lambda v:75+s*v; p+=[('mag','p',[(X(0),74),(X(13),74),(X(12),104),(X(5),104)]),('white','p',[(X(4),102),(X(12),102),(X(11),128),(X(9),136),(X(3),134)])]
  p+=[('mag','l',[(62,44),(46,34),(36,16)],7),('skin2','e',35,12,4.5,5),('gold','a',39,22,9,5,0,360,3),('mag','l',[(88,44),(104,54),(116,46)],7),('skin2','e',119,44,4.5,4.5),('gold','a',112,48,6,10,0,360,3),
      ('mag','p',[(59,40),(91,40),(86,58),(89,76),(61,76),(64,58)]),('white','p',[(68,40),(82,40),(75,56)]),('skin2','r',71,30,79,41),('skin2','e',75,22,9,11.5),('hair','p',[(64,26),(64,12),(74,5),(86,10),(88,26),(83,18),(70,17)]),('dark','r',67,21,83,24),('mag','r',72,28.5,78,30.5),('gold','a',75,72,46,13,-2,182,4)]
  return p
def zinc():
  p=[('dark','l',[(75,62),(75,48)],3),('red','e',60,47,15,4),('red','e',90,47,15,4),('gold','e',75,47,4,4)]
  for s in(-1,1):
    X=lambda v:75+s*v; p+=[('dark','l',[(X(12),112),(X(14),128)],6),('cop','p',[(X(5),128),(X(24),128),(X(26),136),(X(5),136)]),('dark','l',[(X(28),88),(X(42),96 if s<0 else 78)],6),('cop','e',X(45),99 if s<0 else 74,7,7)]
  p+=[('cop','e',75,90,32,29),('copl','e',66,78,12,8),('dark','e',75,84,20,12),('eye','e',67,84,5,6),('eye','e',84,84,5,6),('white','r',62,102,88,107),('dark','r',68,102,69,107),('dark','r',75,102,76,107),('dark','r',82,102,83,107)]
  return p
def fig_hd(parts,size):
  """meme heros en grand, contours lisses et gras"""
  import cv2,numpy as np
  from PIL import ImageChops
  grow=lambda k,e=0:Image.fromarray((cv2.erode if e else cv2.dilate)(np.array(k),cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(ow,ow))))
  W,H,A=150,140,2; q=size*A; pad=int(8*A); n,m=int(W*q)+2*pad,int(H*q)+2*pad; col=Image.new('RGB',(n,m)); tot=Image.new('L',(n,m)); ink=Image.new('L',(n,m)); ow=max(3,int(size*A*.75))|1
  for c,t,*a in parts:
    k=Image.new('L',(n,m)); d=ImageDraw.Draw(k); s=lambda p:[(x*q+pad,y*q+pad) for x,y in p]
    if t=='p': d.polygon(s(a[0]),fill=255)
    elif t=='l':
      d.line(s(a[0]),fill=255,width=max(1,int(a[1]*q)),joint='curve')
      for x,y in s(a[0]): r=a[1]*q/2; d.ellipse((x-r,y-r,x+r,y+r),fill=255)
    elif t=='e': x,y,rx,ry=a; d.ellipse(((x-rx)*q+pad,(y-ry)*q+pad,(x+rx)*q+pad,(y+ry)*q+pad),fill=255)
    elif t=='a': x,y,rx,ry,b,e,w=a; d.arc(((x-rx)*q+pad,(y-ry)*q+pad,(x+rx)*q+pad,(y+ry)*q+pad),b,e,fill=255,width=max(1,int(w*q)))
    elif t=='r': d.rectangle([v*q+pad for v in a],fill=255)
    big=grow(k); col.paste(K,(0,0),big); tot=ImageChops.lighter(tot,big)
    col.paste(h(C[c][0]),(0,0),k); o=int(size*A*2.2); lit=ImageChops.offset(k,-o,-o); col.paste(h(C[c][1]),(0,0),ImageChops.subtract(k,lit))
  tot=grow(tot); f=Image.new('RGB',(n,m),K); f.paste(col,(0,0),grow(tot,1)); f.putalpha(tot)
  return f.resize((n//A,m//A),Image.LANCZOS),pad/A
def fond():
  """image par defaut du lanceur, 1920x1080, et polices : src/ressources.h"""
  import io
  W,H=1920,1080; im=Image.new('RGB',(W*2,H*2)); d=ImageDraw.Draw(im); cx,cy=W*1.15,H*.95; S=['fff4b0','ffd850','ffa830','f0602c','c83048','702c74','30388c','1c2868']
  d.rectangle((0,0,W*2,H*2),fill=h(S[7]))
  for k in range(7,-1,-1):
    for r in range(32):
      a0,a1=r*math.pi/16,(r+1)*math.pi/16; R=(k+1-(.8 if r&1 else 0))*330
      if R>0: d.polygon([(cx,cy)]+[(cx+R*math.cos(a0+(a1-a0)*u/6),cy+R*math.sin(a0+(a1-a0)*u/6)) for u in range(7)],fill=h(S[k]))
  px=im.copy().load(); st=22
  for y in range(0,H*2,st):
    for x in range((y//st%2)*st//2,W*2,st):
      v=math.hypot(x-cx,y-cy)/330; f=v-int(v); c=min(7,int(v)+1); r=f*st*.52; d.ellipse((x-r,y-r,x+r,y+r),fill=h(S[c]))
  im=im.resize((W,H),Image.LANCZOS); d=ImageDraw.Draw(im); random.seed(8); x=-10
  for base,hi,wall,win,dens in ((1000,300,'2a2c6c','8ca8f0',.12),(1080,250,'141c4c','ffd050',.24)):
    x=-10
    while x<W:
      w=random.randint(70,150); t=base-random.randint(hi//3,hi); d.rectangle((x,t,x+w,H),fill=h(wall),outline=K,width=4)
      for yy in range(t+16,H,24):
        for xx in range(x+14,x+w-12,20):
          if random.random()<dens: d.rectangle((xx,yy,xx+8,yy+12),fill=h(win))
      x+=w
  for f,x,s in ((geode,960,6.2),(orbite,1640,5.2),(capitaine,1300,6.4),(zinc,1800,3.2)): o,p=fig_hd(f(),s); im.paste(o,(int(x-75*s-p),int(1075-136*s-p)),o)
  b=io.BytesIO(); im.save(b,'JPEG',quality=90); im.save('res/apercu_fond.jpg',quality=80)
  with open('src/ressources.h','w') as f:
    f.write('/* genere par res/images.py : image par defaut et polices (licences dans res/polices) */\n')
    for n,v in (('IMG_FOND',b.getvalue()),('POLICE_TITRE',open('res/polices/Bangers.ttf','rb').read()),('POLICE_TEXTE',open('res/polices/ComicNeue.ttf','rb').read())): f.write('static const unsigned char %s[]={%s};\n'%(n,','.join(map(str,v))))
def burst(W,H,cx,cy,k=1.):
  """rayons de bande dessinee, coeur jaune, points de trame"""
  im=Image.new('RGBA',(W,H)); P=im.load(); S=['fff4b0','ffd850','ffa830','f0602c','c83048','702c74','30388c','1c2868']
  for y in range(H):
    for x in range(W):
      a=math.atan2(y-cy,x-cx); r=math.hypot(x-cx,y-cy)/k; v=r/34+(0 if int((a/math.pi+1)*14)&1 else .8); i=min(7,int(v)); u=min(7,i+1); fx,fy=x%6-2.5,y%6-2.5; f=v-i
      P[x,y]=h(S[u] if i<7 and math.hypot(fx,fy)<f*3.9 else S[i])+(255,)
  return im
def icone():
  im=burst(256,256,128,112,1.4); o,p=fig_hd(capitaine(),2.4); im.paste(o,(int(128-75*2.4-p),int(14-p)),o); m=Image.new('L',(256,256)); ImageDraw.Draw(m).rounded_rectangle((0,0,255,255),44,fill=255); im.putalpha(m); im.save('res/icon.png'); im.save('res/icon.ico',sizes=[(16,16),(32,32),(48,48),(64,64),(128,128),(256,256)])
def jaquette():
  from PIL import ImageFont
  W,H=1200,1800; im=burst(W//2,H//2,300,480,2.6).resize((W,H),Image.LANCZOS).convert('RGB'); d=ImageDraw.Draw(im); random.seed(5)
  for base,hi,wall,win,dens in ((1640,420,'2a2c6c','8ca8f0',.12),(1740,280,'141c4c','ffd050',.24)):
    x=-10
    while x<W:
      w=random.randint(80,170); t=base-random.randint(hi//3,hi); d.rectangle((x,t,x+w,H),fill=h(wall),outline=K,width=5)
      for yy in range(t+18,H,28):
        for xx in range(x+16,x+w-14,24):
          if random.random()<dens: d.rectangle((xx,yy,xx+9,yy+14),fill=h(win))
      x+=w
  d.rectangle((0,1640,W,H),fill=h('1c1630')); d.rectangle((0,1624,W,1648),fill=h('5a4c80'),outline=K,width=5)
  for f,x,s in ((geode,372,5.1),(orbite,890,4.8),(capitaine,606,5.7),(zinc,1030,2.8)): o,p=fig_hd(f(),s); im.paste(o,(int(x-75*s-p),int(1636-136*s-p)),o)
  def tx(y,t,sz,fill,ang):
    f=ImageFont.truetype('res/polices/Bangers.ttf',sz); l=Image.new('RGBA',(W,sz*2)); e=ImageDraw.Draw(l); w=e.textlength(t,font=f); x=(W-w)/2
    for k in range(18,0,-2): e.text((x+k,sz*.35+k),t,font=f,fill=K,stroke_width=20,stroke_fill=K)
    e.text((x,sz*.35),t,font=f,fill=h('c01c30'),stroke_width=20,stroke_fill=K); e.text((x,sz*.35),t,font=f,fill=fill,stroke_width=10,stroke_fill=h('c01c30')); l=l.rotate(ang,Image.BICUBIC); im.paste(l,(0,y),l)
  tx(70,'CAPTAIN',290,h('ffe070'),4); tx(330,'HOPE',360,(255,255,255),4)
  d=ImageDraw.Draw(im); f=ImageFont.truetype('res/polices/Bangers.ttf',52); d.rectangle((40,40,330,120),fill=h('ffd850'),outline=K,width=6); d.text((62,50),'VERSION PC',font=f,fill=K); d.rectangle((940,40,1160,120),fill=(255,255,255),outline=K,width=6); d.text((968,50),'16 BITS',font=f,fill=h('c01c30'))
  d.rectangle((0,0,W-1,H-1),outline=K,width=14); d.rectangle((14,14,W-15,H-15),outline=(255,255,255),width=8)
  im.resize((600,900),Image.LANCZOS).save('res/Jaquette Captain Hope - 600x900.png')
if __name__=='__main__': fond(); icone(); jaquette()
