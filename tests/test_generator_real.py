"""Independent pointwise waveform and load-current checks for generated decks."""
import math
import pathlib
import shutil
import sys
import tempfile
from test_components_real import run, require, vector, read_raw

def expected(shape, t, frequency, amplitude, offset, duty):
    phase = (t*frequency) % 1
    if shape == "sine":
        return offset + amplitude*math.sin(2*math.pi*t*frequency)
    if shape == "triangle":
        return offset + amplitude*(1-4*abs(phase-.5))
    edge = .001
    if phase < edge:
        return offset-amplitude+2*amplitude*phase/edge
    if phase < duty:
        return offset+amplitude
    if phase < duty+edge:
        return offset+amplitude-2*amplitude*(phase-duty)/edge
    return offset-amplitude

def main():
    generator=str(pathlib.Path(sys.argv[1]).resolve(strict=True))
    core=str(pathlib.Path(sys.argv[2]).resolve(strict=True))
    engine=shutil.which(sys.argv[3])
    require(engine is not None,"engine missing")
    engine=str(pathlib.Path(engine).resolve(strict=True))
    cases=[("sine","sine",1000,2,0,.5,5),("square","square",1000,2,0,.5,5),
           ("triangle","triangle",1000,2,0,.5,2),("square_custom","square",250,1.5,2,.3,3)]
    with tempfile.TemporaryDirectory() as tmp:
        root=pathlib.Path(tmp)
        run([generator,str(root)])
        for name,shape,f,a,o,d,cycles in cases:
            folder=root/name
            folder.mkdir()
            deck=folder/"input.cir"
            shutil.copyfile(root/(name+".cir"),deck)
            run([core,engine,str(deck)],folder)
            result=read_raw(folder/"result.raw")
            require(result["analysis"]=="transient",name+" analysis")
            ts=vector(result,"time")
            ys=vector(result,"v(out)")
            current_name=next((v["name"].lower() for v in result["vectors"] if v["name"].lower() in ("i(v1)","v1#branch")),None)
            require(current_name is not None,"source current missing")
            currents=vector(result,current_name)
            require(len(ts)>=cycles*950 and len(ts)==len(ys)==len(currents),name+" shape")
            require(ts[0]>=0 and ts[0]<=1/f/1000 and abs(ts[-1]-cycles/f)<1e-9,name+" coverage")
            require(all(0<b-a<=1/f/1000*1.001 for a,b in zip(ts,ts[1:])),name+" step size")
            errors=[abs(y-expected(shape,t,f,a,o,d)) for t,y in zip(ts,ys)]
            err=max(errors)
            require(err<=a*.002,f"{name}: max waveform error {err}")
            load_err=max(abs(i+y/1000) for i,y in zip(currents,ys))
            require(load_err<=1e-9,f"{name}: load KCL {load_err}")
            require(abs(max(ys)-(o+a))<=a*.002 and abs(min(ys)-(o-a))<=a*.002,name+" peaks")
            print(f"Generator {name}: {len(ts)} samples, max voltage error {err:.12g} V; load KCL error {load_err:.12g} A",flush=True)

if __name__=="__main__":
    main()
