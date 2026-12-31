// Track Explorer's visible image, never paint a replacement or move the mouse.
function followShellIcon(dt){
 const icon=window.__icon;
 if(!icon||!z.down||z.button!==0){
   if(I.held){I.held=I.contact=false;I.speed=0;I.drop=J;}
   return;
 }
 if(!I.held){
   I.held=I.placed=true;
   z.drag=true;z.tapPending=false;le.active=le.armed=false;
   I.pushed=I.speed=I.load=I.stride=I.detour=I.steering=I.turnSide=0;
   I.delivered=-10;I.contact=false;I.brace=null;I.heavy=.9;
   I.startTime=I.lastMotion=J;
   I.x=icon.x;I.y=icon.y;
   I.angle=Math.hypot(z.x-z.x0,z.y-z.y0)<5?li(I.x-W.x,I.y-W.y-.9*O):li(z.x-z.x0,z.y-z.y0);
   I.pedal=0;I.effort=0;
   I.prevH=tn;js=nn=vs=0;
   I.mx=icon.x;I.my=icon.y;I.sx=I.sy=0;
   I.initialGap=Math.hypot(W.x-I.x,W.y-I.y);
 }
 const dx=icon.x-I.mx,dy=icon.y-I.my,dist=Math.hypot(dx,dy);
 I.w=icon.w;I.h=icon.h;I.x=icon.x;I.y=icon.y;
 if(dist>.1){
   const elapsed=Math.max(1/300,J-I.lastMotion);
   const blend=1-Math.exp(-elapsed*28);
   I.mx=icon.x;I.my=icon.y;
   I.sx+=(dx/elapsed-I.sx)*blend;I.sy+=(dy/elapsed-I.sy)*blend;
   I.speed=Math.min(1450,Math.hypot(I.sx,I.sy));
   I.lastMotion=J;I.pushed+=dist;
   if(I.speed>12)I.angle+=Ue(li(I.sx,I.sy)-I.angle)*Math.min(1,elapsed*19);
   if(I.contact){
     // Transport the planted paws with the file. Body and tail retain their own inertia.
     W.x+=dx;W.y+=dy;
     I.stride+=dist;
     if(I.stride>Math.max(19,O*.9)&&I.speed>85){
       I.stride=0;
       I.trail.push({t:J,x:W.x-.89*O*F(_n),y:W.y+O*(.89-.65*Xe*zt(_n)),nx:F(tn),ny:zt(tn),side:F(xi)>0?1:-1});
     }
   }
 }else if(J-I.lastMotion>.04){
   const damping=Math.exp(-dt*22);
   I.sx*=damping;I.sy*=damping;I.speed*=damping;
 }
 // A continuous cycle independent of body displacement. The hip can be
 // stationary when the rear legs are still pushing against the load.
 const power=Math.min(1,I.speed/230);
 const demand=I.contact?.46+.54*Math.sqrt(power):0;
 I.effort+=(demand-I.effort)*(1-Math.exp(-dt*17));
 I.pedal+=dt*(1.36+2.85*Math.sqrt(power));
 I.heavy=Math.max(I.heavy,Math.min(1,I.speed/240));
}
// The original approach solver runs first. Close the last gap with a damped
// chase, then use the original two-paw target and walking cycle.
function placeBesideIcon(dt){
 const p=Rl(tn),elapsed=J-I.startTime;
 const reach=.12+Math.min(.16,I.initialGap/2600);
 const gap=Math.hypot(p.x-W.x,p.y-W.y);
 if(!I.contact&&((elapsed>.08&&gap<.35*O)||elapsed>=reach)){
   I.contact=true;I.hit=J;I.stride=0;
 }
 const strength=I.contact?90:10+32*Math.min(1,elapsed/reach);
 const mix=1-Math.exp(-dt*strength);
 W.x+=(p.x-W.x)*mix;W.y+=(p.y-W.y)*mix;
 W.vx*=1-mix;W.vy*=1-mix;
}

// Rear paws alternate a planted push and a lifted recovery. Front paw
// placement stays with the original model's file contact solver.
function desktopHindPaw(paw,heading,side,weight){
 const phase=(I.pedal+(side<0?.5:0))%1;
 const planted=phase<.56;
 const t=planted?phase/.56:(phase-.56)/.44;
 const travel=planted?1-2*t:2*t*t*(3-2*t)-1;
 const lift=planted?0:Math.sin(Math.PI*t)**2;
 const effort=I.effort;
 const reach=.38+.34*effort;
 const toe=Ct(heading,-.91+travel*reach,-.87+lift*(.25+.23*effort));
 toe.add(ne(heading,side*(.38+.075*lift)));
 paw.lerp(toe,weight);
}

