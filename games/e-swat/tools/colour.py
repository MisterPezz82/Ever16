# SPDX-License-Identifier: GPL-3.0-or-later
"""How close an arcade colour is to a console colour"""
import numpy as np
def rgb(w):
    r=((w<<1)&0x1e)|((w>>12)&1); g=((w>>3)&0x1e)|((w>>13)&1); b=((w>>7)&0x1e)|((w>>14)&1)
    return np.stack([r,g,b],-1)
LV=np.array([0,52,87,116,144,172,206,255])/255     # the console's own output levels
MD=np.array([[r,g,b] for b in range(8) for g in range(8) for r in range(8)]); MDW=np.array([(b<<9)|(g<<5)|(r<<1) for r,g,b in MD]); SCALE=np.array([1.,2.2,2.2])
def lin(c): return np.where(c<=0.04045,c/12.92,((c+0.055)/1.055)**2.4)
def lab_lin(m):
    m=m@np.array([[.4122214708,.2119034982,.0883024619],[.5363325363,.6806995451,.2817188376],[.0514459929,.1073969566,.6299787005]]); return np.cbrt(m)@np.array([[.2104542553,1.9779984951,.0259040371],[.793617785,-2.428592205,.7827717662],[-.0040720468,.4505937099,-.808675766]])
def arclab(w): return lab_lin(lin(rgb(np.asarray(w))/31*0.98))*SCALE
_ml=lab_lin(lin(LV[MD]))
