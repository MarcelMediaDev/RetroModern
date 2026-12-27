# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/board_plates.py
#  Description: Paint the local screen artwork for the three RmlUi cabinet displays.
# ======================================================================================================================

from pathlib import Path
import struct
import zlib
import numpy as np


def save(name,values):
    path = Path(__file__).resolve().parents[1]/'Interfaces/Boards'/(name+'.png')
    def chunk(kind,data):
        return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data))
    h,w,c = values.shape
    data = np.clip(values,0,255).astype(np.uint8)
    rows = b''.join(b'\0'+row.tobytes() for row in data)
    header = struct.pack('>IIBBBBB',w,h,8,6 if c==4 else 2,0,0,0)
    tmp = path.with_suffix('.png.tmp')
    tmp.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',header)+chunk(b'IDAT',zlib.compress(rows,8))+chunk(b'IEND',b''))
    tmp.replace(path)


def plates():
    y,x = np.mgrid[:1512,:1260].astype(np.float32)
    v = y/1512
    light = np.exp(-((x-610)/611)**2)
    base = (4,14,25)+((light*.66+v*.68)*(.6+.4*(y%126)/126))[:,:,None]*(3,48,50)
    base += ((x//140+y//126)%2)[:,:,None]*(0,4,5)
    base[y%126<5] = (63,123,116)
    base[y%126<2] = (174,175,129)
    base[x%140<2] = (8,30,37)
    base[(x%140<6)&(y%126<5)] = (241,205,116)
    save("Vault",base)
    y,x = np.mgrid[:1200,:800].astype(np.float32)
    field = np.stack([np.interp(y,[0,300,640,940,1200],channel) for channel in
                      [(174,249,224,117,22),(7,23,21,15,20),(11,26,151,242,132)]],axis=-1)
    field *= (.76+.24*np.sin(np.pi*x/800)+.045*((x//134+y//134)%2))[:,:,None]
    save("Payday",field)
    y,x = np.mgrid[:500,:500].astype(np.float32)-249.5
    r = np.hypot(x,y)
    a = np.arctan2(y,x)
    for name,colour in (("red",(198,10,16)),("blue",(0,96,216))):
        shine = .65+.35*np.sin(2*a+.3)
        coin = np.zeros((500,500,4))
        coin[:,:,3] = np.clip(248-r,0,1)*255
        face = coin[:,:,:3]
        face[:] = (.71+.23*np.cos(r/65)+.23*shine)[:,:,None]*colour
        face += (.32*np.exp(-((y+102)/48)**2)+.28*np.exp(-((y-152)/60)**2))[:,:,None]*(227,165,62)
        for radius,col in [(248,(221,121,27)),(239,(255,202,62)),(223,(149,57,8)),(204,(255,186,78)),(197,(133,46,3))]:
            mask = (r<=radius)&(r>=192)
            face[mask] = (shine[mask,None]*.7+.68)*col
        face[(r>210)&(r<218)&(np.cos(82*a)>.28)] = (255,238,159)
        save(name,coin)
    y,x = np.mgrid[:1600,:1300].astype(np.float32)
    u,v = (x-650)/650,(y-800)/800
    r = np.hypot(u,v)
    phase = np.sin(15*np.arctan2(v,u)+r*4)
    light = .37+.34*np.exp(-r*r)+.095*phase+.12*phase**8+.2*((y/1600)**4)
    field = light[:,:,None]*(203,21,184)+(64,2,36)
    field[(y>1439)&(y<1521)] *= .43
    field[(abs(y-1439)<3)|(abs(y-1521)<3)] = (254,197,87)
    field[(y>1439)&(y<1521)&((x-20)%84<3)] = (237,129,57)
    save("PinkSlip",field)
    y,x = np.mgrid[:44,:70].astype(np.float32)
    arrow = np.zeros((44,70,4))
    arrow[abs(x-35)<(43-y)*.81] = (255,191,39,255)
    arrow[(abs(x-35)<(35-y)*.82)&(y>3)] = (255,255,218,255)
    save("arrow",arrow)


if __name__ == '__main__':
    plates()
