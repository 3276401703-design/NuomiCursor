#pragma once
const wchar_t* measureScript=LR"JS((()=>{
 let prev=0,active=false,frames=[],updates=[],last=0,stale=0,version=0,seen=0,started=0;
 let count=0,samples=0,start=performance.now(),rendered=0;
 window.__frameProbe=()=>{
  count++;
  if(active)rendered++;
 };
 setInterval(()=>{
  const now=performance.now();
  chrome.webview.postMessage(JSON.stringify({period:Math.round(now-start),full:count,samples}));
  count=samples=0;start=now;
 },1000);
 const orig=window.__desktopUpdate;
 window.__desktopUpdate=(...args)=>{
   const t=performance.now();
   samples++;
   if(args[4]){
    if(!active){started=t;rendered=0;frames=[];updates=[];last=prev=stale=0;active=true}
    if(last)updates.push(t-last);
    last=t;version++;
   }else if(active){
     active=false;
     const stats=a=>{
       const list=a.slice().sort((a,b)=>a-b);
       return {count:a.length,hz:Math.round(a.length*1000/(t-started)),p50:list[Math.floor(a.length*.50)],p95:list[Math.floor(a.length*.95)],over20:a.filter(v=>v>20).length};
     };
     chrome.webview.postMessage(JSON.stringify({duration:t-started,drawHz:Math.round(1000*rendered/(t-started)),raf:stats(frames),input:stats(updates),stale}));
   }
   orig(...args);
 };
 function step(t){
   if(active){
    if(prev)frames.push(t-prev);
    prev=t;
    if(version===seen)stale++;
    seen=version;
   }
   requestAnimationFrame(step)
 }
 requestAnimationFrame(step);
})())JS";
