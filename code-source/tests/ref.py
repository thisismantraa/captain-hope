# joue un script dans Genesis Plus GX ; sauve images et son
import ctypes as C,sys,os,struct
from PIL import Image
so,rom,script,out,total,every=sys.argv[1:7]; total=int(total);every=int(every); os.makedirs(out,exist_ok=True)
L=C.CDLL(so); data=open(rom,'rb').read(); fmt=[1]; cur=[None]; au=open(out+'/a.raw','wb'); pads=[0,0]
ENV=C.CFUNCTYPE(C.c_bool,C.c_uint,C.c_void_p);VID=C.CFUNCTYPE(None,C.c_void_p,C.c_uint,C.c_uint,C.c_size_t);AUD=C.CFUNCTYPE(None,C.c_int16,C.c_int16);AB=C.CFUNCTYPE(C.c_size_t,C.c_void_p,C.c_size_t);POL=C.CFUNCTYPE(None);INP=C.CFUNCTYPE(C.c_int16,C.c_uint,C.c_uint,C.c_uint,C.c_uint)
def env(c,d):
    c&=0xffff
    if c==10: fmt[0]=C.cast(d,C.POINTER(C.c_int))[0]; return True
    if c in(9,31): C.cast(d,C.POINTER(C.c_char_p))[0]=b'/tmp'; return True
    return False
def vid(d,w,h,p): cur[0]=(C.string_at(d,p*h),w,h,p) if d else cur[0]
def ab(d,n): au.write(C.string_at(d,n*4)); return n
MAP={4:1,5:2,6:4,7:8,0:16,8:32,1:64,3:128}
def inp(port,dev,i,b):
    if port>1: return 0
    if b==256: return sum(1<<k for k,v in MAP.items() if pads[port]&v)
    return 1 if pads[port]&MAP.get(b,0) else 0
cb=[ENV(env),VID(vid),AUD(lambda l,r:None),AB(ab),POL(lambda:None),INP(inp)]
for f,c in zip(['environment','video_refresh','audio_sample','audio_sample_batch','input_poll','input_state'],cb): getattr(L,'retro_set_'+f)(c)
class G(C.Structure): _fields_=[('p',C.c_char_p),('d',C.c_char_p),('s',C.c_size_t),('m',C.c_char_p)]
L.retro_init(); L.retro_load_game.argtypes=[C.c_void_p]; g=G(rom.encode(),data,len(data),None); assert L.retro_load_game(C.byref(g))
ev=[tuple(map(int,l.split())) for l in open(script)]
for f in range(total):
    while ev and ev[0][0]<=f: _,p,m=ev.pop(0); pads[p]=m
    L.retro_run()
    if every and f%every==0 and cur[0]:
        b,w,h,p=cur[0]; Image.frombuffer('RGB',(w,h),b,'raw','BGR;16' if fmt[0]==2 else 'BGRX',p,1).save(out+'/f%05d.png'%f)
