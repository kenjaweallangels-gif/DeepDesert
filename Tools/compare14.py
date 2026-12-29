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
a,b,c=[frames(name) for name in ('Worm12','Worm13','Lift14')]
def compare(reference,target):
    diff=np.array([np.abs(reference-x).mean((1,2,3)) for x in target])
    print('near matches',sum(diff.min(1)<9),'of',len(target),'minimum MAE',round(diff.min(),2))
    return diff.min(1)
compare(a,b)
assert all(compare(np.concatenate((a,b)),c)>=9)
