"""each stage's whole map (last capture), both layers at the arcade's own offset, 1024 dots wide, starting 32 dots left of the first camera position"""
import sys; sys.path[:0]=['tools','study']
from fit2 import *
import inspect
src=inspect.getsource(frame_of); print(src[:3500])
c=Cap('../RiotCity-0.1-lab/build/cap/4/cap.bin')[20]; print({k:(getattr(v,'shape',None) or type(v).__name__) for k,v in c.items()})
