import numpy as np, soundfile as sf
from scipy.signal import stft, butter, sosfiltfilt, hilbert, find_peaks
x,sr=sf.read('../Sting Machine Sources/Doctor Who Closing Title Theme.mp3'); m=x.mean(1)
N=8192; H=480
f,t,Z=stft(m[:6*sr],sr,nperseg=N,noverlap=N-H,nfft=N*2); P=abs(Z)**2
def ridge(guess,wid,t0,t1):
    T=[];F=[];W=[]
    for i,tt in enumerate(t):
        if t0<=tt<=t1:
            c=guess(tt); k=(f>c-wid(c))&(f<c+wid(c)); p=P[k,i]; g=np.sum(f[k]*p)/p.sum()
            T.append(tt);F.append(g);W.append(np.sqrt(np.sum((f[k]-g)**2*p)/p.sum()))
    return map(np.array,(T,F,W))
def fit(n,T,F):
    a=np.polyfit(T,F,1); b=np.polyfit(T,np.log(F),1); q=np.polyfit(T,F,2)
    print(f'{n}: linear {a[0]:.0f} c/s per s, misses by {np.std(F-np.polyval(a,T)):.0f} c/s; exponential {b[0]/np.log(2):.2f} oct/s, misses by {np.std(F-np.exp(np.polyval(b,T))):.0f}; curve {q[0]:.0f}')
    print('   ',[(round(float(s),2),int(np.interp(s,T,F))) for s in np.arange(T[0],T[-1],.25)])
gd=lambda s:2800-(s-.25)*620; gu=lambda s:110+(s-.35)*330
for it in range(4):
    T,F,W=ridge(gd,lambda c:350,.35,2.75); q=np.polyfit(T,F,3); gd=lambda s,q=q:np.polyval(q,s)
fit('falling',T,F); print('   width',int(W.mean()))
for it in range(4):
    T2,F2,W2=ridge(gu,lambda c:min(150,c*.45),.6,2.7); q2=np.polyfit(T2,F2,3); gu=lambda s,q=q2:np.polyval(q,s)
fit('rising',T2,F2); print('   width',int(W2.mean()))
# comb: spacing of fine lines, from autocorrelation of the log spectrum with a long window
def band(lo,hi,s): return sosfiltfilt(butter(4,[lo,hi],'band',fs=sr,output='sos'),s)
for n,lo,hi,a,b in [('falling',1500,3000,.35,1.6),('falling late',1100,2300,1.4,2.6),('rising',90,900,.4,2.6),('rising late',300,900,1.5,2.7)]:
    s=band(lo,hi,m)[int(a*sr):int(b*sr)]*1; s=s*np.hanning(len(s))
    L=1<<18; S=np.log(abs(np.fft.rfft(s,L))+1e-3); fr=np.fft.rfftfreq(L,1/sr); k=(fr>lo*1.05)&(fr<hi*.95); S=S[k]; d=fr[1]
    S=S-np.convolve(S,np.ones(int(120/d))/int(120/d),'same'); ac=np.correlate(S,S,'full')[len(S)-1:]; ac/=ac[0]
    pk,_=find_peaks(ac[:int(260/d)],prominence=.08); print(n,'line spacing c/s:',[(round(p*d,1),round(ac[p],2)) for p in pk][:12])
    e=abs(hilbert(s))**2; e-=np.convolve(e,np.ones(sr//10)/(sr//10),'same'); r=np.fft.irfft(abs(np.fft.rfft(e,2*L))**2)[:sr//2]; r/=r[0]
    pk,_=find_peaks(r[:sr//4],prominence=.1,distance=40); o=sorted(pk,key=lambda p:-r[p])[:6]; print('   loudness repeats ms:',[(round(1000*p/sr,2),round(r[p],2)) for p in sorted(o)])
# strongest lines at one moment
for tt in (.8,1.2,1.6,2.0,2.4):
    s=m[int((tt-.2)*sr):int((tt+.2)*sr)]*np.hanning(int((tt+.2)*sr)-int((tt-.2)*sr)); S=20*np.log10(abs(np.fft.rfft(s,1<<18))+1e-6); fr=np.fft.rfftfreq(1<<18,1/sr)
    for lo,hi in ((60,gu(tt)+250),(gd(tt)-250,gd(tt)+250)):
        k=np.where((fr>lo)&(fr<hi))[0]; pk,_=find_peaks(S[k],prominence=8); pk=pk[S[k][pk]>S[k].max()-22]; print(tt,'lines',np.round(fr[k][pk],1).tolist())
L,R=x[:,0],x[:,1]
for n,lo,hi in (('falling',1800,3000),('rising',90,350)):
    l,r=[band(lo,hi,c)[int(.4*sr):int(1.4*sr)] for c in (L,R)]; print(n,'L/R level',round(20*np.log10(l.std()/r.std()),1),'dB, likeness',round(np.corrcoef(l,r)[0,1],2))
