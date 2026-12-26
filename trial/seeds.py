# The loop: sound -> tape delay -> frequency shifter -> a little overload -> back again. Sketches, not the engine.
import numpy as np, soundfile as sf
from scipy.signal import hilbert, butter, sosfiltfilt, stft, find_peaks, resample
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
sr=48000; D=.148; N=int(4.6*sr); ref,_=sf.read('../Sting Machine Sources/Doctor Who Closing Title Theme.mp3'); T0=.14; ref=ref[int(T0*sr):int((T0+4.6)*sr)].mean(1)
def bp(s,lo,hi,o=2): return sosfiltfilt(butter(o,[lo,hi],'band',fs=sr,output='sos'),s)
def db(v): return round(float(20*np.log10(np.sqrt(np.mean(v**2))+1e-9)),1)
print('first turns of the original, dB in bands')
bands=[(60,150),(150,300),(300,600),(600,1000),(1000,1500),(1500,2100),(2100,2500),(2500,2700),(2700,2900),(2900,3200),(3200,4000),(4000,7000)]
B=[bp(ref,a,b) for a,b in bands]
print(' ms      ',[f'{a}-{b}' for a,b in bands])
for a in range(0,600,74): print(a,[db(b[int(a*sr/1000):int((a+74)*sr/1000)]) for b in B])
lev=lambda s,f0,step:[db(bp(s,max(50,f0+step*n-120),f0+step*n+120)[int((n*D+.1)*sr):int((n*D+.1+D)*sr)]) for n in range(0,20)]
print('falling, dB per turn',lev(ref,2740,-90.3)); print('rising, dB per turn',lev(ref,180,50))

rng=np.random.default_rng(3)
def env(n,a,r): e=np.ones(n); a=int(a*sr); r=int(r*sr); e[:a]=np.linspace(0,1,a); e[-r:]*=np.linspace(1,0,r); return e
def place(s): y=np.zeros(N); s=s[:N]; y[:len(s)]=s; return y/np.sqrt((s**2).mean())*.2
def loop(s,step,turns,kind='shift',drive=1.,wide=None,gain=1.):
    t=np.arange(N)/sr; y=s.copy(); out=s.copy(); d=int(D*sr); r0=db(s[:d])
    for n in range(1,turns+1):
        if kind=='shift': y=np.real(hilbert(y)*np.exp(2j*np.pi*step*t))
        else:   # tape speed: each turn copied at another speed
            a=(n-1)*d; g=y[a:a+int(.3*sr)]; q=resample(g,int(len(g)/step)); L0=int(.2*sr); q=np.tile(q,3)[:L0]*env(L0,.004,.06); y=np.zeros(N); b=min(N-a,L0); y[a:a+b]=q[:b]   # same length and beat, only the pitch moves
        y=np.roll(y,d); y[:d]=0
        y=np.tanh(y*drive*2)/2/drive if drive else y
        y=bp(y,60,7000,1)
        a=max(np.sqrt(np.mean(y[n*d:(n+1)*d]**2)),1e-6); y*=min(1.4,.2/a)*gain     # the overload holds the howl level
        out+=y
    return out
L=int(.2*sr); t=np.arange(L)/sr; e=env(L,.004,.06)
noise=lambda lo,hi: place(bp(rng.standard_normal(sr),lo,hi)[:L]*e)
def note(f,k,rev):       # a filtered pulse note of ours, not the theme's
    s=sum(np.sin(2*np.pi*f*h*t+h*h)/h**.5 for h in k)*np.exp(-t*9)*env(L,.002,.02); return place(s[::-1] if rev else s)
