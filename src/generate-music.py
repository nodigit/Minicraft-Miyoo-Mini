"""Original 16-second soft chip-style loop, 22050 Hz mono signed PCM.
No borrowed composition or assets. Run from source directory."""
import math, array, sys
from pathlib import Path
rate=22050
beat=rate//2
samples=[0.0]*(rate*16)
def note(start, duration, midi, gain, kind):
    f=440*2**((midi-69)/12)
    for i in range(int(duration*beat)):
        t=i/rate
        env=min(1,i/220,(duration*beat-i)/1100)*math.exp(-t*(2.8 if kind else 1.3))
        wave=math.sin(2*math.pi*f*t)+(.16 if kind else .08)*math.sin(4*math.pi*f*t)
        samples[(int(start*beat)+i)%len(samples)]+=gain*env*wave
chords=[(48,55,60,64),(45,52,57,60),(41,48,53,57),(43,50,55,59),(48,55,60,64),(45,52,57,60),(41,48,53,57),(43,50,55,62)]
melody=[(0,72),(2,76),(3,74),(4,69),(6,72),(8,69),(10,65),(11,67),(12,71),(14,74),(16,76),(18,79),(19,76),(20,72),(22,69),(24,65),(26,69),(27,72),(28,71),(30,67)]
for bar,ch in enumerate(chords):
    note(bar*4,3.8,ch[0],650,0)
    for j in range(8):note(bar*4+j*.5,.44,ch[1+j%3],340,1)
for b,m in melody:note(b,1.65,m,620,1)
out=array.array('h',(round(v) for v in samples))
if sys.byteorder!='little':out.byteswap()
with open(Path(__file__).resolve().parents[2] / 'Roms/PORTS/Games/MinicraftMiyooMini/sound/music.pcm','wb') as f:out.tofile(f)
