"""Stereo synthesis for 320 frames of Hollow Purple. Called by render.py."""
import sys
import numpy as np
import scipy.signal as sig
from scipy.io import wavfile
from scipy.ndimage import maximum_filter1d,uniform_filter1d
sr=48000
N=320*sr//30
T=np.arange(N)/sr
raw=np.fromfile(sys.argv[1],np.float32)
raw=sig.sosfilt(sig.butter(2,90,'highpass',fs=sr,output='sos'),raw)
def curve(t,*kv):
 return np.interp(t,kv[::2],kv[1::2])
orig=np.interp(curve(T,0,0,7.4,7.4,8.6,8,11,10.4)*sr,np.arange(len(raw)),raw,right=0)
# reduce off-camera background sound and retain the on-camera reactions
gain=curve(T,0,.88,1.8,1.0,2.3,.49,3.1,.36,3.33,.5,3.99,.49,4.8,.42,5.37,.36,5.54,.21,6.38,.205,6.65,.42,7.32,.47,7.75,.21,8.8,.27,9.23,.13,9.43,.52,9.7,.47,10.2,.57,10.6,0)
dry=orig*gain
fx=np.zeros((N,2))
rng=np.random.default_rng(1508)
rnd=rng.random
def tt(sec):return np.arange(round(sec*sr))/sr
def env(t,A,D):
 return (1-np.exp(-t/A))*np.exp(-t/D)
def filt(x,lo,hi,order=2):
 return sig.sosfilt(sig.butter(order,[lo,hi],btype='band',fs=sr,output='sos'),x)
def noise(t,lo,hi,order=2):
 x=filt(rng.normal(size=len(t)),lo,hi,order)
 return x/(np.std(x)+1e-7)
def osc(freq):
 return np.sin(np.cumsum(freq)*(2*np.pi/sr))
def put(start,src,level=1,pan=0):
 idx=int(start*sr)
 y=src[:N-idx]*level
 p=np.clip(pan,-.99,.99)
 if not np.isscalar(p):p=p[:len(y)]
 fx[idx:idx+len(y),0]+=y*np.sqrt(1-p)
 fx[idx:idx+len(y),1]+=y*np.sqrt(1+p)
def whoosh(t0,length,g,p1,p2,fo=1):
 t=tt(length)
 k=t/length
 amp=np.exp(-((k-.61)/.19)**2)*np.sin(np.pi*k)
 base=noise(t,100*fo,570*fo)*.57+noise(t,410*fo,2100*fo)*.29+noise(t,1600*fo,4800*fo)*.11
 sw=osc((950-750*k+8*noise(t,35,90))*fo)*.16
 pan=p1+(p2-p1)*k
 put(t0-.61*length,(base+sw)*amp,g,pan)
 put(t0-.61*length,noise(t,42*fo,130*fo)*amp,g*.52,pan*.28)
def hit(start,g,p=0,rate=1):
 t=tt(.9)
 phase=rate*(39+61*np.exp(-t*16)+148*np.exp(-t*62))
 b=osc(phase)*env(t,.002,.18)
 put(start,b+.27*osc(phase*2.21)*env(t,.001,.092),g*.95,p*.14)
 put(start,noise(t,90,650)*env(t,.002,.065)+.35*noise(t,750,5400)*env(t,.0003,.031),g*.43,p)
 put(start+.014,noise(t,80,2000)*env(t,.0005,.036),g*.14,p)
def charge(start,end,g,pan,f1,f2):
 t=tt(end-start);k=t/(end-start)
 gate=np.minimum(1,np.minimum(k*11,(1-k)*17))**.64
 f=f1+(f2-f1)*k**2.4+1.3*noise(t,4,11)
 ph=np.cumsum(f)*2*np.pi/sr
 field=np.sin(ph+.65*np.sin(ph*1.02))+.66*np.sin(ph*1.045)+.21*np.sin(ph*4.19+np.sin(76*t)*1.8)
 amp=gate*(.7+.18*np.cos(43*t)+.08*noise(t,3,16))
 put(start,(.41*field+.48*noise(t,58,215)+.11*noise(t,1650,4200))*amp,g,pan)
 whine=osc(f*6.77+9*noise(t,6,18))
 put(start,whine*gate*(.2+.8*k*k),.17*g,pan)
def zap(start,g,pan,rate):
 t=tt(.34)
 freq=rate*(190+1520*np.exp(-t*20)+36*noise(t,20,93))
 z=osc(freq)+.33*osc(freq*1.65)
 put(start,z*env(t,.0017,.059),g*.48,pan)
 put(start,(noise(t,400,3200)+.52*noise(t,2000,8000))*env(t,.0003,.033),g*.53,pan)
def crackle(start,end,rate,g,pan,width):
 for _ in range(int(rate*(end-start))):
  st=start+rnd()*(end-start)
  length=.004+rnd()**3*.042
  t=tt(length*3)
  p=pan+width*(rnd()*2-1)
  s=noise(t,1400,7200)+noise(t,490,1330)*.37
  put(st,s*env(t,.00016,length*.43),g*(.13+.87*rnd()**2),p)
  if rnd()<.2:put(st+.012,s*env(t,.00012,.007),g*.37,p)
