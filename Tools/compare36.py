"""Frame similarity check on downscaled RGB video samples every half second."""
import cv2,numpy as np
from pathlib import Path
def frames(name):
    c=cv2.VideoCapture(str(Path('Captures')/name/(name+'.mp4')))
    f=[]
    while c.grab():
        if int(c.get(cv2.CAP_PROP_POS_FRAMES))%15==1:
            f.append(cv2.resize(c.retrieve()[1],(96,54),interpolation=cv2.INTER_AREA).astype(float))
    c.release()
    assert len(f)>30
    return np.array(f)
b=frames('Drift36')
assert len(b)==84
for name in ['Spall35','Shelf34','Window33','Crescent29','Cistern30','Fault31','Dispatch32','Leeward28','Passage23']:
    a=frames(name)
    diff=np.array([np.abs(a-x).mean((1,2,3)) for x in b])
    matches=sum(diff.min(1)<9)
    print(name,'near matches',matches,'of',len(b),'minimum MAE',round(diff.min(),2))
    assert matches<5
