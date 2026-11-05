#!/usr/bin/env python3
"""Rebuild independent synthetic AA1 facts from pinned PCSX2 SW functions.

The reference is a separate private GPL-3.0+ test process. No PCSX2 source
is linked into the product. The wrapper and synthetic inputs are original.
"""
from pathlib import Path
import argparse
import gzip
import hashlib
import io
import json
import os
import platform
import random
import signal
import subprocess
import tarfile
import time
import urllib.request

ROOT = Path(__file__).resolve().parents[1]
REVISION = "1ccd6a8dc3574771c138849039d71951a3a1c175"
ARCHIVE_SHA256 = "930941093d1e5d5816a8f2a1cfe9ffbd04ee6291bc71160c17754d07f554f1d7"


def build(work, source):
    w=work;src=source;r=src/'pcsx2/GS/Renderers/SW/GSRasterizer.cpp';text=r.read_text();records=[]
    def section(a,b,start=0):
     i=text.index(a,start);j=text.index(b,i);s=text[i:j];records.append({'begin':a.splitlines()[0],'sha256':hashlib.sha256(s.encode()).hexdigest()});return s
    helpers=section('static void __fi AddScanlineInfo','bool GSRasterizer::IsOneOfMyScanlines')
    edges=section('// Note: this should only be used for the edge drawing functions.','void GSRasterizer::DrawLine')
    ysort=section('static const u8 s_ysort','#if _M_SSE >= 0x501',text.index('void GSRasterizer::DrawLine'))
    scalar_at=text.index('#else\n\nvoid GSRasterizer::DrawTriangle',text.index('static const u8 s_ysort'))
    triangle=section('void GSRasterizer::DrawTriangle','#endif',scalar_at)
    addscan=section('void GSRasterizer::AddScanline','void GSRasterizer::Flush')
    tables=text[text.index('#define INIT4'):];records.append({'begin':'dispatch tables','sha256':hashlib.sha256(tables.encode()).hexdigest()})
    prefix=r'''
    #include "GS/Renderers/SW/GSVertexSW.h"
    #include <cmath>
    #include <cstdio>
    #include <cstdlib>
    #include <iostream>
    #include <vector>
    struct Point { int x,y,cov; bool edge; GSVertexSW value; };
    class GSRasterizer {
    public:
     struct Global { struct { int zpsm=0; } sel; } global;
     struct { Global* gd; } m_local{&global};
     GSVertexSW storage[8192]; struct { GSVertexSW* buff; int count; } m_edge{storage,0};
     int m_primcount=0,m_threads=1,m_thread_height=0;
     GSVector4i m_scissor{0,0,64,64};
     GSVector4 m_fscissor_x{0.0f,64.0f,0.0f,64.0f},m_fscissor_y{0.0f,64.0f,0.0f,64.0f};
     std::vector<Point> points;
     bool HasEdge() const { return true; }
     bool IsOneOfMyScanlines(int) const { return true; }
     int FindMyNextScanline(int top) const { return top; }
     template<bool,bool,bool,bool,bool> void DrawEdgeTriangle(const GSVertexSW&,const GSVertexSW&,const GSVertexSW&,const GSVector4i&,const GSVector4i&);
     template<bool,bool,bool,bool> void DrawEdgeLine(const GSVertexSW&,const GSVertexSW&,const GSVertexSW&);
     void DrawEdgeTriangle(const GSVertexSW&,const GSVertexSW&,const GSVertexSW&,const GSVector4i&,const GSVector4i&,bool);
     void DrawEdgeLine(const GSVertexSW&,const GSVertexSW&,const GSVertexSW&,bool);
     void DrawTriangle(const GSVertexSW*,const u16*);
     void DrawTriangleSection(int,int,GSVertexSW&,const GSVertexSW&,const GSVertexSW&,const GSVector4&);
     void AddScanline(GSVertexSW*,int,int,int,const GSVertexSW&);
     using DrawEdgeTrianglePtr=void(GSRasterizer::*)(const GSVertexSW&,const GSVertexSW&,const GSVertexSW&,const GSVector4i&,const GSVector4i&);
     using DrawEdgeLinePtr=void(GSRasterizer::*)(const GSVertexSW&,const GSVertexSW&,const GSVertexSW&);
     static const DrawEdgeTrianglePtr m_draw_edge_triangle[2][2][2][2][2];
     static const DrawEdgeLinePtr m_draw_edge_line[2][2][2][2];
     void Flush(const GSVertexSW*, const u16*, const GSVertexSW& dscan,bool edge=false) {
      for(int i=0;i<m_edge.count;++i){
       auto& s=storage[i]; int n=s._pad.I32[0],x=s._pad.I32[1],y=s._pad.I32[2];
       for(int j=0;j<n;++j) points.push_back({x+j,y,edge?int((s.p.U32[0]&65535)>>9):128,edge,s+dscan*GSVector4(float(j))});
      }
      m_edge.count=0;
     }
    };
    '''
    main=r'''
    void pxOnAssertFail(const char* f,int l,const char*,const char* m) { std::fprintf(stderr,"assert %s:%d %s\n",f,l,m); std::abort(); }
    int main(){
     int kind; float x[3],y[3];
     while(std::cin>>kind>>x[0]>>y[0]>>x[1]>>y[1]>>x[2]>>y[2]) {
      GSRasterizer r; GSVertexSW v[3];
      for(int i=0;i<3;++i){v[i]=GSVertexSW::zero();v[i].p.x=x[i];v[i].p.y=y[i];v[i].p.F64[1]=100.0+20*i;v[i].c=GSVector4(float(20+40*i)*128,80.0f*128,120.0f*128,128.0f*128);v[i].t=GSVector4(float(16*i),float(32*i),1.0f,255.0f*128);}
      const u16 index[3]{0,1,2};
      if(kind==2) r.DrawTriangle(v,index);
      else {r.DrawEdgeLine(v[0],v[1],v[1]-v[0],true);r.Flush(v,index,GSVertexSW::zero(),true);}
      std::printf("[");bool first=true;
      for(auto& p:r.points){if(!first)std::printf(",");first=false;std::printf("[%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g]",p.x,p.y,p.cov,int(p.edge),p.value.c.r/128,p.value.c.g/128,p.value.c.b/128,p.value.c.a/128,p.value.p.F64[1],p.value.t.x,p.value.t.y,p.value.t.z);}
      std::puts("]");
     }
    }
    '''
    unit=w/'pcsx2-aa1-oracle.cpp';unit.write_text(prefix+helpers+edges+ysort+triangle+addscan+tables+main)
    (w/'oracle-extraction.json').write_text(json.dumps({'revision':'1ccd6a8dc3574771c138849039d71951a3a1c175','upstream_file_sha256':hashlib.sha256(text.encode()).hexdigest(),'unmodified_function_spans':records,'harness':'Captures upstream rasterizer fragments before pixel shading; no console BIOS or game inputs'},indent=2))
    cmd=['clang++','-std=c++20','-O2','-DNDEBUG','-I'+str(src),'-I'+str(src/'pcsx2'),str(unit),str(src/'pcsx2/GS/GSVector.cpp'),'-o',str(w/'pcsx2-aa1-oracle')]
    if platform.machine().lower() in ('x86_64', 'amd64'): cmd.insert(1, '-msse4.1')
    with (w/'oracle-build.log').open('wb') as log:
     child=subprocess.Popen(cmd,stdout=log,stderr=log,start_new_session=True)
     try:child.wait(timeout=45)
     except subprocess.TimeoutExpired:os.killpg(child.pid,signal.SIGKILL);child.wait()
    print('build exit',child.returncode,flush=True)
    if child.returncode:print((w/'oracle-build.log').read_text()[-5000:]);raise SystemExit(1)
    p=subprocess.run([str(w/'pcsx2-aa1-oracle')],input='2 8.25 8.25 24.5 10.75 14.25 22.5\n1 8.25 8.25 24.5 10.75 0 0\n',capture_output=True,text=True,timeout=5);print('probe exit',p.returncode,'fragments',[len(json.loads(s)) for s in p.stdout.splitlines()]);(w/'oracle-probe.jsonl').write_text(p.stdout)
    return w / 'pcsx2-aa1-oracle'


