from pathlib import Path
import sys
sys.path.insert(0,str(Path('work/audio-measure-env').resolve()))
import numpy as np
out=Path(sys.argv[1] if len(sys.argv)>1 else 'work/audit-input');out.mkdir(exist_ok=True)
rate=48000;n=rate*12;t=np.arange(n)/rate
rng=np.random.default_rng(20261205)
def kick(offset=0):
 q=(t-offset)%0.5
 return np.sin(2*np.pi*(45*q+80*(1-np.exp(-30*q))/30))*np.exp(-q*18)*(q<.4)
def snare():
 q=(t-.5)%1
 return (rng.normal(size=n)*.7+np.sin(2*np.pi*185*t)*.3)*np.exp(-q*32)*(q<.3)
basekick=kick();basesnare=snare()
for i in range(32):
 if i<2: x=basekick*(.095 if i==0 else .03);l=x;r=x
 elif i<4: x=basesnare*(.045 if i==2 else .018);l=x;r=x
 elif i<6:
  q=(t-(i-4)*.125)%.25;noise=rng.normal(size=n);x=np.r_[0,np.diff(noise)]*np.exp(-q*125)*.008
  l=x*(.8 if i==4 else .3);r=x*(.3 if i==4 else .8)
 elif i<9:
  notes=np.array([55,65.406,49,73.416]);f=notes[(t//2).astype(int)%4]
  phase=2*np.pi*np.cumsum(f)/rate;q=t%.5
  x=(np.sin(phase)+.17*np.sin(2*phase)+.06*np.sin(3*phase))*np.exp(-q*4)*(.045/(i-5))
  l=x;r=x
 else:
  notes=np.array([220,261.626,195.998,293.665]);base=notes[(t//2).astype(int)%4]
  f=base*np.array([1,1.25,1.5,2,3])[(i-9)%5]*2**(((i-9)//10)-1)
  phase=2*np.pi*np.cumsum(f)/rate;q=(t+(i%4)*.125)%.5
  env=(1-np.exp(-q*80))*np.exp(-q*(3+(i%3)*3))
  x=(np.sin(phase)+.13*np.sin(3*phase))*env*.006
  pan=((i*7)%23)/22;l=x*np.cos(pan*np.pi/2);r=x*np.sin(pan*np.pi/2)
 fade=np.minimum(t/.04,1)*np.minimum((12-t)/.3,1)
 np.stack((l*fade,r*fade),axis=1).astype('<f4').tofile(out/f'{i}.f32')
print('32 deterministic synthetic stems, 12 seconds, 48 kHz; no borrowed recordings')