v={}
v['1 noise']=(loop(noise(2600,2880),-90.3,20),loop(noise(70,190),50,18))
v['2 reversed note']=(loop(note(82.4,range(31,36),1),-90.3,20),loop(note(82.4,range(1,3),1),50,18))
v['3 tones']=(loop(place(np.sin(2*np.pi*2740*t)*e),-90.3,20),loop(place(np.sin(2*np.pi*98*t)*e),50,18))
v['4 tape speed instead']=(loop(noise(2600,2880),2**(-1.45/20),20,'speed'),loop(noise(70,190),2**(3.3/18),18,'speed'))
# 5: longer starts, so that turns overlap; a growing fall; a rise that starts slowly; a haze from a plate
def long(lo,hi,T,extra=0):
    n=int(T*sr); return place(bp(rng.standard_normal(sr*2),lo,hi)[:n]*env(n,.006,T*.6))
def plate(q,T): 
    n=int(T*sr); h=rng.standard_normal(n)*np.exp(-6.9*np.arange(n)/n); w=np.fft.irfft(np.fft.rfft(q,2*N)*np.fft.rfft(h,2*N))[:N]; return w/np.std(w)*np.std(q)
grow=lambda a,b: 10**(np.interp(np.arange(N)/sr,[0,3],[a,b])/20)
dn=loop(long(2560,2900,.42),-90.3,20)*grow(-6,0); up=loop(long(70,190,.42),50,18)*grow(0,0)
wash=place(bp(rng.standard_normal(sr),600,6000,1)[:int(.15*sr)]*env(int(.15*sr),.01,.1))
v['5 noise, softened']=(dn+.5*plate(dn,1.2)+.25*plate(wash,3.),up+.4*plate(up,1.2))
# 6 to 8: the recipe Stephen found. Rise: a note of ours, reversed, shifted down with feedback, reversed again.
# Fall: a hard-edged oscillator tone, shifted down with heavy feedback.
END=3.05
def rise(kind,back=.86):
    n=int(.42*sr); t=np.arange(n)/sr; q=sum(np.sin(2*np.pi*f*t)*a for f,a in ((987.8,1),(1975.5,.35),(2963.3,.15),(493.9,.25)))   # one plain organ-like note, not a tune
    if kind=='noisy': q=q+.35*bp(rng.standard_normal(n+sr),700,1300)[:n]*3
    q=place((q*env(n,.02,.25))[::-1]); tt=np.arange(N)/sr; y=q.copy(); o=q.copy(); d=int(D*sr)
    for k in range(1,20):
        y=np.real(hilbert(y)*np.exp(-2j*np.pi*50*tt)); y=np.roll(y,d); y[:d]=0; y=bp(np.tanh(y*3)/3,50,6000,1)*back*1.05; o+=y
    m=int((END+.3)*sr); z=np.zeros(N); z[:m]=o[:m][::-1]; return z
def scream(kind):
    n=int(.35*sr); t=np.arange(n)/sr; f=np.linspace(2790,2700,n) if kind=='gliding' else np.full(n,2745.); ph=2*np.pi*np.cumsum(f)/sr
    q=np.tanh(4*np.sin(ph)) if kind!='low' else np.sign(np.sin(2*np.pi*90.3*np.arange(n)/sr))
    q=q+.0*t; q=place((bp(q,2450,3000) if kind=='low' else q)*env(n,.003,.15)); return loop(q,-90.3,20)*grow(-6,0)
for name,a,b in (('6 recipe, steady tone','clean','steady'),('7 recipe, gliding tone','noisy','gliding'),('8 recipe, low buzz','noisy','low')):
    dn,up=scream(b),rise(a); v[name]=(dn+.35*plate(dn,1.2),up+.3*plate(up,1.))

