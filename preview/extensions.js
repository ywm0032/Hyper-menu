(function(root){'use strict';
const types=['HUD label','Theme','Practice preset'];
function validate(raw){
 if(!raw||typeof raw!=='object'||Array.isArray(raw)||raw.schema!==1||!types.includes(raw.kind))throw Error('Unsupported extension format');
 const text=(v,max)=>{if(typeof v!=='string'||!v.trim()||v.length>max)throw Error('Invalid text');return v.trim()};
 const name=text(raw.name,40),desc=text(raw.desc,100),kind=raw.kind;
 const p=raw.payload;if(!p||typeof p!=='object'||Array.isArray(p))throw Error('Missing settings');
 const color=v=>{if(typeof v!=='string'||!/^#[0-9a-f]{6}$/i.test(v))throw Error('Invalid colour');return v};
 let payload;
 if(kind==='Theme')payload={accent:color(p.accent)};
 else if(kind==='HUD label')payload={text:text(p.text,80),color:color(p.color)};
 else {if(typeof p.speed!=='number'||!Number.isFinite(p.speed)||p.speed<.1||p.speed>5)throw Error('Invalid practice speed');payload={speed:p.speed};}
 return {schema:1,name,desc,kind,payload};
}
function apply(raw,state){const e=validate(raw);const p=e.payload;if(e.kind==='Theme')state.accent=p.accent;else if(e.kind==='HUD label'){state.labelText=p.text;state.labelColor=p.color;}else state.speed=p.speed;return state;}
function format(pattern,stats){return String(pattern).slice(0,120).replace(/\{(attempts|resets|completions|fps)\}/g,(_,k)=>String(stats[k]??'—'));}
const api={validate,apply,format};if(typeof module!=='undefined')module.exports=api;else root.HyperExtensions=api;
})(globalThis);
