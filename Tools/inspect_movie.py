"""Decode the delivery copy. Report dark frames, stalls, scene cuts and the PCM envelope."""
from pathlib import Path
import cv2,numpy as np,subprocess,sys
cv2.setNumThreads(2)
src=Path(sys.argv[1])
v=cv2.VideoCapture(str(src))
previous=None;deltas=[];luma=[];frames=0
while v.isOpened():
 ok,f=v.read()
 if not ok:break
 frames+=1
 frame=cv2.cvtColor(cv2.resize(f,(192,108),interpolation=cv2.INTER_AREA),cv2.COLOR_BGR2GRAY)
 luma.append(float(frame.mean()))
 if previous is not None:deltas.append(float(cv2.absdiff(frame,previous).mean()))
 previous=frame
v.release()
def runs(z):
 d=np.diff(np.r_[False,z,False].astype(int))
 return [(int(a),int(b)) for a,b in zip(np.flatnonzero(d==1),np.flatnonzero(d==-1)) if b-a>4]
dark=runs(np.array(luma[:-33])<6.)
stuck=runs(np.array(deltas[:-33])<.055)
print(src.name,'frames',frames,'luma 1/50/99%',np.round(np.percentile(luma[:-33],[1,50,99]),1),'dark',dark,'still',stuck)
print('Largest transitions',[(int(i+1),round(deltas[i],1)) for i in np.argsort(deltas)[-12:][::-1]])
pcm=np.frombuffer(subprocess.check_output(['ffmpeg','-v','error','-i',str(src),'-vn','-ar','48000','-ac','1','-f','f32le','-']),dtype=np.float32)
p=pcm[:42*48000].reshape(42,-1)
rms=20*np.log10(1.e-9+np.sqrt(np.mean(p**2,axis=1)))
print('Audio',len(pcm),'samples','peak',round(float(np.max(np.abs(pcm))),3),'1s RMS dBFS',np.round(np.percentile(rms,[0,50,100]),1))
assert frames==1260 and abs(len(pcm)-2016000)<2048
assert not dark and not any(b-a>=24 for a,b in stuck)
assert np.isfinite(rms).all() and np.min(rms)>-80 and np.max(np.abs(pcm))<1.005
