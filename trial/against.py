# The engine's versions beside the approved trials and the original.
import numpy as np, soundfile as sf
from scipy.signal import stft, butter, sosfiltfilt
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
L=[('original','../Sting Machine Sources/0 original.wav'),('trial 5','trial/out/5 noise, softened.wav'),('engine 5','build/checks/E5 noise, softened.wav'),('trial 8','trial/out/8 recipe, low buzz.wav'),('engine 8','build/checks/E8 low buzz.wav'),('trial 9','trial/out/9 noise and buzz.wav'),('engine 9','build/checks/E9 noise and buzz.wav')]
fig,ax=plt.subplots(7,1,figsize=(12,26)); keep={}
for a,(n,f) in zip(ax,L):
    x,sr=sf.read(f); x=np.pad(x,(0,max(0,int(4.6*sr)-len(x))))[:int(4.6*sr)]; y=x/np.std(x[:3*sr]); F,T,Z=stft(y,sr,nperseg=8192,noverlap=8192-960); S=20*np.log10(abs(Z)+1e-5); k=F<4000; a.pcolormesh(T,F[k],S[k],vmin=-55,vmax=-5,cmap='magma',rasterized=True); a.set_title(n); keep[n]=np.maximum(S[k][:,T<3],-45)
    e=[round(float(20*np.log10(np.std(sosfiltfilt(butter(3,b,'band',fs=sr,output='sos'),y[:3*sr])))),1) for b in ((60,300),(300,1000),(1000,3000),(3000,6000),(6000,12000))]; print(f'{n:10s} dB by band {e}  likeness to original {np.corrcoef(keep[n].ravel(),keep["original"].ravel())[0,1]:.2f}')
plt.tight_layout(); plt.savefig('../Sting Machine Sources/against.png',dpi=52)
