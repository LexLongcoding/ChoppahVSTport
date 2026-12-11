import test from "node:test";
import assert from "node:assert/strict";
import { importMidiFile, exportMidiFile } from "../app/site/midi.js";
import { readMidiChunk, buildBank, buildPack, parsePack, installImages, uuid } from "../app/site/chpk.js";
function track(data) {
  const n=data.length; return [0x4D,0x54,0x72,0x6B,(n>>>24)&255,(n>>>16)&255,(n>>>8)&255,n&255,...data];
}
function smf() {
  const a=track([0,0xFF,0x51,3,7,0xA1,0x20,0,0x90,60,100,0x83,0x60,0x80,60,0,0,0xFF,0x2F,0]);
  const b=track([0x81,0x70,0xC1,10,0x81,0x70,0xB1,1,64,0,0xFF,0x2F,0]);
  return Uint8Array.from([0x4D,0x54,0x68,0x64,0,0,0,6,0,1,0,2,1,0xE0,...a,...b]);
}
test("SMF format 1 imports multi-track absolute MIDI events and round-trips",()=>{
  const got=importMidiFile(smf());
  const info=readMidiChunk(got.chunk);
  assert.equal(info.tracks,2); assert.equal(info.eventCount,4); assert.equal(info.durationMs,500);
  assert.equal(info.tempoUs,500000);
  const out=exportMidiFile(got.chunk), again=importMidiFile(out);
  const a=new DataView(got.chunk.buffer), b=new DataView(again.chunk.buffer);
  assert.equal(again.eventCount,got.eventCount);
  for(let i=0;i<got.eventCount;i++) assert.equal(b.getUint32(16+i*8,true),a.getUint32(16+i*8,true));
});
test("SMPTE and format 2 files fail explicitly",()=>{
  const x=smf(); x[9]=2; assert.throws(()=>importMidiFile(x),/format 2/);
  const y=smf(); y[12]=0xE7; y[13]=0x28; assert.throws(()=>importMidiFile(y),/SMPTE/);
});

test("MIDI chunk is embedded in bank 1 only for INFO 11 devices",()=>{
  const imported=importMidiFile(smf());
  const pcm=new Float32Array(4096), slices=Array.from({length:17},(_,i)=>Math.floor(4096*i/16));
  const bank=buildBank([{name:"MIDI TEST",bpm:120,rate:22050,pcm,slices}]);
  const pack=parsePack(buildPack({meta:{id:uuid(),name:"MIDI TEST",author:"CI",theme:{},slots:[{}]},bank,midiChunk:imported.chunk}));
  const has=(img)=>{
    const v=new DataView(img.buffer,img.byteOffset,img.byteLength), n=v.getUint16(6,true);
    let at=16+168*n, count=v.getUint32(at,true); at+=4;
    for(let i=0;i<count;i++){const tag=String.fromCharCode(...img.subarray(at,at+4)),len=v.getUint32(at+4,true);if(tag==="MIDI")return true;at+=8+len+(-len&3);}
    return false;
  };
  assert.equal(has(installImages(pack,10)[0]),false);
  assert.equal(has(installImages(pack,11)[0]),true);
});
