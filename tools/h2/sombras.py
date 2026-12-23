# sombras.py <carpeta con los .fs originales> <salida.html>: pagina que compara (WebGL) los shaders de sombras.h con los del juego, con valores al azar
import sys, re, json, subprocess, tempfile, os
src = '#include <stdio.h>\n#include "tools/comun/sombras.h"\nint main(void) { for (int i = 0; i < 3; i++) { fputs(SOMBRAS[i].nombre, stdout); putchar(1); fputs(SOMBRAS[i].fs, stdout); putchar(2); } return 0; }\n'
d = tempfile.mkdtemp(); open(d + '/a.c', 'w').write(src); subprocess.check_call(['gcc', '-I.', d + '/a.c', '-o', d + '/a.exe'])
new = dict(x.split('\x01') for x in subprocess.check_output([d + '/a.exe']).decode().replace('\r', '').split('\x02') if x)
def full(n):
    t = open(f'{sys.argv[1]}/{n}.fs', encoding='latin1').read(); return 'precision highp float;\nuniform sampler2D gm_BaseTexture;\n' + t[t.index('varying'):].rstrip('\0')
J = json.dumps([[n, full(n), 'precision highp float;\n#define half float\n#define half3 vec3\n#define half4 vec4\n' + f.replace('precision highp float;\n', '')] for n, f in new.items()])
open(sys.argv[2], 'w').write('<title>sombras</title><pre id=o></pre><script>const S=' + J + r''';
const G=64,c=document.createElement('canvas');c.width=c.height=G;const g=c.getContext('webgl',{alpha:true,premultipliedAlpha:false,preserveDrawingBuffer:true});
const VS='precision highp float;attribute vec2 p;varying vec2 v_vTexcoord;varying vec4 v_vColour;varying vec2 v_vPosition;varying vec2 fae_uv;varying vec2 fae_d;uniform vec2 set_pos;uniform vec2 org;void main(){gl_Position=vec4(p*2.0-1.0,0,1);v_vTexcoord=p;fae_uv=p;v_vColour=vec4(1);v_vPosition=org+p*64.0;fae_d=v_vPosition-set_pos;}';
function sh(t,s){const x=g.createShader(t);g.shaderSource(x,s);g.compileShader(x);if(!g.getShaderParameter(x,g.COMPILE_STATUS))throw g.getShaderInfoLog(x);return x}
function pr(f){const p=g.createProgram();g.attachShader(p,sh(g.VERTEX_SHADER,VS));g.attachShader(p,sh(g.FRAGMENT_SHADER,f));g.bindAttribLocation(p,0,'p');g.linkProgram(p);if(!g.getProgramParameter(p,g.LINK_STATUS))throw g.getProgramInfoLog(p);return p}
g.bindBuffer(g.ARRAY_BUFFER,g.createBuffer());g.bufferData(g.ARRAY_BUFFER,new Float32Array([0,0,1,0,0,1,1,1]),g.STATIC_DRAW);g.enableVertexAttribArray(0);g.vertexAttribPointer(0,2,g.FLOAT,false,0,0);
let out='';const R=Math.random;
try{for(const [n,a,b] of S){const P=[pr(a),pr(b)];let max=0,mal=0,tot=0,vis=0;
for(let it=0;it<1500;it++){const T=new Uint8Array(G*G*4);for(let i=0;i<G*G;i++){const k=R();if(k<.1)T.set([0,255,0,R()<.5?0:128],i*4);else if(k<.2)T.set([255,0,0,R()<.5?0:128],i*4);else T.set([R()*256,R()*256,R()*256,k<.4?0:k<.5?R()*256:255],i*4)}
g.bindTexture(g.TEXTURE_2D,g.createTexture());g.pixelStorei(g.UNPACK_PREMULTIPLY_ALPHA_WEBGL,false);g.texImage2D(g.TEXTURE_2D,0,g.RGBA,G,G,0,g.RGBA,g.UNSIGNED_BYTE,T);g.texParameteri(g.TEXTURE_2D,g.TEXTURE_MIN_FILTER,g.NEAREST);g.texParameteri(g.TEXTURE_2D,g.TEXTURE_MAG_FILTER,g.NEAREST);
const U={},X=[];const pos=[R()*600|0,R()*400|0],org=[pos[0]-R()*64,pos[1]-R()*90+10];
for(const p of P){g.useProgram(p);const m=g.getProgramParameter(p,g.ACTIVE_UNIFORMS);for(let i=0;i<m;i++){const u=g.getActiveUniform(p,i),l=g.getUniformLocation(p,u.name);if(u.name=='gm_BaseTexture'){g.uniform1i(l,0);continue}
if(!(u.name in U))U[u.name]=u.name=='set_pos'?pos:u.name=='org'?org:u.type==g.FLOAT_VEC3?[R(),R(),R()]:u.type==g.FLOAT_VEC2?[R(),R()]:/^set_(b|a|ss)$/.test(u.name)?[R()]:[R()<.5?0:1];
const v=U[u.name];v.length==3?g.uniform3fv(l,v):v.length==2?g.uniform2fv(l,v):g.uniform1fv(l,v)}
g.viewport(0,0,G,G);g.clearColor(0,0,0,0);g.clear(g.COLOR_BUFFER_BIT);g.drawArrays(g.TRIANGLE_STRIP,0,4);const r=new Uint8Array(G*G*4);g.readPixels(0,0,G,G,g.RGBA,g.UNSIGNED_BYTE,r);X.push(r)}
for(let i=0;i<G*G;i++){tot++;const A=X[0],B=X[1];let d=Math.abs(A[i*4+3]-B[i*4+3]);if(A[i*4+3]){vis++;for(let k=0;k<3;k++)d=Math.max(d,Math.abs(A[i*4+k]-B[i*4+k]))}if(d>max)max=d;if(d>1)mal++}
g.deleteTexture(g.getParameter(g.TEXTURE_BINDING_2D))}
out+=n+': '+tot+' pixeles ('+vis+' visibles), diferencia maxima '+max+' de 255, con mas de 1: '+mal+'\n'}}catch(e){out+='ERROR '+e}
document.getElementById('o').textContent=out;</script>''')