# 9: 5 and 8 together. 10 to 13: other seeds through the very same machine, brought to where each part starts.
def seed(kind,f):
    n=int(.42*sr); t=np.arange(n)/sr
    if kind=='struck metal': q=sum(np.sin(2*np.pi*f*r*t+i)*np.exp(-t*(5+3*i))/(1+.4*i) for i,r in enumerate((1,1.19,1.51,2.0,2.74,3.2)))
    elif kind=='plucked string': q=sum(np.sin(2*np.pi*f*h/4*t)*np.exp(-t*(4+h))*a for h,a in ((1,.5),(2,.7),(3,.5),(4,1.),(5,.4),(6,.5),(8,.3)))
    elif kind=='voice':
        g=f*(1+.012*np.sin(2*np.pi*6*t)); ph=2*np.pi*np.cumsum(np.full(n,130.))/sr+.5*np.sin(2*np.pi*6*t); q=sum(np.sin(h*ph)*(np.exp(-((130*h-f)/160)**2)+.4*np.exp(-((130*h-f*1.5)/200)**2)) for h in range(1,60) if 130*h<9000)
    elif kind=='scraped wire': c=np.cumsum(np.interp(t,[0,.42],[70,38]))/sr; q=bp(np.r_[np.where(np.diff(np.floor(c))>0,1.,0),0]+.02*rng.standard_normal(n),max(60,f*.8),f*1.35)
    return place(q*env(n,.004,.2))
def scr(q): return loop(q,-90.3,20)*grow(-6,0)
def ris(q,back=.9):
    q=q[:int(.42*sr)][::-1]; q=place(q); tt=np.arange(N)/sr; y=q.copy(); o=q.copy(); d=int(D*sr)
    for k in range(1,20):
        y=np.real(hilbert(y)*np.exp(-2j*np.pi*50*tt)); y=np.roll(y,d); y[:d]=0; y=bp(np.tanh(y*3)/3,50,6000,1)*back*1.05; o+=y
    m=int((END+.3)*sr); z=np.zeros(N); z[:m]=o[:m][::-1]; return z
nm=lambda q:q/np.std(q[:3*sr])
a5,b5=v['5 noise, softened']; a8,b8=v['8 recipe, low buzz']; keep={'9 noise and buzz':(nm(a5)*.8+nm(a8),nm(b5)*.6+nm(b8))}
for i,k in enumerate(('struck metal','plucked string','voice','scraped wire')):
    dn,up=scr(seed(k,2745)),ris(seed(k,987.8)); keep[f'{10+i} {k}']=(dn+.35*plate(dn,1.2),up+.3*plate(up,1.))
v=keep
fade=np.ones(N); a=int(3.0*sr); fade[a:]=np.exp(-np.arange(N-a)/sr/.28)
mixes={}
for k,(dn,up) in v.items():
    dn,up=[q*fade/np.std(q[:3*sr])*.1 for q in (dn,up)]
    for n,q in (('both',dn+up),('falling',dn),('rising',up)):
        q=q/abs(q).max()*.8; assert np.isfinite(q).all()
        if n=='both': mixes[k]=q; sf.write(f'trial/out/{k}.wav',q,sr)
        elif False: sf.write(f'trial/out/{k}, {n} only.wav',q,sr)
sf.write('../Sting Machine Sources/0 original.wav',ref/abs(ref).max()*.8,sr)
def pic(s): f,tt,Z=stft(s/np.std(s[:3*sr]),sr,nperseg=8192,noverlap=8192-480); return f,tt,20*np.log10(abs(Z)+1e-5)
f,tt,R=pic(ref); fig,ax=plt.subplots(6,1,figsize=(13,24)); k=f<4000; w=tt<3
for a,(n,s) in zip(ax,[('original',ref)]+list(mixes.items())):
    S=pic(s)[2]; a.pcolormesh(tt,f[k],S[k],vmin=-55,vmax=-5,cmap='magma',rasterized=True); a.set_title(n)
    A,Bb=R[k][:,w],S[k][:,w]; A,Bb=[np.maximum(q,-45) for q in (A,Bb)]; print(n,'picture likeness',round(float(np.corrcoef(A.ravel(),Bb.ravel())[0,1]),3))
plt.tight_layout(); plt.savefig('../Sting Machine Sources/seeds.png',dpi=60)
