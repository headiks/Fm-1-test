// SPDX-License-Identifier: GPL-3.0-only
// SMF format 0/1, PPQN only. Tempo changes, running status and note events.
export function parseMidi(buf){
 const a=new Uint8Array(buf),d=new DataView(buf);let p=0;
 const need=n=>{if(p+n>a.length)throw Error('Truncated MIDI')};
 const str=()=>{need(4);return String.fromCharCode(...a.slice(p,p+=4))};
 const u32=()=>{need(4);const v=d.getUint32(p);p+=4;return v};
 const u16=()=>{need(2);const v=d.getUint16(p);p+=2;return v};
 const byte=()=>{need(1);return a[p++]};
 const vlq=()=>{let x=0;for(let i=0;i<4;i++){let b=byte();x=x*128+(b&127);if(!(b&128))return x;}throw Error('Invalid VLQ')};
 if(str()!=='MThd')throw Error('Not MIDI');let h=u32();if(h<6)throw Error('Invalid header');
 const format=u16(),tracks=u16(),ppqn=u16();if(format>1||!tracks||!ppqn||(ppqn&32768)||tracks>128)throw Error('Unsupported MIDI format');
 p=8+h;let ev=[{tick:0,tempo:500000}];
 for(let t=0;t<tracks;t++){if(str()!=='MTrk')throw Error('Invalid track');let len=u32(),end=p+len;if(end>a.length)throw Error('Truncated track');let tick=0,last=0;
 while(p<end){tick+=vlq();let s=byte();if(s<128){if(!last)throw Error('Missing running status');p--;s=last;}else if(s<240)last=s;
 if(s===255){let type=byte(),n=vlq();if(p+n>end)throw Error('Truncated meta');if(type===81&&n===3){let tempo=a[p]*65536+a[p+1]*256+a[p+2];if(tempo)ev.push({tick,tempo});}p+=n;
 }else if(s===240||s===247){let n=vlq();p+=n;last=0;}else if(s<240){let type=s&240,nt=byte(),v=type===192||type===208?0:byte();if(nt>127||v>127)throw Error('Invalid data');if(type===128||type===144)ev.push({tick,note:nt,vel:type===128?0:v,channel:s&15});}
 else throw Error('Unsupported event');if(p>end)throw Error('Track overflow');if(ev.length>100000)throw Error('Too many events');
 }}
 ev.sort((a,b)=>a.tick-b.tick);let last=0,sec=0,tempo=500000;const out=[];for(const e of ev){sec+=(e.tick-last)*tempo/ppqn/1e6;last=e.tick;if(e.tempo)tempo=e.tempo;else out.push({...e,time:sec});}return out;
}
