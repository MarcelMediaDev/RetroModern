# =====================================================================================================================
#  RetroModern Engine
# ---------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/soundscape.py
#  Description: Import ElevenLabs takes and register High Street sound sources.
# =====================================================================================================================

import argparse, io, json, subprocess, wave
from pathlib import Path
import numpy as np
from packed import guid, save

root = Path(__file__).resolve().parents[1]
bank = root/'Assets/Foley'
rate = 44100
loops = {'BellsAtDusk':'Music', 'SiegeDrums':'Music', 'Willows':'Effects', 'MillRace':'Effects'}

# Room decay in seconds, pre-delay in ms, reflected level, warmth and presence in dB.
rooms = {
    'Brockley': (.67, 15, .22, 2.6, 1.1), 'Volt': (1.05, 32, .28, .3, 2.0),
    'Binlid': (.85, 21, .23, 1.5, 1.7), 'Dot': (.72, 17, .21, 1.8, 1.2),
    'Steve': (.61, 19, .20, 1.4, 1.1), 'Mags': (.79, 23, .21, 1.3, 1.4),
    'Lottie': (1.16, 36, .29, .6, 1.6), 'Pat': (.92, 26, .24, 1.8, .9),
    'Ricky': (.63, 13, .19, 1.3, 1.3), 'Kayleigh': (.76, 19, .22, .8, 1.8)
}

def space(name):
    name=name.split('_')[0]
    major=name in ('Victory','VoiceLoss','PentaKill','Welcome')
    return rooms.get(name,(1.85 if major else 1.35,42,.36 if major else .31,2,1.6))
def voice_mix(name,x,ffmpeg):
    decay,delay,wet,bass,edge=space(name)
    filters=(f'highpass=f=75,equalizer=f=165:t=q:w=1:g={bass},equalizer=f=430:t=q:w=1:g=-1.6,'
             f'equalizer=f=3100:t=q:w=1:g={edge},acompressor=threshold=0.12:ratio=3:attack=9:release=105')
    raw=subprocess.check_output([ffmpeg,'-v','error','-f','f32le','-ar',str(rate),'-ac','1',
                                 '-i','pipe:0','-af',filters,'-f','f32le','-'],input=x.astype('<f4').tobytes())
    dry=np.frombuffer(raw,'<f4').astype(float)
    if name.split('_')[0]=='Brockley':
        dry=.78*dry+.22*np.tanh(5*dry)/3
    # Keep the voice centred. Diffuse only the reflections. The same space
    # is used for every announcer call, with a longer decay on major events.
    size=int(rate*decay*.79)
    t=np.arange(size)/rate
    length=len(dry)+size
    n=1<<(length-1).bit_length()
    freq=np.fft.rfftfreq(n,1/rate)
    band=(1-np.exp(-(freq/210)**2))/(1+(freq/(5700 if name=='Volt' else 4000))**4)
    spectrum=np.fft.rfft(dry,n)*band
    stereo=[]
    for side in range(2):
        rng=np.random.default_rng(491+side)
        age=np.maximum(0,t-delay*.001)
        ir=rng.standard_normal(size)*np.minimum(1,age/.018)*np.exp(-6.91*age/decay)
        ir/=np.linalg.norm(ir)
        for ms,gain in [(0,.36),(13,.27),(38,.2),(66,.12)]:
            ir[int(rate*(delay+ms+side*3)*.001)]+=gain
        room=np.fft.irfft(spectrum*np.fft.rfft(ir,n),n)[:length]
        room*=wet*np.linalg.norm(dry)/max(1e-8,np.linalg.norm(room))
        room[:len(dry)]+=dry
        stereo.append(room)
    x=np.column_stack(stereo)
    x[-2205:]*=np.linspace(1,0,2205)[:,None]
    x*=min(.89/abs(x).max(),.15/np.sqrt(np.mean(x[:len(dry)]**2)))
    return pcm(x)

