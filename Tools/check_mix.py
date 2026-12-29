"""Measure the standalone game submix, never the microphone or desktop."""
from pathlib import Path
import array
import math
import sys
import wave
path = Path('Saved/BouncedWavFiles/FlightMix.wav')
if len(sys.argv)>1 and path.stat().st_mtime < float(sys.argv[1]):
    sys.exit('Stale mix')
with wave.open(str(path),'rb') as mix:
    if mix.getsampwidth()!=2:
        sys.exit('Expected 16-bit PCM')
    rate = mix.getframerate()
    print('Game mixer', rate, 'Hz', mix.getnchannels(), 'channels')
    levels=[]
    peak=0
    while True:
        pcm=array.array('h',mix.readframes(rate))
        if not pcm: break
        peak=max(peak,max(map(abs,pcm)))
        levels.append(round(math.sqrt(sum(v*v for v in pcm)/len(pcm))))
print('Peak',peak,'RMS by second',levels)
if len(levels)<12 or peak>=32767 or max(levels)<100 or max(levels)<2*min(levels):
    sys.exit('Unexpected mix levels')