# whooshes for the first gesture and the two fingertip ignitions
whoosh(1.3,.36,.035,-.12,.54,1.55)
whoosh(1.96,.31,.024,.47,.1,1.72)
whoosh(3.3,.62,.124,.63,-.4)
for frame,level,p,rate,stop in [(103,.25,.19,1.24,5.47),(140,.275,-.42,.88,5.5)]:
 pos=frame/30
 hit(pos,level,p,rate)
 zap(pos-.004,.16,p,rate)
 charge(pos,stop,.064,p,109*rate,204*rate)
 crackle(pos,stop,58,.053,p,.37)
 whoosh(pos+.046,.33,.08,p,-p,rate*1.37)
whoosh(4.59,.37,.107,.37,-.56,1.18)
# merging, held charge, then a split moment of quiet just before launch
whoosh(5.48,.53,.155,.53,-.73,.91)
hit(5.52,.39,-.18,.87)
zap(5.514,.25,-.23,.69)
charge(5.52,7.125,.115,-.06,71,271)
crackle(5.53,7.084,84,.064,-.05,.62)
for start in (5.615,5.96,6.405,6.89):
 zap(start,.088,rnd()-.5,.64+rnd()*.6)
t=tt(.65);put(6.475,noise(t,125,1870)*np.sin(np.pi*t/.65)**2*(t/.65)**2,.16)
whoosh(6.52,.37,.108,-.13,.19,.69)
# outbound impact
hit(7.208,.37,0,.94)
zap(7.205,.15,-.28,.88)
whoosh(7.3,.44,.23,-.05,.5,1.12)
t=tt(.43);put(7.202,osc(170+880*np.exp(-t*9))*env(t,.013,.088),.108,np.linspace(-.23,.38,len(t)))
# short, muted catch, static builds up in the palm
hit(7.585,.31,.32,1.49)
zap(7.592,.098,.41,1.95)
charge(7.63,8.495,.055,.23,85,146)
crackle(7.62,8.48,34,.042,.15,.52)
whoosh(8.49,.219,.098,.24,-.27,.95)
hit(8.56,.269,-.33,1.07)
zap(8.565,.149,-.28,.84)
charge(8.565,9.26,.11,-.18,59,231)
crackle(8.60,9.22,69,.057,-.14,.61)
whoosh(9.174,.74,.17,-.49,.29,.78)
# sharp initial crack, followed by a low pressure wave, debris and the indoor tail
start=9.268
hit(start,.47,0,.75)
t=tt(1.39)
put(start,osc(36+121*np.exp(-t*20)+1.64*noise(t,9,20))*env(t,.004,.387),.37)
put(start+.007,noise(t,36,118)*env(t,.01,.28),.32)
for p in [-.66,.66]:
 put(start,noise(t,115,830)*env(t,.002,.151),.182,p)
 put(start,noise(t,1300,7600)*env(t,.0008,.067),.121,p)
 put(start+.047,noise(t,49,276)*env(t,.01,.32),.12,p)
 put(start+.076,noise(t,320,1860)*env(t,.005,.23),.065,p)
 put(start+.157,noise(t,100,1900)*env(t,.007,.216),.047,p)
put(start+.091,noise(t,100,720)*env(t,.002,.097),.158,-.15)
for pp in (-.76,.76):
 tail=noise(t,58,195)*.089+noise(t,200,680)*.058+noise(t,950,3600)*.021
 put(start+.052,tail*env(t,.025,.51)*(1+.28*noise(t,11,29)),1,pp)
 put(start+.026,noise(t,800,4800)*env(t,.00025,.054),.108,pp)
put(start+.117,osc(69+29*np.exp(-t*7)+3.4*noise(t,6,21))*env(t,.008,.407),.154)
crackle(start+.146,10.535,107,.099,.0,.93)
for _ in range(19):
 t=tt(.19)
 put(9.368+rnd()*.72,osc((620+3200*rnd())*np.exp(-t*(.75+3*rnd())))*env(t,.0009,.021+rnd()*.034),.006+.022*rnd(),rnd()*1.95-.96)
for j in range(2):
 t=tt(.787)
 ir=filt(rng.normal(size=len(t)),230,4310)*env(t,.009,.121)
 ir[:610]=0
 ir/=np.linalg.norm(ir)
 send=sig.fftconvolve(fx[:,j]*.57+fx[:,1-j]*.43,ir)[:N]
 fx[:,j]+=send*.175
comp=fx*float(sys.argv[3])+dry[:,None]*float(sys.argv[4])
comp*=curve(T,0,0,.04,1,10.4,1,10.665,0)[:,None]
comp=sig.sosfilt(sig.butter(2,32,btype='highpass',fs=sr,output='sos'),comp,axis=0)
comp=np.tanh(comp*1.58)
peaks=maximum_filter1d(np.abs(comp).max(axis=1),1201)
comp*=uniform_filter1d(np.minimum(1,.836/(peaks+1e-8)),799)[:,None]
print('Peak',np.abs(comp).max(), 'RMS dB',10*np.log10(np.mean(comp**2)))
wavfile.write(sys.argv[2],sr,(comp*32767).astype('int16'))
