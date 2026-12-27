# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/foley.py
#  Description: Synthesize the knight's short impact, spell and reward cues.
# ======================================================================================================================

import io,json,uuid,wave
from pathlib import Path
import numpy as np
root=Path(__file__).resolve().parent.parent
folder=root/'Assets'/'Foley'
folder.mkdir(exist_ok=True)
rate=44100
rng=np.random.default_rng(231)
t=np.arange(rate*2)/rate
def tone(f,life,fall=0,delay=0):
    x=np.maximum(t-delay,0)
    return np.sin(2*np.pi*(f*x+fall*.04*(1-np.exp(-x/.04))))*np.exp(-x/life)*(1-np.exp(-x/.001))
def hiss(life,width,delay=0):
    x=np.maximum(t-delay,0)
    noise=np.convolve(rng.normal(size=len(t)),np.ones(width)/np.sqrt(width),mode='same')
    return noise*np.exp(-x/life)*(1-np.exp(-x/.004))
def bell(f,tail,d=0):
    return sum(tone(f*m,tail/k,delay=d)/k for k,m in enumerate([1,1.506,2.23,3.9,5.13],1))
sounds={
    'Hit':tone(71,.083,139)+.34*hiss(.044,6)+.35*bell(316,.11),
    'Swing':hiss(.075,24)*np.minimum(t*16,1)+.09*tone(96,.13,130),
    'Q':sum(bell(1640-190*i,.038,i*.041) for i in range(5))+.5*hiss(.12,10),
    'W':bell(263,.38)+tone(82,.17,57)+.35*hiss(.05,4),
    'E':hiss(.1,14)+tone(220,.09,-172)+tone(100,.07,155,.145),
    'R':tone(70,.38,64,.25)+.39*hiss(.21,18,.25)+.58*bell(138,.47,.25)+.26*bell(392,.22),
    'D':tone(1020,.09,-800)+.45*bell(1318,.15,.05),
    'F':hiss(.22,20)+.22*hiss(.23,2)+tone(63,.18,182),
    'Reward':bell(784,.18)+bell(1175,.23,.084),
    'Level':sum(bell(f,.27,i*.085) for i,f in enumerate([523,659,784,1046])),
    'Down':tone(172,.3,78)+bell(130,.33,.16)+bell(98,.32,.32)}
# Irregular coin impacts over a short leather thump. A second take answers
# the first to avoid a repeated sample when farming in quick succession.
for key,f in [('Coin',1175),('CoinAlt',1319),('Purse',880)]:
    coin=.47*tone(104,.056,164)+.12*hiss(.028,4)
    for i,(delay,ratio,level) in enumerate([(0,1,.63),(.044,1.5,.48),(.092,2,.35)]):
        coin+=level*(bell(f*ratio,.095+.032*i,delay)+.37*tone(f*ratio*1.011,.088,delay=delay))
    if key=='Purse':
        coin+=.52*bell(2217,.23,.163)+.25*hiss(.065,5,.08)
    sounds[key]=coin
sounds['Clout']=tone(69,.089,213)+.4*hiss(.031,3)+.33*bell(392,.086)+.28*tone(105,.06,80,.021)
sounds['Spade']=.55*bell(536,.073)+.47*tone(152,.033,217)+hiss(.029,8)
sounds['Bolt']=.62*tone(329,.046,515)+hiss(.064,5)+.35*bell(795,.049,.019)
sounds['Mortar']=tone(59,.16,130)+.62*hiss(.12,20)+.3*hiss(.056,3)
manifest=root/'Art'/'ElevenLabs.json'
takes=json.loads(manifest.read_text(encoding='utf8')) if manifest.exists() else {}
for key,signal in sounds.items():
    if key in takes:
        continue
    name=key+'.wav'
    buf=io.BytesIO()
    signal=signal/np.max(abs(signal))
    n=min(len(signal),int(np.flatnonzero(abs(signal)>.002)[-1])+512)
    signal[n-512:n]*=np.linspace(1,0,512)
    with wave.open(buf,'wb') as stream:
        stream.setparams((1,2,rate,0,'NONE',''))
        stream.writeframes((signal[:n]*27000).astype('<i2').tobytes())
    uid=uuid.uuid5(uuid.NAMESPACE_URL,'tnrf/high-street/foley/'+key).hex
    meta=dict(format='rm.meta',version=1,data=dict(id=uid,importer='audio',importerVersion=1,settings={},subAssets={}))
    for filename,content in [(name,buf.getvalue()),(name+'.meta',json.dumps(meta,indent=2).encode())]:
        tmp=folder/(filename+'.tmp')
        tmp.write_bytes(content)
        tmp.replace(folder/filename)
    print('    '+key+'="'+uid+'",')