def inputs():
    rng = random.Random(0xAA1)
    result = []
    for kind in (1, 2):
        for i in range(800):
            points = [(rng.randrange(64, 512) / 16, rng.randrange(64, 512) / 16) for _ in range(3)]
            if i < 32:
                points = [(8 + (i % 16) / 16, 8), (8 + (i % 16) / 16, 28), (20, 16)]
            if 32 <= i < 64:
                points = [(8, 8 + (i % 16) / 16), (28, 8 + (i % 16) / 16), (16, 24)]
            result.append([kind, *[v for point in points for v in point]])
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--update-fixtures", action="store_true", help="Replace only the synthetic reference facts after rebuilding")
    args = parser.parse_args()
    cache = ROOT / ".work/aa1-reference"
    cache.mkdir(parents=True, exist_ok=True)
    archive = cache / f"pcsx2-{REVISION}.tar.gz"
    if not archive.exists():
        url = f"https://codeload.github.com/PCSX2/pcsx2/tar.gz/{REVISION}"
        request = urllib.request.Request(url, headers={"User-Agent": "PS2-Reloaded-AA1-reference"})
        raw = urllib.request.urlopen(request, timeout=30).read()
        assert hashlib.sha256(raw).hexdigest() == ARCHIVE_SHA256, "Reference archive hash differs"
        archive.write_bytes(raw)
    assert hashlib.sha256(archive.read_bytes()).hexdigest() == ARCHIVE_SHA256
    work = cache / f"run-{time.time_ns()}"
    source = work / "source"
    source.mkdir(parents=True)
    with tarfile.open(archive, "r:gz") as packed:
        prefix = f"pcsx2-{REVISION}/"
        for member in packed:
            assert member.name.startswith(prefix.rstrip("/"))
            if not member.name.startswith(prefix):
                continue
            member.name = member.name[len(prefix):]
            if member.name:
                packed.extract(member, source, filter="data")
    executable = build(work, source)
    cases = inputs()
    command = "".join(" ".join(map(str, row)) + "\n" for row in cases)
    reference = subprocess.run([str(executable)], input=command, capture_output=True, text=True,
                               env={**os.environ, "LC_ALL": "C"}, timeout=20)
    assert reference.returncode == 0, reference.stderr[-2000:]
    fragments = [json.loads(line) for line in reference.stdout.splitlines()]
    assert len(fragments) == len(cases)
    lines = [str(len(cases))]
    count = 0
    for row, events in zip(cases, fragments):
        edges = [e[:3] for e in events if e[3]]
        count += len(edges)
        lines.append(" ".join(map(str, [*row, len(edges), *[v for edge in edges for v in edge]])))
    geometry = "\n".join(lines) + "\n"
    pixel_facts = {"inputs": cases, "fragments": fragments}
    destination = ROOT / "tests/fixtures"
    if args.update_fixtures:
        (destination / "aa1-reference.txt").write_text(geometry)
        output = io.BytesIO()
        with gzip.GzipFile(fileobj=output, mode="wb", mtime=0) as zipped:
            zipped.write(json.dumps(pixel_facts, separators=(",", ":")).encode())
        payload = output.getvalue()
        (destination / "aa1-fragments.json.gz").write_bytes(payload)
        metadata = json.loads((work / "oracle-extraction.json").read_text())
        metadata.update({"revision": REVISION, "archive_sha256": ARCHIVE_SHA256,
                         "fixture": "aa1-reference.txt", "fixture_sha256": hashlib.sha256(geometry.encode()).hexdigest(),
                         "fragments_fixture": "aa1-fragments.json.gz", "fragments_sha256": hashlib.sha256(payload).hexdigest(),
                         "cases": len(cases), "edge_fragments": count, "inputs": "original synthetic coordinates, seed 0xAA1; no game data",
                         "scope": "Rasterizer fragments before shading; no PS2 hardware certification",
                         "pixel_validation": "Reference geometry plus documented GS alpha/blend/depth rules, not full PCSX2 pixel shader execution"})
        (destination / "aa1-reference.json").write_text(json.dumps(metadata, indent=2) + "\n")
    else:
        assert (destination / "aa1-reference.txt").read_text() == geometry, "Geometry facts differ"
        existing = json.loads(gzip.decompress((destination / "aa1-fragments.json.gz").read_bytes()))
        assert existing == pixel_facts, "Fragment facts differ"
    print(json.dumps({"cases": len(cases), "edge_fragments": count, "reference_revision": REVISION,
                      "updated": args.update_fixtures, "result": "passed", "work": str(work)}))


if __name__ == "__main__":
    main()
