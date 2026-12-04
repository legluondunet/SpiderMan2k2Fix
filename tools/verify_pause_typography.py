#!/usr/bin/env python3
"""Offline verification of a proposed pause typography operand plan.
Reads original packages; modifies only a temporary bytearray in memory.
No game launch, archive output or runtime patch installation.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from inspect_pause_script import package_scripts, descriptors, instructions

RULES = {
    "position_buttons": [(614, 2.2, 2.64), (652, 2.2, 2.64)] +
        [(x, 1.2, 1.5) for x in (700,748,796,844,892,940,998,1046,1094,1142,1190,1238,1286,1334,1382,1430)],
    "kill_focus_top_level": [(x,1.2,1.5) for x in range(30,191,32)],
    "change_focus_top_level": [(x+d,a,b) for x in range(182,623,88)
        for d,a,b in ((0,1.2,1.5),(6,2.,2.2))],
    "change_focus_volume_level": [(x,1.2,1.5) for x in range(30,127,32)] +
        [(x+d,a,b) for x in range(250,515,88) for d,a,b in ((0,1.2,1.5),(6,2.,2.2))],
    "change_focus_options_level": [(x,1.2,1.5) for x in range(30,95,32)] +
        [(x+d,a,b) for x in range(222,407,92) for d,a,b in ((0,1.2,1.5),(6,2.,2.2))]
}
HASHES = {
    "position_buttons": "831b325ce1a3a06858e51b0e3ae225b8731f7f261ad07bea63c4c653d85ffe15",
    "kill_focus_top_level": "997a1251a7083dbfe741393e9acca1bbf97cec9291e1d1d8eef05a9ae45be9f9",
    "change_focus_top_level": "6f1ac4b73e360edc08f2a30d59dce8ab3d4eb3ba4759d6c5bec060a6438ebcb6",
    "change_focus_volume_level": "bcf0907a92e09610306dd5671cbb393d8466b0674e5c3881e73c7fd67455fb1e",
    "change_focus_options_level": "7d48d5c72cc037130c7ba04aa179edaf918cf0f3b274f96fbb7bf5c8a204ef88"
}
def encode(value):
    bits, = struct.unpack("<I",struct.pack("<f",value))
    return struct.pack("<HHH",0x1d01,bits>>16,bits&65535)

def verify(path):
    for name,sx,sxl in package_scripts(path):
        funcs=list(descriptors(sx,sxl))
        edits=[]
        seen=set()
        for obj,ordinal,fn,start,code,refs in funcs:
            if obj!="pause_menu" or fn not in RULES:
                continue
            if fn in seen or hashlib.sha256(code).hexdigest()!=HASHES[fn] or sxl.count(code)!=1:
                raise ValueError("unrecognized or ambiguous function: "+fn)
            seen.add(fn)
            starts={at:(op,mode) for at,op,mode,value in instructions(code)}
            for at,old,new in RULES[fn]:
                if starts.get(at)!=(29,1) or code[at:at+6]!=encode(old):
                    raise ValueError("unexpected literal: "+fn+"+"+str(at))
                edits.append((start+at,encode(new)))
        if not seen:
            continue
        if seen!=set(RULES) or len(edits)!=57 or len({at for at,_ in edits})!=57:
            raise ValueError("incomplete plan")
        modified=bytearray(sxl)
        for at,new in edits:
            modified[at:at+6]=new
        if len(modified)!=len(sxl):
            raise ValueError("changed code size")
        for obj,ordinal,fn,start,code,refs in funcs:
            candidate=bytes(modified[start:start+len(code)])
            if obj=="pause_menu" and fn in RULES:
                if [x[:3] for x in instructions(code)]!=[x[:3] for x in instructions(candidate)]:
                    raise ValueError("instruction layout changed")
            elif candidate!=code:
                raise ValueError("unexpected function change")
        changed=sum(a!=b for a,b in zip(sxl,modified))
        print(f"package={path.name} script={name} edits={len(edits)} changed_bytes={changed} candidate_sha256={hashlib.sha256(modified).hexdigest()}")
        return
    raise ValueError("no matching pause script")

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("packages",nargs="+",type=Path)
    for path in parser.parse_args().packages:
        verify(path)
