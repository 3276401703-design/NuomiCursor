$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$page=Get-Content ../assets/pet.html -Raw -Encoding UTF8
$bridge=(Get-Content bridge.html -Raw -Encoding UTF8) -split '<script>',2
function Replace-Once([string]$needle,[string]$replacement){
 if($script:page.IndexOf($needle) -lt 0 -or $script:page.IndexOf($needle) -ne $script:page.LastIndexOf($needle)){throw "HTML mismatch $needle"}
 $script:page=$script:page.Replace($needle,$replacement)
}
Replace-Once '</head>' ($bridge[0]+'</head>')
Replace-Once '</body>' ('<script>'+$bridge[1]+'</body>')
Replace-Once '<option value="80">' '<option value="80" selected>'
Replace-Once '<option value="290" selected>' '<option value="290">'
# Draw neither a virtual folder nor a duplicate of the native cursor.
Replace-Once 'l&&W_()' 'void 0'
Replace-Once 'I.held=n.button===0&&vt(I.x-z.x)<=I.w*.55&&vt(I.y-z.y)<=I.h*.55' 'I.held=false'
Replace-Once 'h=()=>{if(E.save(),E.translate(i,s),n.live)' 'h=()=>{if(window.__systemYarn)return;if(E.save(),E.translate(i,s),n.live)'
Replace-Once 'function nf(n){' 'window.__petState=()=>[+Oe("#size").value,I.held,z.drag,I.contact,Math.round(I.pushed||0),Math.round(I.x),Math.round(I.y),Math.round(W.x),Math.round(W.y),+tn.toFixed(2),+I.angle.toFixed(2),+nn.toFixed(2),+I.pace.toFixed(2),+I.strain.toFixed(2)];function nf(n){'
$follow=Get-Content follow.js -Raw -Encoding UTF8
Replace-Once 'function z_(n){' ($follow+"window.__icon=null;function z_(n){followShellIcon(n);")
# Remove simulated object physics. The native drag image supplies the pose target.
function Remove-Section([string]$start,[string]$finish,[string]$body){
 $left=$script:page.IndexOf($start)
 $right=$script:page.IndexOf($finish,$left)
 if($left -lt 0 -or $right -lt $left -or ($right-$left) -gt 2500){throw "HTML mismatch $start"}
 Replace-Once $script:page.Substring($left,$right-$left) $body
}
Remove-Section 'if(u){let ft=z.x-I.x' 'let P=Ae(z.x-W.x' ''
Remove-Section 'u&&I.contact){let ft=Rl(' 'I.prevH=tn;let se=' 'false){}'
Replace-Once 'let yt=u&&!I.contact?P_():null' 'let yt=u&&!I.contact&&J-I.startTime<.08?P_():null'
Replace-Once 'let Qt=(se-W.x)/O-qt' 'if(u)placeBesideIcon(n);let Qt=(se-W.x)/O-qt'
# Use the lagging DWM image speed for load and leg cadence.
Replace-Once 'Ze=u&&I.contact?$(Ae(z.x-I.x,z.y-I.y)/O,1.56,4.16):0' 'Ze=u&&I.contact?$(I.speed,16,240):0'
Replace-Once 'I.pace=ht(I.pace,wt,s(16))' 'I.pace=ht(I.pace,u?Math.max(wt,Math.min(5.6,I.speed/58)):wt,s(19))'
Replace-Once 's(u?Ce>nn?15:19:Ce>nn?21:26)' 's(u?Ce>nn?31:19:Ce>nn?21:26)'
Replace-Once '13*Math.tanh(Pe*1.72)' '21*Math.tanh(Pe*1.72)'
Replace-Once 'Lt=u?n*1.48' 'Lt=u?n*2.25'
Replace-Once 'let Wn=Xt&&n.live?$(u,.015,.25)' 'if(!Xt&&n.live&&I.held&&I.contact)desktopHindPaw($t,i,tt,ge);let Wn=Xt&&n.live?$(u,.015,.25)'
Replace-Once 'let he=n.push||0,Le=n.drive||0' 'if(n.live&&I.held&&I.contact){const pushBeat=I.pedal*te;ct.y+=ge*(.055-.085*Math.cos(2*pushBeat));ct.add(ne(i,.09*ge*Math.sin(pushBeat)));Ft.y-=.043*ge*Math.cos(2*pushBeat-.55)}let he=n.push||0,Le=n.drive||0'
Replace-Once 'e.drive=nn*I.load' 'e.drive=nn*Math.max(I.load,u?I.effort*.65:0)'
Replace-Once 'function nf(n){let t=rh?ye(.06,' 'function nf(n){if(window.__desktopPaused){requestAnimationFrame(nf);return}window.__frameProbe?.(n);let t=rh?ye(.06,'
[IO.File]::WriteAllText("$PSScriptRoot/desktop.html",$page)