def prepare(name, path, ffmpeg, speech):
    raw = subprocess.check_output([ffmpeg,'-v','error','-nostdin','-i',str(path),'-vn',
                                   '-ar',str(rate),'-ac','1','-f','f32le','-'])
    x = np.frombuffer(raw,'<f4').astype(float)
    if len(x)<rate//10 or not np.isfinite(x).all() or np.max(abs(x))<.001:
        raise ValueError(f'Bad audio for {name}')
    x -= np.mean(x)
    if name=='Recall':
        # Reversed glass resonance rises through the channel instead of
        # finishing midway. A quiet forward layer keeps the opening audible.
        if len(x)<7.9*rate: raise ValueError("Recall needs an eight second take")
        t=np.linspace(0,1,len(x))
        x=.38*x+np.interp(1-.77*t,t,x)*(.32+.92*t)
        # Octave and fifth reflections open up towards the end of the channel.
        bright=np.interp((t*2)%1,t,x)
        x+=bright*.27*np.sin(2*np.pi*t)**2
        x[:441]*=np.linspace(0,1,441)
        x[-11025:]*=np.linspace(1,0,11025)
    elif name in loops:
        if len(x)<10*rate: raise ValueError(f'Short loop for {name}')
        # Blend the last phrase into the first without changing pitch.
        n = int(rate*(2.5 if loops[name]=='Music' else .18))
        theta = np.linspace(0,np.pi/2,n)
        x[:n] = np.cos(theta)*x[-n:] + np.sin(theta)*x[:n]
        x = x[:-n]
    else:
        start = np.flatnonzero(abs(x)>.018*max(abs(x)))[0]
        x = x[max(0,start-220):]
        if not speech:
            long = name in ('Win','Loss','Spawn','TowerFall','Rupture','Dredge','Drake','Recall')
            short = name.endswith('Strike') or name in ('Swing','Spade','Hit','Clout','Bolt','Coin','CoinAlt')
            limit = int(rate*(3.2 if long else .42 if short else 1.24))
            if len(x)>limit:
                x = x[:limit]
                n = min(rate//5,limit//3)
                x[-n:] *= np.linspace(1,0,n)**2
        x[:44] *= np.linspace(0,1,44)
        x[-220:] *= np.linspace(1,0,220)
    if speech:
        return voice_mix(name,x,ffmpeg)
    # Preserve attack transients. Don't amplify silence between notes.
    x *= min(.88/np.max(abs(x)),.158/np.sqrt(np.mean(x*x)))
    return pcm(x)

def pcm(x):
    data = io.BytesIO()
    with wave.open(data,'wb') as w:
        w.setparams((x.shape[1] if x.ndim==2 else 1,2,rate,0,'NONE',''))
        w.writeframes((x*32767).astype('<i2').tobytes())
    return data.getvalue()

# Layers are (source, start ms, speed, level, length ms, optional source offset ms).
# Always rebuild from the original takes so a reimport cannot stack processing.
mixes = {
    'RecallArrival': [('Landing',0,1.36,.38,510),('Ward',0,.73,.19,690),
                      ('RecallArrival',45,.49,.095,740,69),
                      ('binlidE',15,1.03,.45,940,24),('binlidE',84,1.55,.39,610,24),
                      ('binlidE',166,2.06,.29,462,26)],
    'Bought': [('Sold',0,.88,.32,75),('binlidE',6,1.9,.45,330,19),('binlidE',83,2.85,.39,325,18),
               ('Ready',44,1.56,.27,385),('Block',12,1.45,.17,216,42)],
    'Forge': [('binlidStrike',0,1.34,.35,180),('Coin',0,.82,.22,98),
              ('Ready',90,1.22,.28,491),('binlidE',0,1.5,.52,450,15),('binlidE',66,2.25,.45,390),('binlidE',136,3,.38,410)],
    'Sold': [('CoinAlt',0,.86,.3,100),('binlidE',0,2.4,.48,200),('binlidE',68,1.6,.52,255)],
    'Cancel': [('seerStrike',0,.9,.42,86),('binlidE',4,1.05,.33,160)],
    'Coin': [('Coin',0,1,.35,68),('binlidE',0,2.6,.55,180)],
    'CoinAlt': [('CoinAlt',0,1,.34,62),('binlidE',0,2.9,.5,180)],
    'Purse': [('Purse',0,.9,.32,122),('binlidE',0,2,.5,240),('binlidE',60,3,.35,200)],
    'Reward': [('Reward',0,.9,.25,113),('binlidE',0,1.6,.55,335),('binlidE',90,2.4,.4,300)],
    'Swing': [('Mortar',0,1.6,.38,141,5),('pylonStrike',0,.45,.21,155),('hedgeQ',10,.78,.22,140)],
    'Hit': [('binlidStrike',0,1.4,.6,120),('Spade',0,.7,.25,92)],
    'Clout': [('forkliftStrike',0,1.25,.68,160),('hedgeQ',0,.78,.25,128)],
    'badgerStrike': [('binlidStrike',0,.93,.72,177),('Spade',0,.62,.32,105),('hedgeQ',0,.7,.28,140)],
    # The first jab is part of the windup. The cross and finisher follow release.
    'badgerQ': [('Spade',0,.78,.49,75),('binlidStrike',0,1.4,.68,96),
                ('hedgeQ',5,.67,.42,204),('pylonStrike',2,.38,.33,212),('forkliftStrike',48,.86,.86,220),
                ('pylonStrike',43,.55,.28,180),('badgerE',56,1.5,.36,238)],
    'Bolt': [('pylonStrike',0,.88,.42,99),('binlidQ',0,1.4,.25,105)],
    'Spade': [('binlidStrike',0,1.5,.48,112),('Spade',0,.68,.27,80)],
    'Alert': [('binlidE',0,1.4,.55,250),('binlidE',110,1.3,.5,220)],
}

def render_mix(layers,source):
    out=np.zeros(round(rate*max(delay+length for _,delay,_,_,length,*_ in layers)/1000))
    for key,delay,speed,gain,length,*offset in layers:
        x=source(key)
        start=round(rate*delay/1000)
        n=min(round(rate*length/1000),len(out)-start)
        pos=np.arange(n)*speed+(offset[0] if offset else 0)*rate/1000
        y=np.interp(pos,np.arange(len(x)),x,right=0)
        y/=max(1e-6,np.max(abs(y)))
        y[:44]*=np.linspace(0,1,44)
        y[n//3:]*=np.linspace(1,0,n-n//3)**2
        out[start:start+n]+=gain*y
    out*=min(.85/np.max(abs(out)),.14/np.sqrt(np.mean(out*out)))
    return pcm(out)

def ingest(args):
    manifest = root/'Art/ElevenLabs.json'
    takes = json.loads(manifest.read_text()) if manifest.exists() else {}
    batch=json.loads(args.batch.read_text(encoding='utf8'))
    cache={}
    def read_take(key):
        if key not in cache:
            raw=prepare(key,args.batch.parent/batch[key]['file'],args.ffmpeg,False)
            with wave.open(io.BytesIO(raw),'rb') as stream:
                cache[key]=np.frombuffer(stream.readframes(stream.getnframes()),'<i2').astype(float)
        return cache[key]
    for name,entry in batch.items():
        if not name.isidentifier() or not entry.get('generation_id'): raise ValueError(name)
        source = args.batch.parent/entry['file']
        data = (render_mix(mixes[name],read_take) if name in mixes else
                prepare(name,source,args.ffmpeg,entry.get("voice_id")))
        dest = bank/(name+'.wav')
        if name=='Recall':
            with wave.open(io.BytesIO(data),'rb') as w:
                pad=np.frombuffer(w.readframes(w.getnframes()),'<i2').astype(float)/32767
            for i,ms in enumerate((0,2050,4060,5550,6600,7300)):
                pitch=(.78,1.17,1.56,1.17,1.56,2.34)[i]
                layer=render_mix([('binlidE',0,pitch,.55,675,29),('Ward',40,.68,.18,590)],read_take)
                with wave.open(io.BytesIO(layer),'rb') as w:
                    bell=np.frombuffer(w.readframes(w.getnframes()),'<i2').astype(float)/32767
                start=round(rate*ms/1000)
                pad[start:start+len(bell)]+=bell*(.22+i*.035)
            data=pcm(pad/max(1,abs(pad).max()/.88))
        save(dest,data)
        meta = dest.with_suffix('.wav.meta')
        if not meta.exists():
            save(meta,dict(format='rm.meta',version=1,data=dict(id=guid('foley/'+name),importer='audio',
                      importerVersion=1,settings={},subAssets={})))
        takes[name] = {k:entry[k] for k in ('generation_id','model_id','voice_id','prompt') if k in entry}
        if name=='Recall': takes[name]['layers']=['Recall','binlidE','Ward']
        if name in mixes:
            takes[name]['layers'] = [layer[0] for layer in mixes[name]]
        takes[name]['file'] = str(dest.relative_to(root).as_posix())
        with wave.open(io.BytesIO(data),'rb') as w:
            takes[name]['duration'] = round(w.getnframes()/rate,3)
        print(name,takes[name]['duration'],'s')
    save(manifest,takes)

def passive_impact():
    # Isolate the initial body of the ElevenLabs tower impact. Leave the
    # high frequencies to the champion weapon and cut the rubble tail.
    with wave.open(str(bank/'TowerHit.wav'),'rb') as src:
        assert (src.getframerate(),src.getnchannels(),src.getsampwidth()) == (rate,1,2)
        x=np.frombuffer(src.readframes(round(.175*rate)),'<i2').astype(float)
    def smooth(ms):
        window=np.hanning(round(ms*rate/1000))
        return np.convolve(x,window/window.sum(),mode='same')
    body=smooth(3.5)-smooth(27)
    body[:88]*=np.linspace(0,1,88)
    body[1300:]*=np.linspace(1,0,len(body)-1300)**2
    body*=min(.85/np.max(abs(body)),.18/np.sqrt(np.mean(body*body)))
    save(bank/'Passive.wav',pcm(body))
    meta=bank/'Passive.wav.meta'
    if not meta.exists():
        save(meta,dict(format='rm.meta',version=1,data=dict(id=guid('foley/Passive'),importer='audio',
                  importerVersion=1,settings={},subAssets={})))

def install():
    passive_impact()
    path = root/'Scenes/HighStreet.rmscene'
    scene = json.loads(path.read_text())
    objects = scene['data']['objects']
    index = {o['id']:o for o in objects}
    lines = [line for line in Path(__file__).read_text().splitlines()[:8]]
    lines = [line.replace('#','--',1).replace('Art/soundscape.py','Scripts/Lua/SoundRefs.lua')
             .replace('Import ElevenLabs takes and register High Street sound sources.',
                      'Generated High Street sound and source identifiers.') for line in lines]
    lines += ['', 'return {']
    manifest=json.loads((root/'Art/ElevenLabs.json').read_text())
    for meta in sorted(bank.glob('*.wav.meta')):
        name = meta.name[:-9]
        sound = json.loads(meta.read_text())['data']['id']
        uid = guid('actor/Foley '+name)
        if uid not in index:
            obj = dict(id=uid,parent=None,components=dict(Metadata=dict(name='Foley '+name,active=True),
                       Transform=dict(position=[0,0,0],rotation=[0,0,0,1],scale=[1,1,1]),AudioSource={}))
            objects.append(obj)
            index[uid] = obj
        source = index[uid]['components']['AudioSource']
        source.update(sound=sound,volume=0. if name in loops else 1.,pitch=1.,loop=name in loops,
                      playOnStart=False,spatial=False,minDistance=1.,maxDistance=25.,bus=loops.get(name,'Effects'))
        lines.append(f'    {name}="{sound}",')
        if manifest.get(name,{}).get('voice_id'):
            source.update(volume=.59,bus='Voice')
            lines.append(f'    {name}Source="{uid}",')
        if name in loops or name=='Recall': lines.append(f'    {name}Source="{uid}",')
    lines.append('    duration={')
    for name,take in sorted(manifest.items()):
        if take.get("voice_id"):
            lines.append(f'        {name}={take["duration"]},')
    lines += ['    },','    tail={']
    for name,take in sorted(manifest.items()):
        if take.get("voice_id"):
            lines.append(f'        {name}={space(name)[0]*.79:.3f},')
    lines.append('    },')
    save(root/'Scripts/Lua/SoundRefs.lua', ('\n'.join(lines+['}', ''])).encode())
    save(path,scene)


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('batch',type=Path)
    cli.add_argument('--ffmpeg',default='ffmpeg')
    ingest(cli.parse_args())
    install()
