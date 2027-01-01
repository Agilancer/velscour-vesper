// The backgrounds that are no pictures: each is reckoned by the graphics chip as it stands (a program of its own, below) and, over that, drawn out of a few hundred
// boxes and glows. The Black Sun was the first (gfx.c); these are forty-two more, and no two of them move in the same way. scene.c lists them and calls sky_draw.
// What a Pi 3 can take: the canvas is `rows` high and spread over the screen; a program may have about 280 steps a dot at 480 rows, 370 at 420 (count them: docs/DEVELOPING.md, "A background").
// What a Pi 5 is given besides (rich(), shine.c): the screen's own rows (scene.c), every program with RICH defined before it (what stands between RI and RX below), and more of what is drawn over it (nn).
#include "ui.h"
#include "skies.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define PI2 6.2831853f
static float hash(int i) { float f = sinf((float)i * 127.1f) * 43758.547f; return f - floorf(f); }
static float hold(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float smooth(float a, float b, float v) { v = hold((v - a) / (b - a), 0, 1); return v * v * (3 - 2 * v); }
static void disc(float x, float y, float r, Col c) { box(x - r, y - r, r * 2, r * 2, r, c); }
static void halo(float x, float y, float r, Col c) { soft(x - .5f, y - .5f, 1, 1, .5f, r, c); }
static void bar(float x0, float y0, float x1, float y1, float w, Col a, Col b) { float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < .01f) return; push(); turn(atan2f(-dx, dy), x0, y0); box2(x0 - w / 2, y0, w, l, 0, a, b); pop(); }      // a line, its colour changing along it

static Tex white; static void skin(const float *a, const float *b, const float *c, Col ca, Col cb, Col cc) { if (!white.id) white = tex_from(1, 1, "\xff\xff\xff\xff"); quad4(&white, (float[8]){a[0], a[1], b[0], b[1], c[0], c[1], c[0], c[1]}, (float[8]){0}, (Col[4]){ca, cb, cc, cc}); }      // three corners
#define V2(a, b) (float[2]){a, b}

// ---- the programs. U: 0 to 1 across and down; A: seconds, the picture's width over its height, how far one has gone sideways, how bright; B, D: their own ----
#define P "vec2 p=vec2((U.x-.5)*A.y,U.y);"
#define N(uv) "texture2D(T," uv ").r"
#define END "gl_FragColor=vec4(sqrt(clamp(c,0.,1.)),1.);}"
#define H(uv) "texture2D(T," uv ",-9.).r"
#define NS(uv) "texture2D(T," uv ",sb).r"
#define RI "\n#ifdef RICH\n"
#define RE "\n#else\n"
#define RX "\n#endif\n"
static const char *const F[] = {
  // the blood moon over black water. B: its middle, its radius; what lies under the horizon is the sky once more, shaken by the ripples
  "void main(){" P "float h=.655,d=U.y-h,w=step(0.,d),z=1./(d*w+.05);float n=" N("vec2((p.x+A.z)*z*.10,z*.40+A.x*.032)") "-.5+.5*(" N("vec2((p.x+A.z)*z*.27+.4,z*.95-A.x*.021)") "-.5);vec2 q=vec2(p.x+w*n*(.015+d*.6),mix(U.y,2.*h-U.y+n*d*.5,w));"
  "vec2 v=(q-B.xy)/B.z;float r=length(v),s=sqrt(max(1.-r*r,0.)),g=max(r-1.,0.);float k=" N("v*.19/(s*.45+.62)+.31") "*.62+" N("v*.52+.74") "*.38;vec3 m=mix(vec3(.26,.008,.012),vec3(1.05,.25,.085),smoothstep(.28,.70,k))*(.26+.90*s);"
  "vec3 c=mix(vec3(.010,.005,.022),vec3(.105,.014,.030),q.y*1.35)+vec3(.62,.060,.038)*(.55*exp(-g*3.)+.25*exp(-g*14.));c=mix(c,m,smoothstep(1.,.982,r));"
  "float a=" N("vec2((q.x+A.z*.6)*.40+A.x*.0040,q.y*1.30)") "*.60+" N("vec2((q.x+A.z*.6)*1.05-A.x*.0065,q.y*3.2+.4)") "*.40,e=smoothstep(.47,.64,a);c=mix(c,vec3(.016,.007,.020)+vec3(.70,.085,.050)*exp(-g*2.2)*(1.-smoothstep(.47,.72,a)),e*.92);"
  "c*=1.-w*(.42-.9*n*step(.0,n));c+=vec3(.17,.024,.030)*exp(-abs(d)*34.)*A.w;" END,
  // the watcher. B: where it looks, how far it is open, how wide its pupil stands
  "void main(){" P "p.y-=.42;float x=p.x*1.30,k=1.-x*x,u=p.y+B.z*.335*k,l=B.z*.250*k-p.y,e=min(u,l);vec2 q=p-B.xy;vec3 c;if(e>0.){float r=length(q),a=atan(q.y,q.x)*.159155,t=r*4.25;"
  "float n=" N("vec2(a*4.,r*.9-A.x*.010)") ",m=" N("vec2(a*11.,r*.35+.3)") ";vec3 i=mix(vec3(1.25,.72,.20),vec3(.80,.035,.022),smoothstep(.30,.86,t))*(.10+2.7*n*m+.55*exp(-abs(t-.42)*9.))*smoothstep(1.,.84,t);"
  "float w=B.w*max(1.-q.y*q.y*24.,0.);i*=smoothstep(w*.86,w*1.12+.003,abs(q.x));float v=1.-abs(" N("vec2(a*5.+.2,r*.75)") "*2.-1.);vec3 s=vec3(.150,.060,.066)+vec3(.34,.012,.016)*pow(v,7.);s*=1.1-.62*t*.5;"
  "c=mix(i,s,smoothstep(.93,1.03,t));c+=vec3(.9,.8,.7)*exp(-dot(q-vec2(-.075,-.085),q-vec2(-.075,-.085))*900.);c*=smoothstep(.0,.085,e);}else{"
  "float b=(" N("p*1.7") "-" N("p*1.7+vec2(.016,.024)") ")*4.5,f=" N("p*.6+.3") ";vec3 o=vec3(.050,.018,.042)*max(.45+f+b,.12)+vec3(.62,.070,.040)*B.z*exp(e*15.)*max(.40+b*1.5,.05)+vec3(.9,.22,.10)*B.z*exp(e*110.)*.5;c=o*(1.-.55*length(p))*smoothstep(.0,-.004,e);}c*=A.w;" END,
  // the rift. B: how wide it gapes, how bright, where the lightning runs, how strong that is
  "void main(){" P "float y=U.y,f=(" N("vec2(y*.23+.13,.37)") "-.5)*.70+(" N("vec2(y*.95,.71)") "-.5)*.17+(" N("vec2(y*3.7,.21)") "-.5)*.030;float d=p.x+A.z-.10-f-(y-.5)*.22,e=abs(d)-B.x*(.004+.40*y*(1.-y)),o=max(e,0.);"
  "float g=.50*exp(-o*6.)+.9*exp(-o*48.);vec2 q=vec2((p.x+A.z)*1.05,y*1.05);float r=" N("q") ",b=(r-" N("q+vec2(sign(d)*.030,.012)") ")*5.;float r2=" N("q*2.7") ";vec3 c=vec3(.034,.026,.050)*(.35+.9*r*r2*2.)+vec3(.46,.11,1.05)*g*B.y*max(.28+b+(r2-.5)*.9,0.);"
  "vec2 s=vec2(d*2.2,y*.7);float n=" N("s+vec2(A.x*.018,-A.x*.045)") ",m=" N("s*2.3-vec2(A.x*.020,A.x*.071)") ",x=" N("vec2(d*9.,y*7.+A.x*.02)") ";vec3 i=vec3(.012,.002,.030)+vec3(.95,.17,1.45)*pow(n*m*2.3,2.6)*(.4+x)+vec3(1.15,.70,1.3)*exp(min(e,0.)*170.)+vec3(.50,.09,.85)*exp(min(e,0.)*38.);c=mix(c,i*B.y,smoothstep(.0015,-.0015,e));"
  "float j=(" N("vec2(y*.50+B.z,.5)") "-.5)*.95+(" N("vec2(y*2.9,B.z)") "-.5)*.26,k=abs(p.x+A.z-.08-j);c+=B.w*(vec3(1.2,1.05,1.5)*exp(-k*190.)+vec3(.34,.12,.72)*exp(-k*15.)*.55);c*=A.w;" END,
  // the rose window. B: its middle, its radius, how far it has turned; every ring turns against the one before it. Each pane is an arch of glass between leads
  "void main(){" P "vec2 q=p-B.xy;float r=length(q)/B.z,a=atan(q.y,q.x)*.159155;vec3 c;if(r<1.){float k=step(.16,r)+step(.47,r)+step(.79,r),n=k<.5?1.:k<1.5?8.:k<2.5?16.:32.,g=k<1.5?B.w:-B.w,lo=k<.5?-1.:k<1.5?.175:k<2.5?.485:.805,hi=k<.5?.145:k<1.5?.455:k<2.5?.775:.965;"
  "float u=a*n+g*n,s=abs(fract(u)-.5),i=mod(floor(u),n),h=fract(sin(i*12.99+k*47.3)*43.75),w=3.0*r/n-.012,x=s*6.2832*r/n,y=hi-w,t=min(w-(r>y?length(vec2(x,r-y)):x),r-lo);if(k<.5)t=.145-r;"
  "vec3 o=h<.34?vec3(1.05,.040,.050):h<.52?vec3(1.10,.50,.070):h<.78?vec3(.34,.045,.85):vec3(.050,.16,.80);if(k<.5)o=vec3(1.4,.80,.22);float l=" N("q*.50+vec2(A.x*.012,A.x*.007)") ",f=" N("q*2.6") ";c=o*(.14+2.3*l*l)*(.55+.8*f)*smoothstep(.0,.012,t)*(.70+.30*smoothstep(.0,.07,t))+vec3(.10,.045,.06)*exp(-abs(t)*160.);c*=smoothstep(1.,.985,r);}else{"
  "float z=" N("vec2(p.x*.9,U.y*.9)") "*" N("p*2.6") ";vec3 m=vec3(.040,.026,.056)*(.3+2.6*z);float b=" N("vec2(a*4.+B.w*2.,A.x*.013)") "*" N("vec2(a*11.-B.w*3.,.4)") ",v=(q.y-q.x*.75)/(length(q)+.001);vec3 j=mix(vec3(.80,.10,.10),vec3(.24,.08,.70),smoothstep(.3,.7," N("vec2(a*3.,.8)") "))*b*2.5*smoothstep(-.05,.95,v)*exp(-(r-1.)*.58);"
  "c=(m*(r<1.045?3.2:1.)+j*step(1.045,r)+vec3(.07,.025,.035)*exp((1.02-r)*5.))*smoothstep(1.,1.015,r);}c*=A.w;" END,
  // silk: three sheets of it, thin as light, their threads running with them. B: their colour, D: the colour behind. (w: a wave that costs the chip half of what a sine does)
  "float w(float x){x=abs(fract(x)*2.-1.);return x*x*(6.-4.*x)-1.;}void main(){" P "p.x+=A.z;vec3 c=D.rgb*(.10+.60*U.y*U.y);for(int j=0;j<3;j++){float i=float(j),a=p.x*(.183+.080*i)+A.x*(.016+.0055*i)+i*.31,y=.31+.13*i+.105*w(a)+.045*w(p.x*(.49-.12*i)-A.x*.026+i*.42),h=.150+.095*w(a*.7+A.x*.011+i*.64),d=U.y-y,g=d/h;"
  "float s=step(0.,d)*step(g,1.),f=" N("vec2(p.x*.22-A.x*.012+i*.3,g*(1.1+.4*i))") ",e=1.-g;c+=mix(B.rgb,D.rgb*1.5,i*.38)*(s*(.03+.60*e*e*e+.36*g*g*g+.42*f*f*(1.-.5*g))+.80*exp(-abs(d)*(d<0.?260.:120.))+.09*exp(-abs(d-h*.5)*9.));}c*=A.w;" END,
  // the drive: a road without an end toward a black sun that never sets. B: the sun's middle and radius, how far one has driven
  "void main(){" P "float h=.560,d=U.y-h;vec2 q=p-B.xy;float r=length(q)/B.z;vec3 c;if(d<0.){float a=atan(q.y,q.x)*.159155,g=max(r-1.,0.),n=" N("vec2(a*3.+A.x*.008,g*.30-A.x*.022)") "*" N("vec2(a*7.-A.x*.011,g*.6)") ";"
  "c=mix(vec3(.016,.008,.050),vec3(.40,.035,.060),pow(clamp(U.y/h,0.,1.),3.))+vec3(1.3,.50,.16)*(exp(-g*22.)+n*2.2*exp(-g*3.4))*smoothstep(.985,1.,r);float b=(q.y/B.z+.15)*7.,f=fract(b-A.x*.10),k=step(0.,b)*smoothstep(.0,.05,f-(1.-.085*b)+.10)*step(r,1.);if(r<1.)c=vec3(.006,.002,.008)+mix(vec3(1.2,.62,.16),vec3(.85,.05,.05),clamp(b*.19,0.,1.))*k;"
  "float m=h-.012-.085*" N("vec2((p.x+A.z*.35)*.34+.1,.2)") "-.035*" N("vec2((p.x+A.z*.35)*1.7,.6)") "+.045*exp(-q.x*q.x*9.);c=mix(c,vec3(.020,.007,.024),step(m,U.y));c+=vec3(.75,.12,.09)*exp(-abs(U.y-m)*230.)*.55;}else{"
  "float z=.135/(d+.0025);vec2 v=vec2((p.x+A.z*.9)*z*7.,z*4.2+B.w);vec2 w=vec2(z*.085+.018,z*z*.20+.028),e=1.-smoothstep(w*.4,w*1.5,abs(fract(v+.5)-.5));float o=max(e.x,e.y)*exp(-z*.16),x=abs((p.x+A.z*.9)*z*7.);c=vec3(.012,.005,.020)+vec3(.95,.075,.13)*o+vec3(.50,.045,.075)*exp(-d*13.)+vec3(1.1,.45,.13)*exp(-abs(p.x-B.x)*5.)*exp(-d*7.)*.42;c+=vec3(1.35,.42,.10)*(1.-smoothstep(.04,.08+z*.05,abs(x-1.)))*exp(-z*.12);}c*=A.w;" END,
  // the forge below: a crust that breaks and closes over what burns under it
  "void main(){" P "float z=1./(U.y+.30);vec2 u=vec2((p.x+A.z)*z,z*1.5+A.x*.010);float a=" N("u*.31+vec2(A.x*.0045,0.)") ",b=" N("u*.74+a*.22-vec2(0.,A.x*.0060)") ",e=" N("u*2.3") ",h=" N("u*.10+vec2(A.x*.007,.3)") ";"
  "float r=abs(a*.60+b*.40-.5),k=exp(-r*(50.-22.*h)),o=smoothstep(.655,.80,a+.14*(h-.5)),l=" N("u*1.15+vec2(A.x*.022,b*.4)") ",q=(e-" N("u*2.3+vec2(.03,.05)") ")*2.;vec3 c=vec3(.055,.034,.040)*(.30+e*1.5)*(.4+b)*(1.+q);c+=(k*(.35+1.5*h)+k*.10)*vec3(1.35,.22,.030)+pow(k,5.)*h*vec3(1.5,.62,.13)+exp(-r*9.)*h*vec3(.16,.018,.004);"
  "c=mix(c,vec3(1.30,.21,.022)*(.25+1.35*l)+vec3(.8,.40,.07)*pow(l,3.)*1.5,o);c=mix(c,vec3(.40,.050,.022),clamp(1.-U.y*2.6,0.,1.)*.75);c+=vec3(.16,.018,.010)*(1.-U.y);c*=A.w;" END,
  // the long fall, down a shaft that has no floor. B: how far one leans, how far one has turned, how deep one is
  "void main(){" P "p.y-=.43;p-=B.xy*exp(-length(p)*2.2);float r=length(p)+.0005,a=atan(p.y,p.x)*.159155+B.z,z=.20/r,v=z*7.+B.w,i=floor(v),u=a*26.+.5*mod(i,2.),j=mod(floor(u),26.);vec2 f=vec2(fract(u),fract(v)),w=vec2(.045+z*.012,.075+z*.060);"
  "float m=smoothstep(0.,w.x,min(f.x,1.-f.x))*smoothstep(0.,w.y,min(f.y,1.-f.y)),s=" N("vec2(j*.137+i*.071,i*.093)") ",g=" N("vec2(a*7.,v*.35)") ";float q=fract(v*.083333)-.5,t=abs(fract(a*5.+floor(v*.083333)*.5)-.5),k=exp(-q*q*60.)*exp(-t*t*20.),o=exp(-z*.62);"
  "vec3 c=vec3(.105,.075,.140)*(.15+1.3*s)*(.35+1.1*g)*(.18+.82*m)*o*1.3;c+=vec3(1.25,.47,.13)*k*(.35+.9*g)*(.35+.65*m)*(.35+.65*exp(-z*.38))*D.x;c+=vec3(1.5,1.0,.45)*exp(-q*q*2600.)*exp(-t*t*900.)*D.x;c+=vec3(.52,.035,.085)*exp(-r*7.)*(.8+.5*" N("vec2(a*3.,z*.12-A.x*.09)") ");c*=A.w;" END,
  // the drowned nave: pointed arches, two rows deep, and the light that comes down to them through the water
  "void main(){" P "float t=A.x;float s=" N("vec2((p.x+A.z*.4)*.62-U.y*.17+t*.006,t*.011)") "*" N("vec2((p.x+A.z*.4)*1.75-U.y*.47-t*.009,.4+t*.007)") ";vec3 c=mix(vec3(.030,.30,.34),vec3(.004,.030,.060),pow(clamp(U.y*1.15,0.,1.),.7));c+=vec3(.26,.95,.85)*s*1.5*exp(-U.y*1.7);c+=vec3(.5,1.,.9)*exp(-U.y*13.)*(.2+s);"
  "for(int j=0;j<2;j++){float i=float(j),k=1.9-.75*i,x=(p.x+A.z*(.45+.55*i))*k+.25+.5*i,l=fract(x)-.5,y=(U.y-(.26-.12*i))*k*.92,o=length(vec2(abs(l)+.30,min(y-.24,0.)));float e=.68-o,q=1.-smoothstep(-.012,.012,e);float f=" N("vec2(x*.9,U.y*(1.4-.3*i))") ";"
  "vec3 b=mix(vec3(.010,.085,.105),vec3(.003,.018,.030),i)*(.5+f)+vec3(.05,.24,.23)*s*(1.-i*.75)*exp(-U.y*1.1);b+=vec3(.10,.42,.40)*exp(-max(-e,0.)*42.)*(.55-.35*i);c=mix(c,b,q);}"
  "float d=max(U.y-.80,0.),z=1./(d+.10),w=" N("vec2((p.x+A.z)*z*.17+t*.012,z*.20)") "-" N("vec2((p.x+A.z)*z*.17-t*.010,z*.21+.13)") ";c=mix(c,vec3(.006,.050,.062)+vec3(.12,.50,.46)*exp(-abs(w)*26.)*.55,smoothstep(.0,.035,d));c*=A.w;" END,
  // mist and one light in it, for what is drawn over it. B: where the light stands, how far it reaches, how thick the mist; D: its colour, and how much of it lies at the foot
  "void main(){" P "vec2 q=p-B.xy;float r=length(q),a=" N("vec2((p.x+A.z*.4)*.38+A.x*.005,U.y*.62)") ",b=" N("vec2((p.x+A.z*.7)*.95-A.x*.009,U.y*1.7+.3)") ",n=a*.62+b*.38;"
  RI "n=n*.82+.18*" N("vec2((p.x+A.z)*2.6+A.x*.013,U.y*4.6-A.x*.007)") ";" RX
  "vec3 c=vec3(.012,.007,.026)*(.6+U.y)+D.rgb*(exp(-r*B.z)*(.30+B.w*n*n*2.6)+D.w*U.y*U.y*n*n*2.);c*=1.-.45*smoothstep(.35,.62,n)*B.w*step(.0,r);c*=A.w;" END,
  // the maelstrom: the sea winds itself down a hole, and what floats on it goes along. B: the flash of the storm over it
  "void main(){" P "float t=A.x;vec2 q=p-vec2(.05-A.z*.3,.54);q.y*=2.1;float r=length(q)+.001,a=atan(q.y,q.x)*.159155,l=log(r),sb=-12.*step(.49,abs(a));float f=" NS("vec2(a*2.+l*.50-t*.020,l*.62+t*.045)") ",g=" NS("vec2(a*5.-l*1.2-t*.031,l*1.7+t*.080)") ",b=abs(fract(a*3.+l*1.05-t*.040+f*.35)-.5)*2.,k=f*g*2.4;"
  RI "float e=" NS("vec2(a*11.+l*2.6-t*.060,l*3.9+t*.140)") ";k*=.55+.95*e;" RX
  "float o=smoothstep(.42,.95,k*(.35+.95*b)),s=smoothstep(.02,.85,r);vec3 c=mix(vec3(.003,.014,.026),vec3(.014,.085,.125),b*.55+f*.45)*(.25+.75*s)+vec3(.46,.74,.84)*o*(.25+.75*s);c+=vec3(.42,.12,.80)*exp(-r*8.)*(.5+g)+vec3(.85,.55,1.2)*exp(-abs(r-.085)*42.)*.35;c*=smoothstep(.035,.085,r);"
  RI "c+=vec3(.75,.92,1.)*pow(e,5.)*o*2.;" RX
  "float y=smoothstep(.235,.185,U.y),n=" N("vec2(p.x*.30+t*.006,U.y*1.4)") "*" N("vec2(p.x*.9-t*.011,U.y*3.+.3)") ";c=mix(c,vec3(.035,.060,.085),exp(-max(U.y-.21,0.)*11.)*.8);c=mix(c,vec3(.014,.016,.040)+vec3(.11,.13,.24)*n*2.2*(1.+B.x*6.),y);c*=A.w;" END,
  // the heart of the mountain: a crystal that beats, and its light runs out along the veins of the rock. B: how hard it beats now, how far the first wave has run, how strong that is, the crystal's size; D.yz: the second wave
  "void main(){" P "vec2 q=p-vec2(-A.z*.25,.45);float r=length(q)+.001,a=atan(q.y,q.x)*.159155;float n=" N("q*.8+.2") ",m=" N("q*2.3") ",b=(n-" N("q*.8+.2-q/r*.02") ")*6.;float v=1.-abs(" N("vec2(a*3.,r*.50-.1)+n*.12") "*2.-1.),k=smoothstep(.80,.99,v)*smoothstep(.10,.22,r);"
  RI "float v2=1.-abs(" N("vec2(a*8.,r*1.3+.4)+m*.10") "*2.-1.);k+=smoothstep(.90,1.,v2)*smoothstep(.16,.30,r)*.5;" RX
  "float w=exp(-abs(r-B.y)*5.)*B.z+exp(-abs(r-D.y)*5.)*D.z;vec3 c=vec3(.050,.030,.048)*(.25+n*m*3.)*(1.+b)+vec3(.62,.07,.05)*(.25+B.x)*exp(-r*3.2)*max(.35+b*1.6,0.);c+=k*(vec3(.50,.035,.02)*(.35+exp(-r*2.))+vec3(1.4,.50,.10)*w);"
  "float u=a*10.,f=fract(u),h=" H("vec2(floor(u)*.173,.31)") ",R=B.w*(.55+.80*h)*(1.-abs(f-.5)*1.5);float u2=a*10.+.5,f2=fract(u2),h2=" H("vec2(mod(floor(u2),10.)*.211,.57)") ",R2=B.w*(.30+.40*h2)*(1.-abs(f2-.5)*1.3);"
  "vec3 x=vec3(.55,.03,.05)*(f<.5?.45:1.)*(.5+h)*(.5+.9*r/B.w)+vec3(1.3,.35,.16)*B.x*exp(-r*11.),x2=vec3(1.0,.10,.09)*(f2<.5?1.:.5)*(.6+h2)+vec3(1.5,.6,.3)*B.x*exp(-r*16.);"
  RI "float j=" N("vec2(f*.6+h,r*5.)") ";x*=.6+.9*j;x2*=.6+.9*j;x+=vec3(1.4,.8,.6)*pow(j,7.)*3.;" RX
  "c=mix(c,x,smoothstep(R,R-.004,r));c=mix(c,x2,smoothstep(R2,R2-.004,r));c+=vec3(1.,.25,.12)*exp(-r*5.)*B.x*.35;c*=A.w;" END,
  // the vigil: a wall of niches, a candle in each; a draught goes along them, and one or the other goes out and is lit again
  "void main(){" P "float t=A.x;vec2 g=vec2((p.x+A.z*.5)*7.+.5,U.y*4.6+.25),i=floor(g),f=fract(g);float h=" H("vec2(i.x*.137+i.y*.071,i.y*.093+.2)") ",k=" N("vec2(h*7.+t*.55,h*3.+i.x*.21)") ",w=smoothstep(.55,.85," N("vec2(i.x*.031-t*.040,i.y*.13+.4)") "),o=step(.08,fract(h*9.+t*.013))*(1.-.6*w),L=o*(.50+.75*k);"
  "float ax=abs(f.x-.5),m=step(length(vec2(ax,min(f.y-.42,0.))),.36)*step(f.y,.90),e=length(vec2(f.x-.5,(f.y-.50)*.8)),s=(k-.5)*.10+w*.30;vec2 d=vec2((f.x-.5-s*(.60-f.y)*2.5)*3.2,f.y-.47);d.x*=1.+max(-d.y,0.)*9.;float fl=length(d*vec2(1.,.62));"
  "float z=" N("p*1.9") ";vec3 c=vec3(.070,.048,.060)*(.35+z*1.3)+vec3(.55,.22,.06)*L*exp(-e*3.2)*.35*(.4+z);vec3 n=vec3(.020,.012,.016)+vec3(.95,.42,.10)*L*exp(-e*4.2)*(.5+.6*z);"
  RI "float b=(z-" N("p*1.9+vec2(f.x-.5,f.y-.5)*.03") ")*5.;c*=1.+b*1.5*L;n+=vec3(.5,.2,.05)*L*max(b,0.)*exp(-e*3.);" RX
  "n=mix(n,vec3(.78,.64,.45)*(.10+L*(1.15-(f.y-.60)*3.)),step(ax,.052)*step(.60,f.y));n+=(mix(vec3(1.4,.50,.08),vec3(1.6,1.3,.75),smoothstep(.085,.02,fl)))*smoothstep(.10,.07,fl)*o*step(f.y,.605);"
  RI "n+=vec3(.15,.25,.9)*smoothstep(.05,.0,length(vec2(ax*3.,f.y-.585)))*o;n+=vec3(1.,.5,.15)*o*exp(-fl*9.)*.35;" RX
  "c=mix(c,n,m);c+=vec3(.30,.10,.03)*exp(-abs(length(vec2(ax,min(f.y-.42,0.)))-.375)*60.)*L*step(f.y,.92);c*=A.w*(1.15-.5*length(p-vec2(0.,.5)));" END,
  // the galvanic ladder: arcs climb between two rods that part, grow long and wild, and break at the top
  "\n#ifdef RICH\n#define NA 5\n#else\n#define NA 3\n#endif\n"
  "void main(){" P "float t=A.x,x=p.x+A.z*.3,y=U.y;vec2 bk=vec2(x*5.+.5*mod(floor(y*14.),2.),y*14.),bf=fract(bk);float m=smoothstep(0.,.06,min(bf.x,1.-bf.x))*smoothstep(0.,.10,min(bf.y,1.-bf.y)),s=" H("floor(bk)*vec2(.137,.093)") ",z=" N("vec2(x,y)*2.") ";vec3 c=vec3(0.);float L=0.;"
  "for(int j=0;j<NA;j++){float k=float(j),ph=fract(t*.19+k/float(NA)),yk=.90-.80*ph,wk=.03+.33*(.92-yk),u=x/wk,v=max(1.-u*u,0.),yc=yk-(.01+.11*ph)*v+(" N("vec2(x*1.7+k*.37,t*2.3+k*.51)") "-.5)*(.02+.16*ph)*v,d=abs(y-yc),o=step(abs(u),1.)*(1.-ph*ph*ph*ph)*(.65+.7*" N("vec2(t*4.,k*.37)") ");"
  "c+=(vec3(1.3,1.15,1.6)*exp(-d*260.)+vec3(.45,.20,1.0)*exp(-d*22.)*.55)*o;"
  RI "float y2=yk-(.01+.11*ph)*v+(" N("vec2(x*2.9-k*.21,t*3.1+k*.77)") "-.5)*(.03+.22*ph)*v;c+=vec3(.8,.6,1.4)*exp(-abs(y-y2)*420.)*o*.6;" RX
  "L+=(1.-ph*ph*ph*ph)*exp(-(x*x+(y-yk)*(y-yk))*9.);}"
  "vec3 wl=vec3(.055,.042,.075)*(.3+s)*(.2+.8*m)*(.5+z);"
  RI "wl*=1.+(z-" N("vec2(x,y)*2.+vec2(.0,.012)") ")*6.;" RX
  "c+=wl*(.55+vec3(2.2,1.5,4.5)*L);float dr=abs(abs(x)-(.03+.33*(.92-y))),rd=smoothstep(.007,.004,dr)*step(.085,y)*step(y,.93);c=mix(c,vec3(.035,.030,.040)+vec3(.9,.7,1.3)*L*.7+vec3(.5,.45,.6)*smoothstep(.003,.0,dr)*.25,rd);c*=A.w*(1.1-.45*length(vec2(x,y-.5)));" END,
  // the tolling: three bells before the last of the day; every stroke goes out through the sky as a ring and shakes the clouds. B: how long ago each of them struck
  "float R(vec2 q,vec2 s,float a,inout vec2 o){vec2 d=q-s;float r=length(d),e=r-a*.42,k=exp(-e*e*900.)*exp(-a*1.1);o+=d/(r+.01)*k*.045;return k;}"
  "void main(){" P "float t=A.x;vec2 q=vec2(p.x+A.z*.4,U.y),o=vec2(0.);float g=R(q,vec2(-.54,.42),B.x,o)+R(q,vec2(0.,.50),B.y,o)+R(q,vec2(.54,.42),B.z,o);q+=o;float n=" N("vec2(q.x*.35+t*.004,q.y*1.5)") "*.6+" N("vec2(q.x*.9-t*.007,q.y*3.6+.2)") "*.4;"
  RI "n=n*.8+.2*" N("vec2(q.x*2.3+t*.011,q.y*8.)") ";" RX
  "vec3 c=mix(vec3(.030,.018,.075),vec3(.62,.17,.07),pow(clamp(q.y,0.,1.),2.2));c+=vec3(1.1,.55,.18)*exp(-abs(q.y-.93)*7.)*.6;float e=smoothstep(.40,.62,n);c=mix(c,vec3(.050,.022,.060)+vec3(.95,.30,.10)*smoothstep(.45,.80,n)*q.y*q.y*1.6,e*.88);"
  RI "c+=vec3(.9,.35,.12)*pow(n,3.)*exp(-abs(q.y-.8)*4.)*.6;" RX
  "c+=vec3(1.,.72,.38)*g*.55;c*=A.w;" END,
  // the hoarfrost: a leaded window, and frost that grows inward from its leads, pane by pane; a breath melts a hole in it. B: how far it has grown, where the breath is, how warm
  "void main(){" P "float t=A.x;vec2 q=vec2(p.x+A.z*.15,U.y),d=vec2(q.x*2.2+q.y*2.9,q.x*2.2-q.y*2.9),i=floor(d),f=fract(d);float e=min(min(f.x,1.-f.x),min(f.y,1.-f.y)),h=" H("i*vec2(.137,.093)+.3") ",h2=" H("i*vec2(.071,.173)+.6") ",n=" N("q*.9+h") ";vec2 v=f-.5-(vec2(h,h2)-.5)*.5;float rr=length(v)+.001,an=atan(v.y,v.x)*.159155,sb=-12.*step(.49,abs(an));"
  "float r1=1.-abs(" NS("vec2(an*3.+h*7.,rr*.35+h2)") "*2.-1.),r2=1.-abs(" NS("vec2(an*8.+h2*5.,rr*.9)") "*2.-1.),k=r1*r1*r1*.75+r2*r2*r2*.5;vec2 bq=q-B.yz;float g=B.x*1.45-.20-rr*1.5+(n-.5)*.5+(k-.4)*.5-B.w*exp(-dot(bq,bq)*14.)*2.2,a=smoothstep(0.,.10,g);"
  RI "float r3=1.-abs(" N("q*6.3+h*2.") "*2.-1.);k+=r3*r3*r3*r3*.45;q+=(vec2(r1,r2)-.5)*a*.030;" RX
  "float r=length(q-vec2(.36-A.z*.3,.30)),hl=.76-.08*" N("vec2(q.x*.30,.5)") ";vec3 s=mix(vec3(.010,.018,.062),vec3(.045,.13,.23),q.y)+vec3(.80,.90,1.05)*(smoothstep(.088,.080,r)+.30*exp(-r*5.));s=mix(s,vec3(.006,.010,.028),smoothstep(hl,hl+.012,q.y));"
  "vec3 c=mix(s,vec3(.55,.72,.95)*(.16+k*1.05)+s*.40,a*(.45+.55*k));c+=vec3(.8,.9,1.)*exp(-abs(g)*26.)*.22*k;"
  "c=mix(vec3(.010,.011,.020),c,smoothstep(.018,.040,e));c+=vec3(.20,.26,.36)*exp(-abs(e-.022)*190.)*.35;c*=A.w;" END,
  // the drowning ink: it sinks through lit water and curls as it goes, and never mixes
  "void main(){" P "float t=A.x;vec2 q=vec2(p.x+A.z*.3,U.y);float a=" N("q*.35+vec2(t*.004,-t*.011)") ",b=" N("q*.8+vec2(a*.35,a*.2-t*.016)") ";vec2 w=q+vec2(a-.5,b-.5)*.55;float n=" N("w*.55+vec2(0.,-t*.020)") ",m=" N("w*1.3+vec2(n*.3,-t*.030)") ";"
  RI "float o=" N("w*3.1+vec2(m*.25,-t*.050)") ",z=" N("w*.9+vec2(m*.5,n*.5-t*.02)") ";m=m*.7+o*.3;n=n*.6+z*.4;" RX
  "float k=smoothstep(.40,.66,n*.6+m*.4),e=1.-abs(m*2.-1.),s=" N("vec2(q.x*.55-q.y*.16+t*.004,t*.009)") ";vec3 c=mix(vec3(.050,.24,.27),vec3(.006,.045,.075),pow(q.y,.8))+vec3(.30,.75,.70)*s*s*exp(-q.y*2.2)*.9;c=mix(c,vec3(.085,.002,.016)+vec3(.55,.03,.07)*e*e*(1.-k)*1.5,k);c+=vec3(.95,.10,.14)*e*e*e*k*(1.-k)*3.;"
  RI "c+=vec3(.6,.9,.9)*pow(o,6.)*(1.-k)*exp(-q.y*2.)*1.5;" RX
  "c*=A.w;" END,
  // the singing plate: sand on a plate of steel that is bowed; it gathers where the plate is still, and runs to a new figure when the note changes. B: the old figure's two numbers and the new one's, D: how far between them, how hard it shakes
  "float w(float x){x=abs(fract(x)*2.-1.);return x*x*(6.-4.*x)-1.;}float Ch(vec2 v,vec2 n){return w(v.x*n.x)*w(v.y*n.y)-w(v.x*n.y)*w(v.y*n.x);}"
  "void main(){" P "float z=1./(1.+(U.y-.5)*.35);vec2 v=vec2((p.x+A.z*.25)*z*1.16,(U.y-.5)*z*1.95);float s=mix(Ch(v*.5,B.xy),Ch(v*.5,B.zw),D.x),g=" N("v*2.3") ",h=" N("v*7.1+.3") ",m=max(abs(v.x),abs(v.y));"
  "float d=exp(-s*s*(70.-50.*D.y))*(.45+1.3*g*h*2.)+D.y*h*.35,k=smoothstep(.42,.78,d),st=" N("vec2(v.x*.25,v.y*9.)") ";vec3 c=vec3(.060,.062,.080)*(.35+1.2*st)+vec3(.30,.24,.34)*exp(-(v.y+.9)*(v.y+.9)*3.)*st;c=mix(c,vec3(1.05,.78,.42)*(.35+.9*h),k);"
  RI "float f=" N("v*19.") ";c=mix(c,vec3(1.2,.95,.6)*(.2+1.4*f),k*.6);c+=vec3(1.,.95,.8)*pow(f,9.)*k*5.;c*=1.-.35*smoothstep(.30,.42,d)*(1.-k);" RX
  "c=mix(c,vec3(.25,.22,.26),smoothstep(.975,.985,m));c=mix(c,vec3(.014,.010,.022)+vec3(.16,.09,.20)*exp(-length(v)*.9),smoothstep(.995,1.,m));c*=A.w;" END,
  // the saint's kaleidoscope: shards of glass between twelve mirrors; they slide, and the whole turns. B: how far they have slid, how far it has turned
  "void main(){" P "vec2 q=p-vec2(-A.z*.2,.5);float r=length(q),a=atan(q.y,q.x)*.159155+B.z,s=abs(fract(a*6.)-.5)*.5236,d=step(.60,r);r=mix(r,1.20-r,d);vec2 m=r*vec2(1.-s*s*.5,s-s*s*s*.1667),u=m*6.5+B.xy,i=floor(u),f=fract(u);"
  "float g=step(f.x+f.y,1.),h=fract(" H("(i+g*.5)*vec2(.137,.093)") "*5.),e=min(min(min(f.x,1.-f.x),min(f.y,1.-f.y)),abs(f.x+f.y-1.)*.707),n=" N("u*.19+.3") ";vec3 o=h<.25?vec3(.95,.05,.22):h<.5?vec3(1.10,.62,.07):h<.75?vec3(.04,.62,.40):vec3(.22,.12,.95),c=o*(.12+2.0*n*n)*smoothstep(.0,.05,e);"
  RI "vec2 u2=m*10.-B.yx*1.7+3.,i2=floor(u2),f2=fract(u2);float g2=step(f2.x,f2.y),h2=fract(" H("(i2+g2*.5)*vec2(.093,.137)+.4") "*5.),e2=min(min(min(f2.x,1.-f2.x),min(f2.y,1.-f2.y)),abs(f2.x-f2.y)*.707);vec3 o2=h2<.3?vec3(1.,.85,.5):h2<.6?vec3(.5,.9,1.):h2<.8?vec3(1.,.5,.8):vec3(.3,.3,.3);c=c*(.35+.9*o2*smoothstep(.0,.04,e2))+o2*pow(n,5.)*1.2*step(.8,h2);" RX
  "c+=vec3(1.3,1.1,.8)*exp(-r*r*900.)*(1.-d);c*=1.-.82*d;c*=smoothstep(.0,.012,abs(length(q)-.60))*.6+.4;c*=A.w;" END,
  // the vault of seals: a floor of six-sided slabs that rise and sink as a wave goes through them; what burns below shows in the gaps
  "void main(){" P "float t=A.x,z=1./(U.y*.85+.30);vec2 q=vec2((p.x+A.z*.3)*z,z*1.55+t*.02)*3.2,s=vec2(1.,1.732),a=mod(q,s)-s*.5,b=mod(q-s*.5,s)-s*.5,g=dot(a,a)<dot(b,b)?a:b,id=q-g;float e=.5-max(abs(g.x),dot(abs(g),vec2(.5,.866)));"
  "float h=" H("id*.047+vec2(t*.010,t*.006)") ",w=.5+.5*sin(length(id-vec2(0.,8.+t*.0625))*.9-t*1.3),k=clamp(h*1.3-.3+w*.35,0.,1.),hh=fract(" H("id*.37+.5") "*5.),bv=smoothstep(.0,.07,e),lt=dot(g,vec2(-.8,-.6))/(length(g)+.01),rg=abs(length(g)-.27);"
  "vec3 c=vec3(.10,.082,.11)*(.22+1.15*k)*(.7+.6*" N("q*.35") ")*(bv+(1.-bv)*(.6+.9*lt))*(.55+.45*smoothstep(.0,.03,rg));c+=vec3(1.3,.38,.06)*exp(-e*38.)*(1.1-k)*.9+vec3(1.2,.8,.3)*step(.95,hh)*exp(-rg*45.)*(.5+.5*sin(t*1.7+hh*40.));"
  RI "float an=atan(g.y,g.x)*.159155+hh,sp=abs(fract(an*3.)-.5);c*=.6+.4*smoothstep(.0,.05,sp*length(g)*2.+step(.25,length(g)));c*=1.+(" N("q*1.3") "-" N("q*1.3+vec2(.02,.03)") ")*3.;c+=vec3(.5,.45,.6)*pow(max(lt,0.),6.)*(1.-bv)*k*.7;" RX
  "c=mix(c,vec3(.035,.014,.030),exp(-U.y*4.5)*.92);c*=A.w;" END,
  // the witchfire: it burns green and cold, and licks up at whatever stands before it
  "void main(){" P "float t=A.x;vec2 q=vec2(p.x+A.z*.3,U.y);float y=1.-q.y,b=" N("vec2(q.x*.33,t*.021)") ",n=" N("vec2(q.x*1.5,q.y*.36+t*.17)") "*.6+" N("vec2(q.x*3.4+.3,q.y*.85+t*.37)") "*.4;"
  RI "float o=" N("vec2(q.x*4.3-.2,q.y*2.9+t*.83)") ",w=" N("vec2(q.x*.5+t*.03,q.y*.5+t*.1)") ";n=n*.78+o*.22+(w-.5)*.12;" RX
  "float f=clamp((n*1.35-.12-y*(1.75-1.05*b))*1.7,0.,1.),f2=f*f,sm=" N("vec2(q.x*.6+t*.01,q.y*.9+t*.05)") ";vec3 c=mix(vec3(.004,.010,.020),vec3(.010,.055,.050),q.y)+vec3(.02,.13,.09)*sm*sm*(.4+q.y);c+=(vec3(.01,.22,.10)*f+vec3(.05,.58,.25)*f2+vec3(.32,.42,.16)*f2*f2*f2)*(.18+.82*smoothstep(.0,.34,y));c+=vec3(.02,.16,.08)*exp(-y*5.)*.4;"
  RI "c+=vec3(.5,.9,.6)*pow(o,5.)*f2*.7;" RX
  "c*=A.w;" END,
  // the wrecker's light: a lamp that turns, and its two beams go round through the weather and over the water. B: where the lamp points (its cosine and sine)
  "void main(){" P "float t=A.x,hz=.74,w=step(hz,U.y),zz=1./(U.y-hz+.06),rp=(" N("vec2((p.x+A.z*.35)*zz*.2,zz*.5+t*.03)") "-.5)*w;vec2 q=vec2(p.x+A.z*.35+rp*.03,mix(U.y,2.*hz-U.y+rp*.05,w)),d=q-vec2(.26,.30);float n=" N("vec2(q.x*.45+t*.006,q.y*.8)") "*.6+" N("vec2(q.x*1.2-t*.010,q.y*2.2+.3)") "*.4;"
  "float al=abs(d.x)/max(abs(B.x),.05),wd=.012+.085*al,tw=sign(d.x*B.x)*B.y,bm=exp(-d.y*d.y/(wd*wd))*exp(-al*.75)*(.35+1.3*n)*(1.+.6*tw)*.75/(.35+abs(B.x));"
  RI "bm*=.6+.9*" N("vec2(al*.35-t*.03,d.y/wd*.25+.5)") ";n=n*.8+.2*" N("vec2(q.x*3.1+t*.02,q.y*5.)") ";" RX
  "vec3 c=mix(vec3(.008,.012,.030),vec3(.030,.045,.075),q.y)+vec3(.050,.065,.10)*smoothstep(.35,.75,n)*(1.+bm*3.)+vec3(1.05,.92,.62)*bm+vec3(.9,.8,.6)*exp(-dot(d,d)*60.)*(.10+.25*max(B.y,0.));c*=1.-w*(.45-rp*1.2);c+=vec3(.05,.07,.10)*exp(-abs(U.y-hz)*50.);"
  RI "c+=vec3(1.,.9,.7)*w*pow(max(rp*2.+.1,0.),3.)*exp(-abs(d.x)*3.)*2.5*(.3+max(B.y,0.));" RX
  "c*=A.w;" END,
  // the great organ: its pipes in ranks, and every one that sounds is filled with light for as long as it does
  "void main(){" P "float t=A.x,y=U.y,x=(p.x+A.z*.3)*20.+.5,i=floor(x)+110.,f=fract(x),g=mod(i,11.),gi=floor(i/11.),v=abs(g-5.)*.2,top=.13+.27*(mod(gi,2.)<.5?v:1.-v),st=floor(t*2.2),fr=fract(t*2.2);"
  "float L=step(.74,fract(" H("vec2(i*.137+st*.071,st*.093+.2)") "*5.))*exp(-fr*2.2)*(.3+.7*smoothstep(0.,.12,fr))+step(.74,fract(" H("vec2(i*.137+(st-1.)*.071,(st-1.)*.093+.2)") "*5.))*exp(-(fr+1.)*2.2),sh=1.-(2.*f-1.)*(2.*f-1.),hu=" H("vec2(i*.31,.7)") ";"
  "vec3 lc=mix(vec3(1.25,.62,.14),vec3(.55,.25,1.25),fract(i*.618)),c=vec3(.020,.013,.036)*(1.+2.*(1.-y))+lc*L*sh*exp(-max(top-y,0.)*4.5)*1.5;if(y>top&&y<.84){c=mix(vec3(.15,.14,.19),vec3(.50,.38,.18),hu*.7)*(.10+.9*sh*sh)*(1.+3.*L)+lc*L*sh*(.55+1.1*exp(-(y-top)*4.));"
  "float mo=step(abs(f-.5),.30)*step(abs(y-.722),.014);c=mix(c,vec3(.01)+lc*L*1.6,mo);c+=vec3(.5,.45,.4)*sh*sh*smoothstep(.012,.0,abs(y-top-.012))*.5;}"
  "if(y>=.84){c=vec3(.045,.024,.020)*(.5+" N("vec2(p.x*.4,y*9.)") ")+vec3(.75,.50,.18)*smoothstep(.006,.0,abs(y-.852))*.6;"
  RI "float x2=(p.x+A.z*.45)*44.,i2=floor(x2),f2=fract(x2),t2=.875+.045*abs(mod(i2+70.,14.)-7.)/7.,s2=1.-(2.*f2-1.)*(2.*f2-1.),L2=step(.74,fract(" H("vec2(i2*.171+st*.053,st*.117+.6)") "*5.))*exp(-fr*2.5);if(y>t2)c=vec3(.42,.36,.28)*(.08+.9*s2*s2)*(1.+3.*L2)+vec3(1.3,.9,.4)*L2*s2*.5;" RX
  "}"
  RI "c+=vec3(.10,.05,.16)*" N("vec2(p.x*.5+t*.01,y*.7-t*.012)") "*(1.-y)*(1.+2.*L);" RX
  "c*=A.w;" END,
  // the harbinger: a comet, and what streams from it: a blue tail that is straight and quick, a pale one that is bent and slow. B: its head, the way its tails point
  "void main(){" P "float t=A.x;vec2 q=vec2(p.x+A.z*.2,U.y),d=q-B.xy;float al=dot(d,B.zw),ac=d.x*B.w-d.y*B.z,l=length(d),o=max(al,0.),w1=.012+.10*o,x1=ac/w1,a2=ac-o*o*.42,w2=.02+.26*o,x2=a2/w2,sm=smoothstep(-.012,.03,al);"
  "float i1=exp(-x1*x1)*exp(-o*1.5)*(.25+1.8*" N("vec2(x1*.20+.5,o*.55-t*.30)") "*" N("vec2(x1*.07+.2,o*1.6-t*.55)") "),i2=exp(-x2*x2)*exp(-o*1.9)*(.35+1.2*" N("vec2(x2*.25+.5,o*.45-t*.10)") "),nb=" N("q*.5+.2") "*" N("q*1.4") ";"
  RI "i2*=.7+.9*" N("vec2(a2/(o+.03)*.9,t*.013)") ";i1*=.7+.8*" N("vec2(x1*.6,o*3.9-t*1.1)") ";nb=nb*.7+.3*" N("q*3.3+.5") "*.5;" RX
  "vec3 c=vec3(.005,.007,.020)+vec3(.060,.030,.11)*nb*2.+(vec3(.32,.58,1.25)*i1+vec3(1.0,.80,.50)*i2)*sm+vec3(.9,1.,1.1)*(exp(-l*38.)*.9+exp(-l*9.)*.22)+vec3(.12,.045,.085)*exp(-(1.-U.y)*5.);c*=A.w;" END,
  // the pale colossus: a ringed world that turns, every belt of it at its own pace. B: its middle and radius
  "void main(){" P "vec2 q=vec2(p.x+A.z*.15,U.y),v=(q-B.xy)/B.z;v=vec2(v.x*.94-v.y*.34,v.x*.34+v.y*.94);float t=A.x,r2=dot(v,v),z=sqrt(max(1.-r2,0.)),lo=v.x/(z*.55+.50)*.16,bn=v.y*5.+(" H("vec2(lo*.6+t*.002,v.y*.8)") "-.5)*.9,bh=" H("vec2(floor(bn)*.173,.4)") ",sp=t*(.0035+.007*(bh-.5));"
  "float n=" H("vec2(lo+sp,v.y*.6+bh)") "*.6+" H("vec2(lo*3.1+sp*2.,v.y*2.+bh*3.)") "*.4,bc=" H("vec2(.31,bn*.045)") ",lit=max(-v.x*.62-v.y*.35+z*.70,0.);"
  RI "vec2 sv=vec2(lo-.02-t*.0012,v.y-.36)*vec2(9.,5.);float so=exp(-dot(sv,sv));n=mix(n," H("vec2(lo*2.+sv.y*.02*so,v.y*2.-sv.x*.02*so)+t*.004") ",so*.8)+.12*" H("vec2(lo*8.+sp*4.,v.y*6.)") ";" RX
  "vec3 pc=mix(mix(vec3(.86,.80,.66),vec3(.42,.52,.66),smoothstep(.35,.55,bc)),vec3(.62,.36,.24),smoothstep(.55,.75,bc))*(.55+.9*n)*(.03+1.15*lit)*(.45+.55*z);pc*=1.-.55*smoothstep(.05,.0,abs(v.y-.22));"
  RI "pc=mix(pc,vec3(.85,.42,.26)*(.03+1.15*lit),so*.55);" RX
  "vec2 rv=vec2(v.x,v.y/.26);float rr=length(rv),g=" H("vec2(rr*.9,.71)") ",ra=step(1.42,rr)*step(rr,2.45)*(.30+.95*g)*smoothstep(.0,.03,abs(rr-1.98))*(1.-step(r2,1.)*step(v.y,0.));"
  RI "ra*=.55+.9*" H("vec2(rr*4.7,.33)") ";" RX
  "vec3 c=vec3(.004,.006,.016)+vec3(.035,.030,.070)*" N("q*.6") "*" N("q*1.7+.3") "*2.+vec3(.35,.45,.70)*exp(-max(sqrt(r2)-1.,0.)*26.)*lit*1.2;c=mix(c,pc,smoothstep(1.,.985,r2));c=mix(c,vec3(.80,.72,.58)*(.35+.8*g)*(1.-.92*step(0.,rv.x)*smoothstep(1.,.92,abs(rv.y))),clamp(ra,0.,1.));c*=A.w;" END,
  // the glory round the reliquary: rays out of its middle, turning slowly through the dust. B: the middle, how bright
  "void main(){" P "float t=A.x;vec2 q=p-B.xy;float r=length(q)+.001,a=atan(q.y,q.x)*.159155,sb=-12.*step(.49,abs(a)),n=" NS("vec2(a*5.+t*.006,.31+t*.004)") "*" NS("vec2(a*12.-t*.010,.67-t*.003)") ",m=" N("q*.6+vec2(t*.004,0.)") "*" N("q*1.5-vec2(0.,t*.006)") ";"
  "vec3 c=vec3(.012,.008,.030)*(1.+2.*m)+vec3(1.1,.62,.20)*n*2.4*exp(-r*1.7)*B.z+vec3(1.2,.8,.4)*exp(-r*7.)*.5*B.z+vec3(.30,.10,.42)*m*exp(-r*1.2);"
  RI "float o=" NS("vec2(a*27.+t*.02,r*.3-t*.02)") ";c+=vec3(1.,.7,.35)*n*o*exp(-r*1.2)*2.*B.z;c+=vec3(.9,.8,1.)*exp(-abs(r-.52)*90.)*.10*(.5+m*2.);" RX
  "c*=A.w*(1.15-.4*r);" END,
  // the falling litany: runes down a wall, column by column, each lit as the reading passes it and fading after
  "float G(vec2 f,float h){float st=step(abs(f.x-.5),.075)*step(.10,f.y)*step(f.y,.90),a1=.22+.22*floor(fract(h*7.)*3.),k1=step(abs(f.y-a1-(f.x-.5)*(fract(h*13.)<.5?1.3:-1.3)),.07)*step(.5,f.x)*step(f.x,.86),a2=.30+.20*floor(fract(h*29.)*3.),k2=step(abs(f.y-a2+(.5-f.x)*(fract(h*17.)<.5?1.3:-1.3)),.07)*step(.14,f.x)*step(f.x,.5)*step(.35,fract(h*41.));return max(st,max(k1,k2))*step(abs(f.x-.5),.5)*step(abs(f.y-.5),.5);}"
  "float R(vec2 g,float t,out float hc){float i=floor(g.x),j=floor(g.y),h=" H("vec2(i*.137,.31)") ",hd=fract(t*(.5+fract(h*5.)*1.1)*.05+h*3.)*1.7*15.,dd=hd-j;hc=step(0.,dd)*step(dd,1.);return G((fract(g)-.5)*vec2(1.25,1.12)+.5," H("vec2(i*.171+j*.093,j*.137+floor(t*.5+h*9.+j*.3)*.071)") ")*(step(0.,dd)*(.10+exp(-dd*.13))+hc*2.+.05);}"
  "void main(){" P "float t=A.x,hc,z=" N("p*1.2") ";vec2 g=vec2((p.x+A.z*.3)*24.,U.y*15.);float b=R(g,t,hc);vec3 c=vec3(.020,.008,.014)*(.4+z*1.4);"
  RI "float h2,b2=R(vec2((p.x+A.z*.12)*43.+7.,U.y*27.+3.),t*.6+40.,h2);c+=vec3(.34,.03,.07)*b2*.5;vec2 e=fract(g)-.5;c+=vec3(1.,.55,.2)*hc*exp(-dot(e,e)*9.)*.35;c*=1.+(z-" N("p*1.2+vec2(.01,.016)") ")*4.;" RX
  "c+=mix(vec3(.95,.07,.05),vec3(1.35,1.0,.55),hc)*b*.75;c*=A.w*(1.1-.35*length(p-vec2(0.,.5)));" END,
  // the last of the day, and the roofs of a town against it: for what flies over them
  "void main(){" P "float t=A.x;vec2 q=vec2(p.x+A.z*.3,U.y);float n=" N("vec2(q.x*.30+t*.004,q.y*1.9)") "*.6+" N("vec2(q.x*.8-t*.006,q.y*4.4+.2)") "*.4;"
  RI "n=n*.82+.18*" N("vec2(q.x*2.6+t*.012,q.y*11.)") ";" RX
  "vec3 c=mix(vec3(.030,.045,.125),vec3(1.0,.42,.15),pow(clamp(q.y*1.18,0.,1.),2.6));c=mix(c,vec3(.34,.12,.22),smoothstep(.15,.65,q.y)*.30);c=mix(c,mix(vec3(.085,.060,.15),vec3(1.15,.46,.20),q.y*q.y)*(.5+.8*smoothstep(.5,.8,n)),smoothstep(.42,.64,n)*.8);"
  "float x=(p.x+A.z*.7)*9.,i=floor(x),f=fract(x),h=fract(" H("vec2(i*.137,.61)") "*5.),sk=.875-.065*h-.17*step(.55,h)*max(1.-abs(f-.5)*(7.+9.*h),0.)-.012*step(.5,fract(f*5.))*step(h,.3);"
  RI "float wx=floor(f*7.),wy=floor(q.y*70.);c+=vec3(1.2,.7,.25)*step(sk+.02,q.y)*step(.93,fract(" H("vec2(i*.31+wx*.137,wy*.093)") "*7.))*step(.25,fract(f*7.))*step(.3,fract(q.y*70.))*40.;c+=vec3(.9,.4,.15)*pow(n,3.)*exp(-abs(q.y-.82)*5.)*.5;" RX
  "c=mix(c,vec3(.020,.012,.032),step(sk,q.y)*.985);c*=A.w;" END,
  // the ghost fleet's sea: swell behind swell under a drowned moon; the ships are drawn over it
  "\n#ifdef RICH\n#define NW 6\n#else\n#define NW 4\n#endif\n"
  "float w(float x){x=abs(fract(x)*2.-1.);return x*x*(6.-4.*x)-1.;}"
  "void main(){" P "float t=A.x;vec2 q=vec2(p.x,U.y);float n=" N("vec2(q.x*.4+t*.005,q.y*.9)") "*" N("vec2(q.x*1.1-t*.008,q.y*2.3)") ",r=length(q-vec2(.30-A.z*.1,.24));vec3 c=mix(vec3(.010,.030,.038),vec3(.035,.11,.11),q.y*1.6)+vec3(.55,.95,.80)*(smoothstep(.070,.064,r)*.9+exp(-r*4.5)*.30)*(.6+n)+vec3(.10,.22,.20)*n*2.;"
  "for(int j=0;j<NW;j++){float k=float(j)/float(NW-1),x=(q.x+A.z*(.2+.8*k))*(1.6-.9*k)+k*3.7,y=.50+.44*k*k+.06*k+(.012+.045*k)*(w(x*.45+t*(.05+.03*k))*.65+w(x*1.07-t*(.09+.02*k)+.3)*.35),d=q.y-y;vec3 s=mix(vec3(.030,.095,.10),vec3(.004,.016,.024),k)+vec3(.50,.85,.75)*exp(-d*(70.-30.*k))*(.78-.38*k);"
  RI "float fm=" N("vec2(x*.8+t*.01,d*5.+k)") ";s*=.6+.9*fm;s+=vec3(.6,.9,.8)*pow(fm,4.)*exp(-d*30.)*1.5+vec3(.4,.8,.7)*exp(-abs(q.x-.30+A.z*.1)*5.)*exp(-d*12.)*fm*.5;" RX
  "c=mix(c,s,smoothstep(0.,.004,d));}c*=A.w;" END,
  // the geode: a stone cut open, its hollow lined with crystals; a light goes round it and every face flashes in its turn. B: where the light stands
  "void main(){" P "vec2 q=p-vec2(-A.z*.25,.5);float z=" N("q*.9+.4") ",r=length(q)+(z-.5)*.10;vec2 u=vec2(q.x*1.1547,q.y+q.x*.57735)*(11.-5.*r),i=floor(u),f=fract(u);float k=step(f.x+f.y,1.),h=" H("(i+k*.5)*vec2(.137,.093)+.2") ",h1=fract(h*5.)-.5,h2=fract(h*13.)-.5,e=k>.5?min(min(f.x,f.y),(1.-f.x-f.y)*.707):min(min(1.-f.x,1.-f.y),(f.x+f.y-1.)*.707),s=min(max(h1*B.x+h2*B.y,0.)*1.75,1.);s*=s;s*=s;s*=s;"
  "vec3 c=mix(vec3(.13,.030,.28),vec3(.46,.17,.85),fract(h*29.))*(.16+.60*abs(h1)+(f.x-.5)*h2*.9+(f.y-.5)*h1*.7)+vec3(.95,.78,1.25)*s*.9+vec3(.6,.4,.9)*exp(-e*40.)*.20;"
  RI "vec2 u2=u*2.6+3.,i2=floor(u2),f2=fract(u2);float k2=step(f2.x+f2.y,1.),g=" H("(i2+k2*.5)*vec2(.093,.137)+.6") ",g1=fract(g*5.)-.5,g2=fract(g*13.)-.5,s2=min(max(g1*B.x+g2*B.y,0.)*1.75,1.),dr=smoothstep(.30,.50,r);s2*=s2;s2*=s2;s2*=s2;c=mix(c,vec3(.50,.26,.80)*(.20+.8*abs(g1)),dr*.7)+vec3(1.,.9,1.2)*s2*dr*.9;float sr=min(max(h1*B.y-h2*B.x,0.)*1.75,1.),sl=min(max(h2*B.x-h1*B.y,0.)*1.75,1.);sr*=sr;sl*=sl;c+=vec3(1.1,.25,.30)*sr*sr*.45+vec3(.15,.45,1.2)*sl*sl*.45;" RX
  "c*=smoothstep(.0,.34,r)*.95+.05;c+=vec3(.30,.10,.50)*exp(-r*9.)*.4;float bd=fract(r*15.+z*1.6),n2=" N("q*2.8") ";c=mix(c,mix(vec3(.78,.74,.70),vec3(.16,.42,.48),smoothstep(.15,.85,bd))*(.35+.8*n2),smoothstep(.50,.53,r));c=mix(c,vec3(.050,.040,.052)*(.4+n2*1.6)*(.5+z),smoothstep(.66,.69,r));c*=A.w;" END,
  // the weeping tarn: rain on black water under a hidden moon; every drop a ring that widens and is gone
  "\n#ifdef RICH\n#define NR 4\n#else\n#define NR 2\n#endif\n"
  "void main(){" P "float t=A.x,hz=.40,d=U.y-hz,w=step(0.,d),z=1./(d*w+.035),s=0.;vec2 g=vec2((p.x+A.z)*z,z)*.9;"
  "for(int j=0;j<NR;j++){float k=float(j);vec2 gg=g*(1.+.37*k)+k*7.3,i=floor(gg),f=fract(gg)-.5;float h=" H("i*vec2(.137,.093)+k*.21") ",ph=fract(t*(.30+.08*k)+h*7.),e=length(f-(vec2(fract(h*5.),fract(h*13.))-.5)*.4)-ph*.42;s+=e*34.*exp(-e*e*520.)*(1.-ph);}"
  "float x=p.x+s*.030*w,y=mix(U.y,hz-d*.9+s*.035,w),r=length(vec2(x-.28+A.z*.1,y-.17)),n=" N("vec2(x*.40+t*.004,y*1.5)") "*.6+" N("vec2(x*1.1-t*.007,y*3.4+.3)") "*.4,sk=hz-.030-.055*" N("vec2(x*.6+A.z*.3,.3)") "-.030*" N("vec2(x*2.6+A.z*1.3,.6)") ";"
  "vec3 c=mix(vec3(.012,.020,.034),vec3(.050,.085,.095),clamp(y/hz,0.,1.))+vec3(.70,.85,.80)*(smoothstep(.062,.056,r)+.32*exp(-r*4.5));c=mix(c,vec3(.030,.045,.060)+vec3(.45,.58,.55)*smoothstep(.45,.85,n)*exp(-r*2.5),smoothstep(.38,.62,n)*.9);c=mix(c,vec3(.006,.012,.016),step(sk,y));"
  RI "c+=vec3(.55,.70,.66)*w*pow(" N("vec2(g.x*.3,g.y*.6+t*.02)") ",4.)*exp(-abs(x-.28+A.z*.1)*5.)*2.;" RX
  "c*=1.-w*.35;c+=vec3(.50,.62,.66)*max(s,0.)*w*(.16+.5*exp(-abs(x-.28+A.z*.1)*4.));c+=vec3(.06,.09,.10)*exp(-abs(d)*60.);c*=A.w;" END,
  // the labyrinth, seen from over it: its ways bend and never end, and lights run along them one after another. B: how it is turned, D: how far it has slid
  "void main(){" P "float t=A.x;vec2 q=p-vec2(0.,.5),g=vec2(q.x*B.x-q.y*B.y,q.x*B.y+q.y*B.x)*6.5+D.xy,i=floor(g),f=fract(g);float hf=step(.5,fract(" H("i*vec2(.137,.093)+.3") "*5.)),par=mod(i.x+i.y,2.);f.x=mix(f.x,1.-f.x,hf);float k=step(f.x+f.y,1.);vec2 a=mix(1.-f,f,k);float d=abs(length(a)-.5),u=a.y/(a.x+a.y),ph=(mix(u,1.-u,par)+par)*.5,v=fract(ph-t*.30),b=v*v;b*=b;b*=b;b*=v*v*smoothstep(1.,.90,v);"
  "float ln=smoothstep(.13,.10,d),z=" N("g*.21") ",y=" N("g*.9+.3") ";vec3 c=mix(vec3(.012,.040,.030)*(.4+y*1.6)*(.6+z)+vec3(.05,.16,.10)*exp(-abs(d-.145)*38.)*(.4+y),vec3(.024,.022,.034)*(.5+z),ln);c+=vec3(.40,.95,.88)*b*(ln*1.1+exp(-d*10.)*.5)+vec3(1.,1.,.9)*exp(-(v-.90)*(v-.90)*900.)*ln*smoothstep(.07,.0,d);"
  RI "float v2=fract(-ph-t*.19+.37),b2=v2*v2;b2*=b2;b2*=b2;b2*=b2*smoothstep(1.,.90,v2);c+=vec3(1.1,.62,.18)*b2*(ln*.9+exp(-d*10.)*.4);c*=1.+(y-" N("g*.9+.3+vec2(.02,.03)") ")*2.5*(1.-ln);c+=vec3(.10,.20,.16)*(1.-ln)*pow(y,4.)*2.;" RX
  "c*=A.w*(1.15-.5*length(q));" END,
  // the sleepless city: roofs behind roofs, windows that are lit and put out, and two lamps that search the clouds. B: where the two lamps point
  "float Bd(float x,float ba,float sd,out float f,out float i,out float h){i=floor(x);f=fract(x);h=fract(" H("vec2(i*.137,sd)") "*5.);float tp=ba-.05-.30*h*h-.11*step(.66,h)*max(1.-abs(f-.5)*(5.+8.*h),0.)-.012*step(h,.25)*step(.5,fract(f*4.));return step(.06,f)*step(f,.94)*step(tp,U.y);}"
  "float Lm(vec2 q,vec2 o,vec2 dr){vec2 v=q-o;float al=dot(v,dr),cr=v.x*dr.y-v.y*dr.x,wd=.006+.035*al;return exp(-cr*cr/(wd*wd))*step(0.,al)*exp(-al*1.1);}"
  "void main(){" P "float t=A.x,f,i,h;vec2 q=vec2(p.x+A.z*.2,U.y);float n=" N("vec2(q.x*.35+t*.005,q.y*1.6)") "*.6+" N("vec2(q.x*.9-t*.008,q.y*3.7+.3)") "*.4,lm=Lm(q,vec2(-.55,.86),B.xy)+Lm(q,vec2(.48,.90),B.zw);"
  "vec3 c=mix(vec3(.014,.014,.050),vec3(.36,.11,.26),pow(clamp(q.y*1.1,0.,1.),2.4))+vec3(.75,.80,1.)*lm*(.25+1.5*n);c=mix(c,vec3(.040,.030,.075)+vec3(.50,.16,.34)*smoothstep(.45,.85,n)*q.y+vec3(.8,.85,1.)*lm*1.2,smoothstep(.40,.64,n)*.8);"
  "c=mix(c,vec3(.050,.030,.085),Bd((p.x+A.z*.35)*13.,.80,.21,f,i,h));"
  RI "c+=vec3(.9,.55,.25)*Bd((p.x+A.z*.35)*13.,.80,.21,f,i,h)*step(.86,fract(" H("vec2(i*.31+floor(f*5.)*.137,floor(U.y*80.)*.093)") "*7.))*step(.3,fract(f*5.))*step(.4,fract(U.y*80.))*.8;c=mix(c,vec3(.030,.018,.055),Bd((p.x+A.z*.5)*10.+5.,.88,.47,f,i,h));" RX
  "float m=Bd((p.x+A.z*.7)*7.+3.,.98,.73,f,i,h),wx=floor(f*6.),wy=floor(U.y*46.),hw=" H("vec2(i*.31+wx*.137,wy*.093+.2)") ",on=step(.66,fract(" H("vec2(hw*9.+wx*.07,wy*.051+floor(t*.22+hw*11.)*.137)") "*7.))*step(.22,fract(f*6.))*step(.38,fract(U.y*46.))*step(.1,f)*step(f,.9);"
  "c=mix(c,vec3(.014,.010,.026)+mix(vec3(1.25,.70,.22),vec3(.55,.80,1.1),step(.85,fract(hw*23.)))*on,m);c*=A.w;" END,
  // the thorn infinite: a figure that is made of itself however near one goes; it turns, and changes into its next self without a seam. B: the number it is made from, how it is turned; D: how near
  "\n#ifdef RICH\n#define NI 44\n#else\n#define NI 14\n#endif\n"
  "void main(){" P "vec2 q=vec2(p.x+A.z*.2,U.y-.5),z=vec2(q.x*B.z-q.y*B.w,q.x*B.w+q.y*B.z)*D.x;float m=0.,tr=9.;for(int j=0;j<NI;j++){z=clamp(vec2(z.x*z.x-z.y*z.y,2.*z.x*z.y)+B.xy,-8.,8.);float d=dot(z,z);m+=step(d,4.);tr=min(tr,d);}"
  "float k=m/float(NI),k2=k*k,in_=step(float(NI)-.5,m),g=exp(-tr*5.);vec3 c=vec3(.020,.006,.026)+vec3(.85,.06,.10)*k*1.1+vec3(1.25,.70,.20)*k2*k2+vec3(.50,.06,.30)*g*(1.-k)*.8;c=mix(c,vec3(.030,.0,.050)+vec3(.60,.10,.85)*g+vec3(1.2,.55,.3)*exp(-tr*40.),in_);"
  RI "c+=vec3(.9,.5,.2)*exp(-abs(tr-.25)*18.)*(1.-in_)*.35;" RX
  "c*=A.w*(1.1-.5*length(q));" END,
  // the quickening: quicksilver in an alembic; it rises, parts, and runs together again. B, D: where four of the drops are
  "\n#define M(c,r) d=q-(c);e=dot(d,d)+.0004;w=(r)/e;f+=w;g+=d*(w/e);\n"
  "void main(){" P "vec2 q=p-vec2(-A.z*.2,.5),d,g=vec2(0.);float e,w,f=0.,t=A.x;M(B.xy,.0050)M(B.zw,.0068)M(D.xy,.0038)M(D.zw,.0056)M(-(B.xy+D.zw)*.6,.0030)"
  RI "M(vec2(sin(t*.31)*.22,cos(t*.23)*.25),.0026)M(vec2(sin(t*.19+2.)*.28,sin(t*.37+1.)*.20),.0020)M(vec2(cos(t*.27+4.)*.15,sin(t*.17)*.30),.0034)" RX
  "float r=length(q),nz=1.-1./max(f,1.);vec2 n=g/(length(g)+.0001)*(1.-nz*.85);float ev=" N("n*.42+.5+vec2(t*.004,q.y*.1)") ",lt=-n.x*.5-n.y*.75,sp=max(lt,0.);sp*=sp;sp*=sp;sp*=sp;"
  RI "ev=ev*.6+.4*" N("n*1.1+.2-vec2(0.,t*.006)") ";sp+=pow(max(n.x*.7-n.y*.5,0.),14.)*.5;" RX
  "vec3 mt=mix(vec3(.26,.070,.030),vec3(.36,.41,.54),smoothstep(-.16,.10,-n.y+(ev-.5)*.7))*(.25+1.5*ev)+vec3(1.3,1.2,1.1)*sp*1.3+vec3(.95,.30,.08)*max(-lt-.45,0.)*1.2;mt*=.22+.78*smoothstep(1.,1.22,f);"
  "float z=" N("q*1.3+vec2(0.,t*.01)") ";vec3 c=r<.445?vec3(.085,.028,.018)*(.5+z)+vec3(.60,.22,.045)*exp(-(.5-q.y)*3.2)*.55+vec3(.55,.24,.10)*min(f,1.)*.30:vec3(.016,.012,.028)*(.5+z*1.5)+vec3(.30,.11,.03)*exp(-max(r-.445,0.)*5.)*.5;c=mix(c,mt,smoothstep(.96,1.04,f)*step(r,.445));c+=vec3(.75,.80,.95)*exp(-abs(r-.445)*130.)*(.16+.5*pow(max(-q.x-q.y,0.)/r*.71,6.));c*=A.w;" END,
  // the henge: a day and a night in less than a minute, over and over; sun and moon cross, the sky goes through its colours and the clouds race. B: where the sun or the moon stands, how high, how much night it is; D: the colour overhead
  "void main(){" P "float t=A.x,hz=.70;vec2 q=vec2(p.x+A.z*.2,U.y),d=q-B.xy;float r=length(d),n=" N("vec2(q.x*.35+t*.035,q.y*1.3)") "*.6+" N("vec2(q.x*.9+t*.060,q.y*3.1+.2)") "*.4,e=smoothstep(.45,.70,n);"
  RI "n=n*.85+.15*" N("vec2(q.x*2.7+t*.11,q.y*8.)") ";e=smoothstep(.45,.70,n);" RX
  "vec3 hc=mix(vec3(1.15,.40,.11),vec3(.09,.15,.30),B.w)*(.30+.70*(1.-B.z)),c=mix(D.rgb,hc,pow(clamp(q.y/hz,0.,1.),2.5));vec2 sq=vec2(q.x*.8+q.y*.6,q.y*.8-q.x*.6)*34.+t*.25;c+=vec3(.9,.95,1.)*step(.975,fract(" H("floor(sq)*vec2(.137,.093)") "*7.))*B.w*step(length(fract(sq)-.5),.085)*(1.-e);"
  "c+=mix(vec3(1.35,.85,.42),vec3(.75,.85,1.),B.w)*(smoothstep(.052,.046,r)+.38*exp(-r*5.)*(1.-.5*B.w));c=mix(c,mix(D.rgb*.55,hc*1.25,.35+.65*smoothstep(.5,.9,n))*(.55+.7*exp(-r*3.)),e*.78);"
  "if(q.y>hz){float z=1./(q.y-hz+.04),gr=" N("vec2(q.x*z*.5,z*.9)") ";c=mix(vec3(.018,.026,.018),hc*.40,.22+.30*gr)*(.45+.55*(1.-B.w*.6))+mix(vec3(1.2,.6,.25),vec3(.5,.6,.8),B.w)*exp(-abs(q.x-B.x)*4.5)*exp(-(q.y-hz)*6.)*.30*(.4+gr);}c*=A.w;" END,
  // the whispering field: grass to the sky's edge under a great moon, and the wind going through it in long waves
  "\n#ifdef RICH\n#define NG 5\n#else\n#define NG 3\n#endif\n"
  "void main(){" P "float t=A.x;vec2 q=vec2(p.x,U.y);float r=length(q-vec2(-.30-A.z*.1,.32)),n=" N("vec2(q.x*.35+t*.005,q.y*1.6)") "*" N("vec2(q.x*.9-t*.008,q.y*3.3)") ";vec3 c=mix(vec3(.010,.016,.045),vec3(.05,.10,.16),q.y*1.3)+vec3(.80,.86,.78)*(smoothstep(.112,.106,r)*(.30+1.1*" N("q*1.3+.3") ")+.25*exp(-r*3.5))+vec3(.10,.13,.20)*n*2.5;"
  "for(int j=0;j<NG;j++){float k=float(j)/float(NG-1),dn=mix(60.,22.,k),x=(q.x+A.z*(.3+.9*k))*dn+k*13.7,i=floor(x),f=fract(x)-.5,h=fract(" H("vec2(i*.137,k*.31+.1)") "*5.),wn=" N("vec2(i/dn*.30-t*.09,k*.23+.2)") ",ba=.74+.30*k,s=(ba-q.y)/((.10+.22*k)*(.28+.72*h)),m=step(abs(f-(wn-.42)*1.6*s*s),.30*(1.-s)+.03)*step(0.,s)*step(s,1.);"
  "vec3 g=mix(vec3(.055,.125,.140),vec3(.004,.014,.020),k)*(.5+h)+vec3(.55,.72,.66)*wn*wn*s*(1.-.55*k);"
  RI "g+=vec3(.7,.8,.7)*step(.85,s)*step(.5,h)*wn*.5;c=mix(c,vec3(.06,.11,.12),exp(-abs(q.y-ba+.04)*22.)*.22*wn);" RX
  "c=mix(c,g,m);c=mix(c,mix(vec3(.040,.090,.100),vec3(.003,.010,.016),k),step(ba,q.y));}c*=A.w;" END,
  // the endless stair: flights behind flights, each going its own way up, a torch at every pier; one climbs and never arrives. B: how far one has climbed
  "\n#ifdef RICH\n#define NL 4\n#else\n#define NL 2\n#endif\n"
  "void main(){" P "float t=A.x;vec3 c=vec3(.010,.014,.036)+vec3(.045,.055,.11)*" N("p*.7+vec2(0.,t*.004)") ";"
  "for(int j=0;j<NL;j++){float k=float(j+1)/float(NL),dr=mod(float(j+NL),2.)*2.-1.,sc=mix(5.4,1.9,k),ta=B.x*(.4+.6*k);vec2 w=vec2((p.x*dr+A.z*k)*sc+ta+float(j)*1.3,(U.y-.62)*sc-ta*.6-float(j)*.78+(1.-k)*2.9);float b=fract((w.y+floor(w.x*4.)*.15)/1.7)*1.7,fx=fract(w.x*4.),px=fract(w.x*.5),fl=max(1.-(b-.26)*3.2,0.),pw=.07+.13*fl*fl,sl=step(b,.26),pl=step(.26,b)*step(abs(px-.5),pw);"
  "float dx=(px-.5)*2.,dy=b-.40,tl=exp(-(dx*dx*11.+dy*dy*20.))*(.75+.35*" N("vec2(t*.8+k*3.,floor(w.x*.5)*.37)") ");vec3 st=vec3(.15,.16,.24)*(sl*(1.-b*2.2)*(.75+.25*step(.12,fx))+pl*(.38+.5*abs(px-.5)/pw))+vec3(.55,.60,.80)*sl*exp(-b*46.)*.5;"
  RI "st*=.7+.6*" N("w*.45") ";st+=vec3(.30,.32,.45)*sl*step(fx,.06)*.25;" RX
  "st+=vec3(1.25,.55,.14)*tl*(.25+.75*(sl+pl));c=mix(c,st*(.30+.70*k),(sl+pl)*(.40+.60*k));c+=vec3(1.1,.45,.10)*tl*.10*k;}c*=A.w;" END,
  // the ascension: a tower without a top, its lit windows winding up it, and a moon behind the clouds; what winds round it is drawn over this
  "void main(){" P "float t=A.x;vec2 q=vec2(p.x+A.z*.3,U.y);float xn=(p.x+A.z*.55)/(.105+.03*U.y),r=length(q-vec2(.42,.22)),n=" N("vec2(q.x*.35+t*.006,q.y*1.3)") "*.6+" N("vec2(q.x*.9-t*.009,q.y*3.+.3)") "*.4;"
  RI "n=n*.85+.15*" N("vec2(q.x*2.8+t*.02,q.y*8.)") ";" RX
  "vec3 c=mix(vec3(.012,.014,.045),vec3(.06,.05,.13),q.y)+vec3(.80,.85,1.)*(smoothstep(.075,.069,r)+.30*exp(-r*4.));c=mix(c,vec3(.035,.035,.075)+vec3(.45,.50,.70)*smoothstep(.5,.85,n)*exp(-r*2.2),smoothstep(.40,.65,n)*.85);"
  "if(abs(xn)<1.){float z=sqrt(1.-xn*xn),th=xn*(1.+xn*xn*.35),v=(U.y-.07*z*(1.2-U.y))*30.;vec2 bk=vec2(th*5.+.5*mod(floor(v),2.),v),bf=fract(bk);float m=smoothstep(0.,.08,min(bf.x,1.-bf.x))*smoothstep(0.,.12,min(bf.y,1.-bf.y)),s=" H("floor(bk)*vec2(.137,.093)") ",wv=floor(v/3.),wn=step(abs(fract(th*.5-wv*.17+.5)-.5),.055)*step(.25,fract(v/3.))*step(fract(v/3.),.80);"
  "vec3 st=vec3(.10,.10,.155)*(.4+s)*(.3+.7*m)*(.10+.90*max(xn*.55+z*.45,0.))*1.7;"
  RI "st*=1.+(" N("bk*.11") "-" N("bk*.11+vec2(.006,.009)") ")*7.;st+=vec3(.9,.45,.12)*exp(-abs(fract(th*.5-wv*.17+.5)-.5)*14.)*step(.1,fract(v/3.))*.16;" RX
  "st=mix(st,vec3(1.25,.62,.16)*(.55+.55*" N("vec2(t*.6,wv*.31)") "),wn);c=mix(c,st,smoothstep(1.,.96,abs(xn)));}c=mix(c,vec3(.055,.055,.10)*(.6+n),smoothstep(.74,1.05,U.y)*.85);c*=A.w;" END};
enum { SK_MOON, SK_EYE, SK_RIFT, SK_ROSE, SK_SILK, SK_DRIVE, SK_FORGE, SK_FALL, SK_NAVE, SK_MIST, SK_MAEL, SK_HEART, SK_VIGIL, SK_LADDER, SK_TOLL, SK_FROST, SK_INK, SK_PLATE, SK_KALEID, SK_SEALS, SK_WITCH, SK_BEACON, SK_ORGAN, SK_COMET, SK_COLOSS, SK_GLORY, SK_LITANY, SK_DUSK, SK_FLEET, SK_GEODE, SK_TARN, SK_LABY, SK_CITY, SK_THORN, SK_FLASK, SK_HENGE, SK_FIELD, SK_STAIR, SK_ASCENT, SK_N };
#undef P
#undef N
#undef H
#undef NS
static int nn(int few, int many) { return rich() ? many : few; }      // how many of something are drawn: more on a Pi 5, whose chip is several times a Pi 3's
static const char *prog(int i) { static char *R[SK_N]; if (!rich()) return F[i]; if (!R[i] && (R[i] = malloc(strlen(F[i]) + 16))) strcat(strcpy(R[i], "\n#define RICH\n"), F[i]); return R[i] ? R[i] : F[i]; }
static float cam, wide_; static void light(int i, float b0, float b1, float b2, float b3, float d0, float d1, float d2, float d3) { effect(i, prog(i), (float[12]){T, wide_, cam, 1, b0, b1, b2, b3, d0, d1, d2, d3}); }

// ---- what is drawn over them: W by H units, H is 360 ----
static void bird(float x, float y, float s, float f, Col c) { for (int k = -1; k < 2; k += 2) { push(); turn((float)k * (.25f + .75f * f), x, y); box(k < 0 ? x - s : x, y - s * .10f, s, s * .20f, s * .10f, c); pop(); } }
static void moon_(float W, float H) {
  light(SK_MOON, .30f - cam * .12f, .335f, .235f, 0, 0, 0, 0, 0); float t = T;
  for (int i = 0; i < 9; i++) { float s = .7f + hash(i) * .8f, x = fmodf(hash(i + 9) * W + t * (9 + 5 * s) + sinf(t * .3f + (float)i) * 12, W + 60) - 30, y = H * (.14f + .30f * hash(i + 20)) + sinf(t * .5f * s + (float)i * 2) * 9, f = sinf(t * (5.5f + 2 * s) + (float)i * 3) * (sinf(t * .4f + (float)i) > -.3f ? 1 : .15f); bird(x, y, 5.5f * s, f, 0x0a0308ff); }
}
static float gx, gy, tx_, ty_, looks, blink = 9, wide_eye = .03f; static void eye(float W, float H, float lookx) {
  static float was = 1e9f; if (T > looks || fabsf(lookx - was) > 30) { bool you = fabsf(lookx - was) > 30 && was < 1e8f; was = lookx; looks = T + (you ? 2.2f : .7f + 3 * hash((int)(T * 7))); tx_ = you ? hold(lookx * .00022f - .10f, -.16f, .16f) : (hash((int)(T * 11)) - .5f) * .34f; ty_ = you ? .075f : (hash((int)(T * 13)) - .5f) * .12f; if (hash((int)(T * 17)) > .55f || you) blink = T; }      // (it looks after whoever goes along the tiles)
  ease(&gx, tx_, 13); ease(&gy, ty_, 13); float b = T - blink, open = 1; if (b >= 0 && b < .34f) open = 1 - sinf(b / .34f * 3.14159f); open *= .93f + .05f * sinf(T * .6f); ease(&wide_eye, .022f + .020f * (.5f + .5f * sinf(T * .43f)) + (T - looks > -.4f ? .012f : 0), 3); light(SK_EYE, gx, gy, open, wide_eye, 0, 0, 0, 0); (void)W; (void)H;
}
static void rift(float W, float H) {
  static float at, run, zap; if (T > at) { at = T + .06f + (hash((int)(T * 9)) > .82f ? 1.4f + 2 * hash((int)(T * 5)) : .05f); run = hash((int)(T * 31)); zap = T; } float s = .55f + .45f * hash((int)(T * 23)), k = T - zap < .3f ? s * (1 - (T - zap) / .3f) : 0;
  light(SK_RIFT, .55f + .10f * sinf(T * .37f) + .05f * sinf(T * 1.3f), .85f + .15f * sinf(T * .9f) + k * .3f, run, k, 0, 0, 0, 0);
  for (int i = 0; i < 34; i++) { float l = fmodf(T * (.10f + .10f * hash(i)) + hash(i + 50), 1), side = hash(i + 7) > .5f ? 1 : -1, y = H * (hash(i + 90) * .9f + .05f) - 26 * l * l, x = W * .5f + (.10f + (hash(i + 13) - .5f) * .2f - cam) * H + side * (8 + 150 * l * (1.4f - l) * (.5f + hash(i + 3))), a = sinf(l * 3.14159f); push(); turn(T * (1 + hash(i)) * side, x, y); box(x - 1.5f, y - 1, 1 + 2.5f * hash(i + 2), 2, 0, glow(mix(0x7030d0ff, 0xf0d0ffff, hash(i + 4)), a * .8f)); pop(); }
}
static void rose(float W, float H) {
  light(SK_ROSE, .34f - cam * .4f, .400f, .335f, T * .0045f, 0, 0, 0, 0);
  for (int i = 0; i < 40; i++) { float x = fmodf(hash(i) * W + T * 3 * (hash(i + 8) - .3f) + sinf(T * .3f + (float)i) * 9 + W, W), y = fmodf(hash(i + 60) * H + T * 2.2f * (.4f + hash(i + 5)), H), d = x / W; halo(x, y, 1.6f + hash(i + 2), glow(0xffd8b0ff, (.10f + .30f * hash(i + 3)) * (.5f + .5f * sinf(T * .9f + (float)i * 2)) * (1.1f - d))); }
}
static void silk(float W, float H) {
  Col c = scene_tone(2.1f); light(SK_SILK, (float)(c >> 24) / 255 * .8f + .05f, (float)(c >> 16 & 255) / 255 * .55f + .03f, (float)(c >> 8 & 255) / 255 * .75f + .08f, 0, .10f, .035f, .26f, 0);
  for (int i = 0; i < 46; i++) { float s = .4f + hash(i), x = fmodf(hash(i + 3) * W + T * 6 * s - cam * H * s * .5f + W * 9, W), y = H * (.30f + .50f * hash(i + 33)) + sinf(T * .35f * s + (float)i) * 22, b = .5f + .5f * sinf(T * (.7f + s) + (float)i * 2.4f); disc(x, y, .5f + .7f * s, glow(0xffe6f6ff, b * b * .55f)); }
}
static void drive(float W, float H) {
  light(SK_DRIVE, 0, .385f, .235f, T * 1.35f, 0, 0, 0, 0);
  for (int i = 0; i < 40; i++) { float x = hash(i) * W, y = hash(i + 70) * H * .36f; if (hypotf(x - W / 2, y - H * .385f) > H * .30f) box(x, y, 1, 1, .5f, glow(0xffe0e8ff, (.2f + .6f * hash(i + 4)) * (.6f + .4f * sinf(T * (1 + hash(i)) + (float)i)))); }
  for (int i = 0; i < 12; i++) { float z = fmodf(hash(i) * 6 + (float)(i / 2) - T * 1.35f / 4.2f + 6000, 6) + .16f, y = H * .56f + H * .135f / z, s = H * .062f / z, side = i & 1 ? 1 : -1, x = W / 2 - cam * .9f * H / 1 + side * H * .37f / z; if (y > H * 1.6f || z < .2f) continue; float a = smooth(6, 4.4f, z), h = s * (6.4f + 2 * hash(i + 3)); Col ink = alpha(0x07020aff, a); Col rim = mix(ink, alpha(0xc83048ff, a), .55f); float w = s * .30f, d = side;      // a tower: a foot, a shaft that narrows, a ledge, a spire on it and four small ones; the side to the sun is lit
    box(x - w * 1.5f, y - h * .06f, w * 3, h * .06f, 0, ink); skin(V2(x - w * 1.15f, y), V2(x + w * 1.15f, y), V2(x - w * .8f, y - h * .62f), ink, ink, ink); skin(V2(x + w * 1.15f, y), V2(x + w * .8f, y - h * .62f), V2(x - w * .8f, y - h * .62f), ink, ink, ink); bar(x - d * w * 1.12f, y, x - d * w * .78f, y - h * .62f, w * .13f, rim, rim);
    box(x - w * 1.25f, y - h * .65f, w * 2.5f, h * .035f, 0, ink); box(x - w * 1.25f, y - h * .65f, w * 2.5f, h * .006f, 0, rim); for (int k = -1; k < 2; k += 2) skin(V2(x + (float)k * w * 1.2f, y - h * .64f), V2(x + (float)k * w * .72f, y - h * .64f), V2(x + (float)k * w * .98f, y - h * .77f), ink, ink, ink); skin(V2(x - w * .74f, y - h * .64f), V2(x + w * .74f, y - h * .64f), V2(x, y - h), ink, ink, ink); bar(x - d * w * .72f, y - h * .64f, x, y - h, w * .11f, rim, rim);
    box(x - w * .20f, y - h * .55f, w * .40f, h * .12f, w * .2f, alpha(0xffb850ff, a)); halo(x, y - h * .49f, s * 1.1f, glow(0xe06a28ff, a * .7f)); }      // (spires go by on both sides, a lamp in each)
}
static void forge(float W, float H) {
  light(SK_FORGE, 0, 0, 0, 0, 0, 0, 0, 0);
  for (int i = 0; i < 44; i++) { float s = .5f + hash(i), l = fmodf(T * .07f * s + hash(i + 40), 1), x = fmodf(hash(i + 80) * W + sinf(T * s + (float)i) * 16 * l - cam * H * .3f + W * 9, W), y = H * (1.02f - l * (.7f + .4f * hash(i + 11))), a = sinf(l * 3.14159f) * (.6f + .4f * sinf(T * 7 * s + (float)i * 2)); float z = .6f + 1.1f * hash(i + 6); disc(x, y, z, glow(mix(0xff5a18ff, 0xffd070ff, hash(i + 3)), a)); if (z > 1.2f) halo(x, y, 9, glow(0xd03a10ff, a * .5f)); }
}
static void fall(float W, float H) {
  float x = .10f * sinf(T * .21f) + .05f * sinf(T * .53f) - cam * .25f, y = .07f * sinf(T * .29f + 1); light(SK_FALL, x, y, .06f * sinf(T * .07f) + T * .004f, T * 1.3f, .86f + .10f * sinf(T * 7.3f) * sinf(T * 4.1f), 0, 0, 0);
  for (int i = 0; i < 40; i++) { float l = fmodf(T * (.16f + .10f * hash(i)) + hash(i + 40), 1), a = hash(i + 5) * PI2 + .3f * l, r = H * (.05f + 1.1f * l * l), px = W / 2 + x * H * (1 - l) + cosf(a) * r, py = H * .43f + y * H * (1 - l) + sinf(a) * r; push(); turn(a - 1.5708f, px, py); box(px - .4f - .5f * l, py, .8f + l, 2 + 13 * l * l, .5f, glow(0xffb890ff, .5f * l * (1.2f - l) * 2)); pop(); }
}
static Tex gear[3]; static void gears_made(void) {      // three wheels, drawn once: teeth, a rim, spokes, a hub
  if (gear[0].id) return; static const struct { int teeth, spokes; float rim, hub; } G[3] = {{32, 6, .74f, .20f}, {18, 4, .66f, .26f}, {48, 8, .82f, .15f}}; enum { S = 256 }; unsigned char *b = malloc(S * S * 4); if (!b) return;
  for (int g = 0; g < 3; g++) { for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) { float v = 0; for (int k = 0; k < 4; k++) { float u = ((float)x + (k & 1 ? .75f : .25f)) / S * 2 - 1, w = ((float)y + (k & 2 ? .75f : .25f)) / S * 2 - 1, r = sqrtf(u * u + w * w), a = atan2f(w, u) / PI2, t = fabsf(a * (float)G[g].teeth - roundf(a * (float)G[g].teeth)), out = t < .25f - (r - .86f) * .6f ? .97f : .87f, q = a * (float)G[g].spokes, d = fabsf(q - roundf(q)) / (float)G[g].spokes * PI2 * r; bool hole = r < .075f, in = r < out && (r > G[g].rim || r < G[g].hub || d < .055f + .03f * (1 - r)) && !hole, slot = r > G[g].rim + .045f && r < G[g].rim + .06f; if (in && !slot) v += .25f; } unsigned char *o = b + (y * S + x) * 4; o[0] = o[1] = o[2] = o[3] = (unsigned char)(v * 255); } gear[g] = tex_from(S, S, b); } free(b);
}
static void wheel(int g, float x, float y, float r, float a, Col dark, Col lit_) { for (int k = 0; k < 2; k++) { float o = k ? 0 : r > 90 ? 1.6f : 1; push(); turn(a, x - o, y - o); pic(&gear[g], x - o - r, y - o - r, r * 2, r * 2, 0, k ? dark : lit_); pop(); } }
static void clock_(float W, float H) {
  gears_made(); float t = T, cx = W * .5f - cam * H * .30f, cy = H * .40f, r = H * .315f, k = fmodf(t, 1), tick = floorf(t) + (k < .16f ? (k / .16f) * (1 + .5f * sinf(k / .16f * 3.14159f)) : 1); light(SK_MIST, (cx - W / 2) / H, .40f, 2.0f, .8f, .95f, .40f, .10f, .30f);
  wheel(2, W * .16f - cam * H * .1f, H * .20f, 118, tick * .034f, 0x1c1022ff, 0x5a3218ff); wheel(0, W * .87f - cam * H * .1f, H * .66f, 136, -tick * .030f, 0x1a0e20ff, 0x54301aff); wheel(1, W * .93f - cam * H * .1f, H * .12f, 62, tick * .060f, 0x180d1eff, 0x4a2a18ff);
  halo(cx, cy, r * 1.55f, glow(0xf08a30ff, .42f + .05f * sinf(t * 2.1f))); disc(cx, cy, r, 0xe0a558ff); box2(cx - r, cy - r, r * 2, r * 2, r, 0xffe4a840, 0x60200cb0); disc(cx, cy, r * .74f, 0xf0c078b0);      // the face, its light behind it
  push(); turn(tick * .02f, cx, cy); pic(&gear[2], cx - r * .70f, cy - r * .70f, r * 1.4f, r * 1.4f, 0, 0x3a160a40); pop(); rule(cx - r, cy - r, r * 2, r * 2, r, 5, 0x1a0a0cff); rule(cx - r * .76f, cy - r * .76f, r * 1.52f, r * 1.52f, r * .76f, 1.4f, 0x2a100cd0);
  for (int i = 0; i < 60; i++) { float a = (float)i / 60 * PI2, l = i % 5 ? .045f : .17f, w = i % 5 ? 1 : i % 15 ? 3.4f : 5; push(); turn(a, cx, cy); box(cx - w / 2, cy - r * .955f, w, r * l, 0, 0x260e0cff); pop(); }
  char c[24]; clock_text(c, sizeof c); int hh = 0, mm = 0; bool told = sscanf(c, "%d:%d", &hh, &mm) == 2; float m = told ? (float)mm + (tick - floorf(tick / 60) * 60) / 60 * 0 : fmodf(t * .4f, 60), h = told ? (float)(hh % 12) + m / 60 : fmodf(t * .4f / 60 + 7, 12), hand[2] = {h / 12 * PI2, m / 60 * PI2};      // (it tells the time, once the network has told it to the console)
  for (int j = 0; j < 2; j++) { float l = r * (j ? .86f : .56f), w = j ? 5 : 8; push(); turn(hand[j], cx, cy); box(cx - w / 2 + 2, cy - l + 3, w, l + r * .16f, w / 2, 0x00000050); box(cx - w / 2, cy - l, w, l + r * .16f, w / 2, 0x180609ff); push(); turn(.7854f, cx, cy - l * .80f); box(cx - w * .8f, cy - l * .80f - w * .8f, w * 1.6f, w * 1.6f, 0, 0x180609ff); pop(); pop(); }
  push(); turn(tick / 60 * PI2, cx, cy); box(cx - .8f, cy - r * .90f, 1.6f, r * 1.12f, 0, 0xa81a22ff); pop(); disc(cx, cy, 9, 0x180609ff); disc(cx, cy, 4, 0xe0a558ff);
  float s = sinf(t * 3.14159f) * .16f; push(); turn(s, cx, cy + r * .6f); box(cx - 2, cy + r, 4, H * .30f, 0, 0x120709ff); disc(cx, cy + r + H * .30f, 19, 0x120709ff); disc(cx - 1.5f, cy + r + H * .30f - 1.5f, 15, 0x7a4a1eff); disc(cx, cy + r + H * .30f, 14, 0x2a120cff); pop();
  wheel(0, W * .02f - cam * H * .55f, H * .92f, 158, -tick * .042f, 0x07040aff, 0xb0702cff); wheel(1, W * .245f - cam * H * .55f, H * 1.02f, 74, tick * .0747f + .10f, 0x07040aff, 0x9a6026ff); wheel(2, W * 1.0f - cam * H * .55f, H * 1.0f, 150, tick * .028f, 0x07040aff, 0xa86a2aff);
  for (int i = 0; i < 26; i++) { float x = fmodf(hash(i) * W + T * 2.5f + sinf(T * .4f + (float)i) * 8, W), y = fmodf(hash(i + 50) * H - T * 2 * (.5f + hash(i)) + H * 900, H); disc(x, y, .7f, glow(0xffc878ff, .4f * (.5f + .5f * sinf(T + (float)i * 2)))); }
}
static void nave(float W, float H) {
  light(SK_NAVE, 0, 0, 0, 0, 0, 0, 0, 0);
  for (int j = 0; j < 5; j++) { float s = 7 + 11 * hash(j), x = fmodf(hash(j + 3) * W + T * (1.5f + 2 * hash(j)) - cam * H * .4f + W * 9, W + 80) - 40, u = T * (.9f + .3f * hash(j + 1)) + (float)j * 2, y = H * (.24f + .42f * hash(j + 20)) + sinf(T * .16f + (float)j) * 24 - 5 * sinf(u), q = .5f + .5f * sinf(u); halo(x, y, s * 4.5f, glow(0x2ab8a8ff, .24f + .16f * q)); float w = s * (1.05f - .25f * q), h = s * (.62f + .25f * q); box2(x - w, y - h, w * 2, h * 1.7f, w * .8f < h ? w * .8f : h, glow(0xb8fff0ff, .45f), glow(0x3aa8c0ff, .16f)); for (int k = -2; k < 3; k++) { float ax = x + (float)k * w * .36f, ay = y + h * .6f; for (int n = 0; n < 6; n++) { float bx = ax + sinf(u - (float)n * .6f + (float)k) * (1 + (float)n) * s * .06f, by = ay + s * .42f; bar(ax, ay, bx, by, .9f, glow(0x90f0e0ff, .34f - .05f * (float)n), glow(0x90f0e0ff, .29f - .05f * (float)n)); ax = bx; ay = by; } } }
  for (int i = 0; i < 30; i++) { float s = .6f + 2.4f * hash(i) * hash(i + 1), l = fmodf(T * (.05f + .03f * s) + hash(i + 40), 1), g = floorf(hash(i + 9) * 5), x = W * (.12f + .19f * g) + (hash(i + 80) - .5f) * 24 + sinf(T * 2 + (float)i * 2) * 3 * l - cam * H, y = H * (1.02f - 1.06f * l); rule(x - s, y - s, s * 2, s * 2, s, .6f, glow(0xb0fff0ff, .55f)); box(x - s * .5f, y - s * .5f, s * .5f, s * .5f, s * .25f, glow(0xffffffff, .5f)); }
}
static void chart(float W, float H) {
  light(SK_MIST, .10f - cam * .2f, .42f, 2.5f, 1.2f, .13f, .045f, .42f, .55f); float cx = W * .5f + (.10f - cam * .5f) * H, cy = H * .42f, t = T * .012f;
  for (int i = 0; i < 150; i++) { float r = H * (.05f + .98f * sqrtf(hash(i))), a = hash(i + 200) * PI2 + t, x = cx + cosf(a) * r, y = cy + sinf(a) * r, z = hash(i + 77), b = (.25f + .6f * z) * (.65f + .35f * sinf(T * (.8f + 2 * hash(i + 6)) + (float)i)); if (x < -9 || y < -9 || x > W + 9 || y > H + 9) continue; if (z > .93f) { halo(x, y, 9, glow(0x8a90ffff, b * .6f)); box(x - 5, y - .4f, 10, .8f, 0, glow(0xffffffff, b * .5f)); box(x - .4f, y - 5, .8f, 10, 0, glow(0xffffffff, b * .5f)); } disc(x, y, .5f + .7f * z, glow(mix(0xffd8b0ff, 0xb8c8ffff, hash(i + 9)), b)); }
  static const signed char FIG[6][26] = {      // x, y, x, y ... the lines between them; -99 ends: a crown, the V, a blade, an ace, a moon, a bell
    {-9, 6, -10, -5, -5, 1, 0, -8, 5, 1, 10, -5, 9, 6, -9, 6, -99}, {-9, -8, -4, -8, 0, 5, 5, -8, 9, -8, 1, 10, -1, 10, -9, -8, -99}, {0, -12, 2, 4, 6, 5, 1, 6, 1, 11, -1, 11, -1, 6, -6, 5, -2, 4, 0, -12, -99}, {0, -10, 8, 0, 6, 5, 1, 3, 3, 9, -3, 9, -1, 3, -6, 5, -8, 0, 0, -10, -99}, {4, -9, -3, -7, -7, 0, -4, 7, 4, 9, -1, 4, -2, -3, 4, -9, -99}, {-7, 6, -5, -4, -2, -8, 0, -10, 2, -8, 5, -4, 7, 6, -7, 6, -99}};
  for (int f = 0; f < 6; f++) { float a = (float)f / 6 * PI2 + t * 1.6f + .4f, r = H * (f & 1 ? .37f : .57f), x0 = cx + cosf(a) * r * 1.25f, y0 = cy + sinf(a) * r * .80f, on = smooth(0, .25f, fmodf(T * .045f + (float)f / 6, 1)) * (1 - smooth(.80f, 1, fmodf(T * .045f + (float)f / 6, 1))); int n = 0; while (FIG[f][n * 2] != -99) n++; for (int i = 0; i + 1 < n; i++) { float k = hold(on * (float)n - (float)i, 0, 1), z = 4.1f, x = x0 + (float)FIG[f][i * 2] * z, y = y0 + (float)FIG[f][i * 2 + 1] * z, u = x0 + (float)FIG[f][i * 2 + 2] * z, v = y0 + (float)FIG[f][i * 2 + 3] * z; if (k > 0) bar(x, y, x + (u - x) * k, y + (v - y) * k, .9f, alpha(0xe8b860ff, .75f * on), alpha(0xe8b860ff, .75f * on)); disc(x, y, 1.5f, glow(0xffe8c0ff, .35f + .65f * on)); halo(x, y, 6, glow(0xe0a050ff, .15f + .4f * on)); } }
  for (int j = 0; j < 3; j++) { float r = H * (.20f + .26f * (float)j), a = T * (j & 1 ? -.020f : .014f) * (float)(3 - j); rule(cx - r, cy - r, r * 2, r * 2, r, j == 1 ? 1.6f : .9f, 0xc08a3cb0); int n = j == 0 ? 24 : j == 1 ? 72 : 48; for (int i = 0; i < n; i++) { float l = i % 6 ? 3 : 8; push(); turn(a + (float)i / (float)n * PI2, cx, cy); box(cx - .4f, cy - r, .8f, l, 0, i % 6 ? 0xc08a3c80 : 0xe8b860e0); pop(); } float pa = a * 7 + (float)j * 2, px = cx + cosf(pa) * r, py = cy + sinf(pa) * r; halo(px, py, 12, glow(0xe0a040ff, .8f)); disc(px, py, 2.6f + (float)(j == 1), 0xffe4b0ff); }      // the astrolabe, a wanderer on each of its rings
  halo(cx, cy, 46, glow(0xe89038ff, .55f)); disc(cx, cy, 11, 0x07040dff); rule(cx - 11, cy - 11, 22, 22, 11, 1.6f, 0xffd890ff);
}
static float big; static void coil(float t, float back, float W, float H, float *x, float *y) {      // it crosses the sky, now near, now far, and comes again the other way
  float n = floorf(t / 13), u = t - n * 13; int k = (int)n; float way = k & 1 ? -1 : 1; big = k % 3 == 0 ? 1.12f : k % 3 == 1 ? .58f : .86f; float along = u * (W + 700) / 13 - 40 - back * big, q = along / (150 + 60 * big) + (float)k * 1.7f; *x = (way > 0 ? along : W - along) - cam * H * .4f * big; *y = H * (.27f + .15f * hash(k + 3)) + (sinf(q) * 38 + sinf(q * 2.3f + 1) * 9) * big;
}
static float flare; static void wing(float x, float y, float a, float up, float f, float k, bool far) {      // from the shoulder out: a bone to the wrist, four fingers from there, skin between them and back to the body
  float c = cosf(a), s = sinf(a), P_[7][2]; static const float G[7][2] = {{0, 0}, {-14, -46}, {66, -84}, {6, -104}, {-52, -84}, {-86, -46}, {-66, 6}}; for (int i = 0; i < 7; i++) { float u = G[i][0] * k, v = G[i][1] * k; if (i > 1) { float o = (float)(i - 1) * .10f, g = sinf(f - o); v = v * (.30f + .70f * g) + (1 - g) * 14 * k; u -= (1 - g) * 12 * k; } else if (i) v *= .55f + .45f * sinf(f); v *= up; P_[i][0] = x + u * c - v * s; P_[i][1] = y + u * s + v * c; }
  Col in = mix(far ? 0x0d1226ff : 0x0a0e20ff, 0x5a68a8ff, flare * .7f), out = mix(far ? 0x243058ff : 0x2e3c6cff, 0xc8d6ffff, flare * .8f), bone = mix(far ? 0x1a2240ff : 0x46568cff, 0xf0f6ffff, flare);
  for (int i = 2; i < 6; i++) { float m[2] = {(P_[i][0] + P_[i + 1][0]) / 2 * .82f + P_[1][0] * .18f, (P_[i][1] + P_[i + 1][1]) / 2 * .82f + P_[1][1] * .18f}; skin(P_[1], P_[i], m, in, out, mix(in, out, .5f)); skin(P_[1], m, P_[i + 1], in, mix(in, out, .5f), out); } skin(P_[1], P_[6], P_[0], in, out, in);
  bar(P_[0][0], P_[0][1], P_[1][0], P_[1][1], 5.5f * k, bone, bone); for (int i = 2; i < 6; i++) bar(P_[1][0], P_[1][1], P_[i][0], P_[i][1], 2.6f * k, bone, out); disc(P_[1][0], P_[1][1], 3.4f * k, bone);
}
static void wyrm(float W, float H) {
  static float at = 3; if (T > at) { at = T + 2.5f + 6 * hash((int)(T * 3)); flare = 1; } flare *= expf(-DT * (flare > .5f ? 6 : 3)); float t = T, mx = W * .5f + (.26f - cam * .1f) * H, my = H * .30f; light(SK_MIST, .26f - cam * .1f, .30f, 2.3f, 1, .24f + flare * .3f, .32f + flare * .3f, .62f + flare * .5f, .50f);
  halo(mx, my, 150, glow(0x9ab0e8ff, .40f)); disc(mx, my, 50, 0xe4ecffff); box2(mx - 50, my - 50, 100, 100, 50, 0x00000000, 0x5a70b078); static const float MARE[5][3] = {{-18, -14, 13}, {12, -22, 8}, {-6, 12, 16}, {22, 8, 9}, {-28, 14, 6}}; for (int i = 0; i < 5; i++) disc(mx + MARE[i][0], my + MARE[i][1], MARE[i][2], 0x9aacdc50);
  if (flare > .30f) { float x = W * (.12f + .76f * hash((int)(at * 5))), y = -4; for (int i = 0; i < 13; i++) { float u = x + (hash((int)(at * 7) + i) - .5f) * 40, v = y + H * .058f, k = (flare - .30f) * 1.4f; bar(x, y, u, v, 2.6f - .12f * (float)i, glow(0xe8f0ffff, k), glow(0xc8d8ffff, k)); if (i % 4 == 2) { float p = u, q = v; for (int j = 0; j < 4; j++) { float g = p + (hash((int)(at * 3) + i * 5 + j) - .5f) * 34 + (i & 8 ? 12 : -12), h = q + H * .035f; bar(p, q, g, h, 1.1f, glow(0xb0c4ffff, k * .7f), glow(0x8098ffff, k * .4f)); p = g; q = h; } } x = u; y = v; } halo(x, H * .30f, 190, glow(0x7088d0ff, (flare - .3f) * .5f)); }
  enum { SEG = 120, WING = 34 }; static float px[SEG + 1], py[SEG + 1]; for (int i = 0; i <= SEG; i++) coil(t + 3.5f, (float)i * 2.75f, W, H, &px[i], &py[i]); float f = t * 2.6f / (.6f + .4f * big);
  for (int i = SEG - 1; i >= 0; i--) { float x = px[i], y = py[i], a = atan2f(y - py[i + 1], x - px[i + 1]), up = cosf(a) >= 0 ? 1 : -1, u = 1 - (float)i / SEG, r = 16.5f * big * sinf(fminf(1, u * 1.25f + .02f) * 1.5708f) * (i < 24 ? .56f + .44f * (float)i / 24 : 1); Col b = mix(0x090c1aff, 0x56649aff, flare * .8f), rim = mix(0x43548aff, 0xe0e8ffff, flare * .9f);
    if (i == WING) wing(x, y - up * r * .4f, a, up, f + .5f, 1.12f * big, true); push(); turn(a, x, y); squash(1, up, x, y);
    if (i % 5 == 0 && i > 5 && i < 112) { float h = r * (.75f + .35f * hash(i)); push(); turn(-.75f, x, y - r * .7f); box2(x - r * .15f, y - r * .7f - h, r * .30f, h + r * .3f, r * .12f, rim, b); pop(); } box2(x - r * .62f, y - r, r * 1.24f, r * 2, r * .55f, rim, b); box(x - r * .66f, y - r * .84f, r * 1.32f, r * 1.80f, r * .55f, b); if (i % 3 == 0 && r > 6) box(x - r * .05f, y + r * .05f, r * .14f, r * .86f, r * .06f, mix(0x3a466cff, 0xb0c0f0ff, flare)); pop();
    if (i == WING - 3) wing(x, y - up * r * .5f, a, up, f, 1.30f * big, false);
    if (!i) { push(); turn(a, x, y); squash(1.12f * big, up * 1.12f * big, x, y); float q = 10; for (int k = 0; k < 3; k++) { push(); turn(-2.72f - .22f * (float)k, x + 1, y - q * .6f); box2(x + 1, y - q * .6f - 1.6f, 30 - (float)k * 8, 3.4f, 1.6f, rim, b); pop(); } push(); turn(.20f + .16f * sinf(t * .9f), x, y + 3); box2(x - 2, y + 2, 26, 5.5f, 2.6f, rim, b); for (int k = 0; k < 4; k++) box(x + 8 + (float)k * 4, y - 1, 1.2f, 4, .5f, 0xd8e0ffff); pop(); box2(x - 8, y - 10, 24, 18, 8, rim, b); box(x - 7, y - 8.5f, 23, 16, 7, b); box2(x + 6, y - 5, 25, 9.5f, 4, rim, b); box(x + 6, y - 3.6f, 24, 8, 3.6f, b); for (int k = 0; k < 5; k++) box(x + 12 + (float)k * 4, y + 3.2f, 1.2f, 4.2f, .5f, 0xd8e0ffff); halo(x + 9, y - 3.5f, 24, glow(0xff5020ff, .95f)); push(); turn(-.35f, x + 9, y - 3.5f); box(x + 6, y - 4.6f, 6.4f, 2.4f, 1.2f, 0xffd890ff); pop(); pop(); } }
  for (int i = 0; i < 16; i++) { float s = 60 + 70 * hash(i), d = hash(i + 30), x = fmodf(hash(i + 3) * (W + 300) + T * (5 + 9 * d) - cam * H * (.6f + d) + (W + 300) * 9, W + 300) - 150, y = H * (.68f + .36f * d); soft(x - s, y - s * .10f, s * 2, s * .22f, s * .1f, s * .85f, mix(0x141a34d0, 0x5060a0d0, flare * .7f * (1 - d))); }
  for (int i = 0; i < 70; i++) { float s = .6f + hash(i), x = fmodf(hash(i + 5) * (W + 80) - T * 60 * s + (W + 80) * 9000, W + 80), y = fmodf(hash(i + 95) * H + T * 330 * s, H + 20) - 10; push(); turn(.18f, x, y); box(x, y, .7f, 9 * s, 0, glow(0xa0b8f0ff, .20f + flare * .4f)); pop(); }
}
static void maelstrom(float W, float H) {
  static float at, fl; if (T > at) { at = T + 3 + 7 * hash((int)(T * 3)); fl = 1; } fl *= expf(-DT * 5); light(SK_MAEL, fl, 0, 0, 0, 0, 0, 0, 0); float cx = W / 2 + (.05f - cam * .3f) * H, cy = H * .54f;
  for (int i = 0; i < nn(16, 54); i++) { float l = fmodf(hash(i) * 2.7f + T * .0726f, 2.7f), r = .95f * expf(-l), a = hash(i + 30) * PI2 + (l * 1.05f + T * .04f) / 3 * PI2, x = cx + cosf(a) * r * H, y = cy + sinf(a) * r * H / 2.1f, s = (.5f + hash(i + 9)) * (.35f + 1.6f * r), on = smooth(0, .25f, l) * smooth(2.7f, 2.3f, l); push(); turn(atan2f(cosf(a) / 2.1f, -sinf(a)), x, y); box(x - 5 * s, y - 1.1f * s, 10 * s, 2.2f * s, s * .6f, alpha(0x080605ff, on)); pop(); halo(x, y, 7 * s, glow(0xa8d8e8ff, .22f * on)); }      // wreckage, riding the foam down
}
static void heart(float W, float H) {
  float u = fmodf(T + .4f, 1.7f), v = u - .30f, e = fminf(1, expf(-u * 5.5f) + (v > 0 ? .75f * expf(-v * 5.5f) : 0)); light(SK_HEART, e, u * .55f, expf(-u * 1.5f), .23f * (1 + .06f * e), 0, v > 0 ? v * .55f : 9, v > 0 ? .7f * expf(-v * 1.5f) : 0, 0);      // twice to a beat, as a heart does
  float cx = W / 2 - cam * .25f * H, cy = H * .45f; halo(cx, cy, 150 + 30 * e, glow(0xd02818ff, .16f + .26f * e));
  for (int i = 0; i < nn(40, 140); i++) { float a = hash(i) * PI2 + T * .02f * (hash(i + 3) - .5f), r0 = H * (.14f + .75f * hash(i + 60)), r = r0 + e * 9 * hash(i + 9) + sinf(T * .4f + (float)i) * 4, x = cx + cosf(a) * r, y = cy + sinf(a) * r * .9f; disc(x, y, .5f + hash(i + 5), glow(mix(0xff5030ff, 0xffd090ff, hash(i + 7)), (.15f + .6f * e) * (1.1f - r0 / H))); }
}
static void vigil(float W, float H) {
  light(SK_VIGIL, 0, 0, 0, 0, 0, 0, 0, 0);
  for (int i = 0; i < nn(30, 120); i++) { float s = .5f + hash(i), x = fmodf(hash(i + 3) * W + sinf(T * .3f * s + (float)i) * 14 + T * 2 * s - cam * H * .7f + W * 9, W), y = fmodf(hash(i + 40) * H - T * 3.5f * s + H * 900, H); disc(x, y, .4f + .6f * s, glow(0xffc070ff, .30f * (.5f + .5f * sinf(T * (1 + s) + (float)i * 2)))); }
}
static void ladder(float W, float H) {
  light(SK_LADDER, 0, 0, 0, 0, 0, 0, 0, 0); float cx = W / 2 - cam * .3f * H; int n = nn(3, 5);
  for (int k = 0; k < n; k++) { float ph = fmodf(T * .19f + (float)k / (float)n, 1), y = (.90f - .80f * ph) * H, w = (.03f + .33f * (.92f - y / H)) * H, on = 1 - ph * ph * ph * ph; for (int s = -1; s < 2; s += 2) { halo(cx + (float)s * w, y, 16, glow(0xc0a0ffff, .7f * on)); for (int j = 0; j < nn(3, 7); j++) { float q = fmodf(T * (1.3f + hash(j + k * 9)) + hash(j * 7 + k), 1), a = hash(j + k * 5 + (int)(T * (1.3f + hash(j + k * 9)) + hash(j * 7 + k)) * 13) * 3.1f; disc(cx + (float)s * (w + cosf(a) * q * 26), y - sinf(a) * q * 20 + q * q * 30, .8f, glow(0xe8d8ffff, on * (1 - q))); } } }      // where an arc stands on a rod it spits
  box2(cx - 70, H * .93f, 140, H * .08f, 4, 0x1a1420ff, 0x07050aff); box(cx - 70, H * .93f, 140, 1.2f, 0, 0x8a6a3cff); for (int s = -1; s < 2; s += 2) { disc(cx + (float)s * 10.8f, H * .925f, 7, 0x0c0a10ff); rule(cx + (float)s * 10.8f - 7, H * .925f - 7, 14, 14, 7, 1, 0x9a7a48c0); disc(cx + (float)s * 46, H * .965f, 5, 0x2a1c12ff); rule(cx + (float)s * 46 - 5, H * .965f - 5, 10, 10, 5, .8f, 0xb08a50ff); }
}
#define BP(u, v) V2(px + (u) * c - (v) * z, py + (u) * z + (v) * c)
static void bell(float px, float py, float a, float s, float clap, Col dark, Col rim) {      // hung at px, py and swung by a; its clapper lags behind
  float c = cosf(a), z = sinf(a), w0 = 0, y0 = 0, *k = BP(sinf(clap) * s * 1.12f, s * .3f + cosf(clap) * s * 1.12f), *o = BP(0, s * .3f); bar(o[0], o[1], k[0], k[1], 2.8f, dark, dark); disc(k[0], k[1], s * .12f, dark); int n = nn(8, 20);
  for (int i = 0; i <= n; i++) { float v = (float)i / (float)n, w = s * (.40f + .14f * v + .46f * v * v * v * v * v * v) * (i ? 1 : .55f), y = s * (.22f + v * 1.08f); if (i) { skin(BP(-w0, y0), BP(w0, y0), BP(-w, y), dark, dark, dark); skin(BP(w0, y0), BP(w, y), BP(-w, y), dark, dark, dark); skin(BP(-w0, y0), BP(-w0 * .78f, y0), BP(-w, y), rim, dark, rim); skin(BP(-w0 * .78f, y0), BP(-w * .78f, y), BP(-w, y), dark, dark, rim); } w0 = w; y0 = y; }
  float *l = BP(-s * 1.04f, s * 1.29f), *r = BP(s * 1.04f, s * 1.29f), *h = BP(0, s * .26f); bar(l[0], l[1], r[0], r[1], s * .08f, rim, mix(dark, rim, .25f)); bar(px, py, h[0], h[1], s * .26f, dark, dark);
}
#undef BP
static void toll(float W, float H) {
  static const float PX[3] = {-.54f, 0, .54f}, PY[3] = {.42f, .50f, .42f}, PER[3] = {2.3f, 3.4f, 1.9f}, SZ[3] = {40, 58, 34}; float age[3], ang[3]; for (int k = 0; k < 3; k++) { float ph = T / PER[k] + (float)k * .37f; ang[k] = .52f * sinf(ph * PI2); age[k] = fmodf(ph * 2 + .5f, 1) * PER[k] / 2; }      // a bell strikes at either end of its swing
  light(SK_TOLL, age[0], age[1], age[2], 0, 0, 0, 0, 0); float cx = W / 2 - cam * .4f * H;
  for (int i = 0; i < nn(12, 44); i++) { float a = hash(i) * PI2, g = age[1], r = 40 + g * (60 + 70 * hash(i + 5)), x = cx + cosf(a) * r * 1.5f, y = H * .46f + sinf(a) * r * .7f - g * 12, on = smooth(0, .15f, g) * smooth(1.7f, 1.0f, g); if (on > .01f) bird(x, y, 3.2f + 2 * hash(i + 2), sinf(T * 13 + (float)i * 2), alpha(0x0a0610ff, on)); }      // the great one startles the birds, every time
  for (int i = 0; i < nn(24, 70); i++) { float x = hash(i + 100) * W, y = hash(i + 200) * H * .5f; box(x, y, 1, 1, .5f, glow(0xffe8d8ff, (.2f + .5f * hash(i + 4)) * (.6f + .4f * sinf(T * (1 + hash(i)) + (float)i)) * (1 - y / (H * .5f)))); }
  box(0, 0, W, H * .085f, 0, 0x07040aff); box(0, H * .085f, W, 2, 0, 0x5a2a18ff); for (int k = 0; k < 3; k++) { float x = cx + PX[k] * H, y = PY[k] * H - SZ[k] * 1.33f; box(x - 2.5f, H * .085f, 5, y - H * .085f + 2, 0, 0x07040aff); bell(x, y, ang[k], SZ[k], .34f * cosf((T / PER[k] + (float)k * .37f) * PI2), 0x0b0710ff, 0xb86a2cff); }
  for (int s = -1; s < 2; s += 2) { float x = W / 2 + (float)s * (W / 2 - 22) - cam * H * .7f; box(x - 34, 0, 68, H, 0, 0x07040aff); box(x - (float)s * 34 - 1, 0, 2, H, 0, 0x5a2a18ff); for (int j = 0; j < 5; j++) box(x - 40, H * (.20f + .19f * (float)j), 80, 5, 0, 0x0b0710ff); }
}
static void hoar(float W, float H) {
  static float at = 6, bx, by, warm; if (T > at) { at = T + 9 + 9 * hash((int)(T * 3)); bx = (hash((int)(T * 5)) - .5f) * 1.1f; by = .25f + .5f * hash((int)(T * 7)); warm = 1; } warm *= expf(-DT * .22f); light(SK_FROST, .56f + .44f * sinf(T * .05f + .9f), bx, by, warm, 0, 0, 0, 0);
  for (int i = 0; i < nn(10, 36); i++) { float b = sinf(T * (.7f + hash(i)) + (float)i * 2.4f); if (b < .6f) continue; b = (b - .6f) * 2.5f; float x = hash(i + 4) * W, y = hash(i + 44) * H; halo(x, y, 7, glow(0xb0d0ffff, b * .5f)); box(x - 5 * b, y - .4f, 10 * b, .8f, 0, glow(0xffffffff, b * .7f)); box(x - .4f, y - 5 * b, .8f, 10 * b, 0, glow(0xffffffff, b * .7f)); }
}
static void ink(float W, float H) {
  light(SK_INK, 0, 0, 0, 0, 0, 0, 0, 0);
  for (int i = 0; i < nn(24, 90); i++) { float s = .5f + hash(i), x = fmodf(hash(i + 3) * W + sinf(T * .25f * s + (float)i) * 10 - cam * H * .5f * s + W * 9, W), y = fmodf(hash(i + 40) * H + T * 2.2f * s, H); disc(x, y, .4f + .5f * s, glow(0xa0f0e8ff, .22f * (.5f + .5f * sinf(T * s + (float)i * 2)) * (1.2f - y / H))); }
}
static void plate(float W, float H) {
  static const float M[8][2] = {{3, 5}, {2, 7}, {4, 7}, {1, 6}, {5, 8}, {3, 8}, {6, 7}, {2, 5}}; float u = T / 7 + .55f; int k = (int)u; float f = u - (float)k, m = smooth(0, .36f, f), sh = f < .36f ? sinf(f / .36f * 3.14159f) : 0; const float *a = M[k % 8], *b = M[(k + 1) % 8];
  light(SK_PLATE, a[0], a[1], b[0], b[1], m, sh, 0, 0);
  for (int i = 0; i < nn(20, 70); i++) { float x = hash(i + (int)(T * 3) * 7) * W, y = H * (.15f + .8f * hash(i + 50 + (int)(T * 3) * 3)); disc(x, y, .6f, glow(0xffe0a0ff, sh * .7f * hash(i + 9))); }      // grains thrown up while the note changes
}
static void kaleid(float W, float H) {
  light(SK_KALEID, T * .11f + 2 * sinf(T * .07f), T * .05f + 1.5f * cosf(T * .09f), T * .006f, 0, 0, 0, 0, 0); (void)W; (void)H;
  for (int i = 0; i < nn(0, 36); i++) { float a = ((float)i + .5f) / 36 * PI2 + T * .006f * PI2, b = .5f + .5f * sinf(T * 1.3f + (float)i * 1.9f); halo(W / 2 - cam * .2f * H + cosf(a) * H * .60f, H * .5f + sinf(a) * H * .60f, 5, glow(0xffe8c0ff, .5f * b * b)); }
}
static void seals(float W, float H) {
  light(SK_SEALS, 0, 0, 0, 0, 0, 0, 0, 0);
  for (int i = 0; i < nn(26, 90); i++) { float s = .5f + hash(i), l = fmodf(T * .06f * s + hash(i + 40), 1), x = fmodf(hash(i + 80) * W + sinf(T * s + (float)i) * 10 * l - cam * H * .3f + W * 9, W), y = H * (1.02f - l * (.5f + .5f * hash(i + 11))); disc(x, y, .5f + .7f * hash(i + 6), glow(mix(0xff6a20ff, 0xffd080ff, hash(i + 3)), sinf(l * 3.14159f) * .8f)); }
}
static void twig(float x, float y, float a, float l, int d, Col c) {      // a bare tree, branch by branch
  float u = x + sinf(a) * l, v = y - cosf(a) * l; bar(x, y, u, v, .6f + l * .055f, c, c); if (d <= 0) return; twig(u, v, a - .35f - .3f * hash((int)(x * 7 + (float)d)), l * .68f, d - 1, c); twig(u, v, a + .30f + .3f * hash((int)(y * 5 + (float)d)), l * .72f, d - 1, c); if (d > 2) twig(x + sinf(a) * l * .55f, y - cosf(a) * l * .55f, a + (hash(d * 9) > .5f ? .8f : -.8f), l * .45f, d - 2, c);
}
static void witch(float W, float H) {
  light(SK_WITCH, 0, 0, 0, 0, 0, 0, 0, 0);
  for (int i = 0; i < nn(30, 120); i++) { float s = .5f + hash(i), l = fmodf(T * .13f * s + hash(i + 40), 1), x = fmodf(hash(i + 80) * W + sinf(T * 1.4f * s + (float)i) * 18 * l - cam * H * .3f + W * 9, W), y = H * (.95f - l * (.6f + .5f * hash(i + 11))); disc(x, y, .5f + .6f * hash(i + 6), glow(mix(0x40ff90ff, 0xe8ffc0ff, hash(i + 3)), sinf(l * 3.14159f) * (.5f + .5f * sinf(T * 9 * s + (float)i)))); }
  for (int i = 0; i < 5; i++) { float x = fmodf(hash(i + 300) * W * 1.3f + (float)i * W * .26f - cam * H * (.9f + .2f * (float)(i & 1)) + W * 9, W + 160) - 80; twig(x, H * 1.02f, (hash(i + 310) - .5f) * .3f, H * (.20f + .10f * hash(i + 320)), nn(4, 6), 0x030806ff); }
  box2(0, H * .93f, W, H * .07f, 0, 0x03080600, 0x030806ff);
}
static void beacon(float W, float H) {
  float a = T * .55f, c = cosf(a), s = sinf(a); light(SK_BEACON, c, s, 0, 0, 0, 0, 0, 0); float x = W / 2 + (.26f - cam * .35f) * H, y = H * .30f; Col ink = 0x05060cff, rim = 0x26304aff;
  skin(V2(x - 120, H * .745f), V2(x + 96, H * .745f), V2(x + 4, H * .615f), ink, ink, ink); skin(V2(x - 150, H * .745f), V2(x - 62, H * .665f), V2(x - 20, H * .745f), ink, ink, ink); skin(V2(x - 60, H * .745f), V2(x - 22, H * .635f), V2(x + 30, H * .745f), ink, ink, ink); skin(V2(x + 20, H * .745f), V2(x + 58, H * .655f), V2(x + 84, H * .745f), ink, ink, ink); skin(V2(x + 70, H * .745f), V2(x + 118, H * .70f), V2(x + 150, H * .745f), ink, ink, ink);
  skin(V2(x - 7, y + 14), V2(x + 7, y + 14), V2(x - 13, H * .63f), ink, ink, ink); skin(V2(x + 7, y + 14), V2(x + 13, H * .63f), V2(x - 13, H * .63f), ink, ink, ink); bar(x - 6.5f, y + 14, x - 12.5f, H * .63f, 1.2f, rim, ink); for (int k = 0; k < 2; k++) box(x - 9 - (float)k * 2, y + 40 + (float)k * 34, 18 + (float)k * 4, 9, 0, 0x0e1220ff);
  box(x - 11, y + 11, 22, 3.5f, 1, ink); box(x - 6, y - 6, 12, 18, 1, ink); box(x - 4.5f, y - 4.5f, 9, 9, 1, mix(0x40381cff, 0xfff0c0ff, .35f + .65f * fabsf(s))); skin(V2(x - 8, y - 6), V2(x + 8, y - 6), V2(x, y - 16), ink, ink, ink); box(x - .5f, y - 22, 1, 7, 0, ink);
  float f = s > 0 ? s * s * s * s * s * s : 0; halo(x, y, 26 + 200 * f, glow(0xffe8b0ff, .45f + .5f * f)); if (f > .02f) halo(x, y, 60, glow(0xffffffff, f));      // when it looks straight at whoever looks at it
  for (int i = 0; i < nn(50, 180); i++) { float q = .6f + hash(i), px = fmodf(hash(i + 5) * (W + 60) - T * 50 * q + (W + 60) * 9000, W + 60), py = fmodf(hash(i + 95) * H + T * 260 * q, H + 20) - 10, lit_ = expf(-fabsf(py - y) * .02f) * (.3f + fabsf(c)); push(); turn(.19f, px, py); box(px, py, .6f, 8 * q, 0, glow(0xc8d0e8ff, .10f + .25f * lit_)); pop(); }
}
static void organ(float W, float H) {
  light(SK_ORGAN, 0, 0, 0, 0, 0, 0, 0, 0); float fr = T * 2.2f - floorf(T * 2.2f), beat = expf(-fr * 2.2f); for (int k = 0; k < 3; k++) halo(W * (.18f + .32f * (float)k) - cam * H * .3f, H * .16f, 150, glow(k == 1 ? 0xffb050ff : 0x9060f0ff, .07f + .10f * beat));      // the air over the pipes takes every chord
  for (int i = 0; i < nn(30, 110); i++) { float s = .5f + hash(i), x = fmodf(hash(i + 3) * W + sinf(T * .3f * s + (float)i) * 12 - cam * H * .5f + W * 9, W), y = fmodf(hash(i + 40) * H * .8f - T * 2.5f * s + H * 800, H * .8f); disc(x, y, .4f + .5f * s, glow(0xffd8a0ff, .25f * (.5f + .5f * sinf(T * (1 + s) + (float)i * 2)))); }
}
static void harbinger(float W, float H) {
  float hx = -.34f + .10f * sinf(T * .031f), hy = .30f + .05f * sinf(T * .043f), a = -.36f + .10f * sinf(T * .05f), dx = cosf(a), dy = sinf(a); light(SK_COMET, hx, hy, dx, dy, 0, 0, 0, 0); float cx = W / 2 + (hx - cam * .2f) * H, cy = hy * H;
  for (int i = 0; i < nn(70, 240); i++) { float x = fmodf(hash(i) * W - cam * H * .1f + W * 9, W), y = hash(i + 200) * H * .9f; box(x, y, 1, 1, .5f, glow(mix(0xffe8d0ff, 0xc0d0ffff, hash(i + 3)), (.2f + .6f * hash(i + 7)) * (.6f + .4f * sinf(T * (1 + hash(i)) + (float)i)))); }
  for (int i = 0; i < nn(22, 90); i++) { float l = fmodf(T * (.10f + .12f * hash(i)) + hash(i + 40), 1), o = l * H * .95f, sd = (hash(i + 5) - .5f) * (6 + o * .30f), x = cx + dx * o - dy * sd, y = cy + dy * o + dx * sd; disc(x, y, .5f + .6f * hash(i + 2), glow(0xc8e0ffff, (1 - l) * l * 3)); }      // what it sheds
  halo(cx, cy, 30, glow(0xc0e8ffff, .8f)); disc(cx, cy, 2.2f, 0xffffffff);
  Col ink = 0x06040cff; for (int i = 0; i < 9; i++) { float x = fmodf((float)i * W * .13f + hash(i + 60) * 30 - cam * H * .8f + W * 9, W + 80) - 40, h = H * (.10f + .14f * hash(i + 70)), w = 9 + 8 * hash(i + 80); box(x - w, H - h, w * 2, h, 0, ink); if (hash(i + 90) > .4f) skin(V2(x - w, H - h), V2(x + w, H - h), V2(x + (hash(i + 91) - .5f) * w, H - h - w * (1.5f + 2 * hash(i + 92))), ink, ink, ink); else box(x - w, H - h - 5, w * .5f, 6, 0, ink); if (hash(i + 93) > .5f) box(x - 1.5f, H - h * .6f, 3, 5, 1.5f, 0xffb858c0); }      // the roofs it is seen from
  box(0, H * .955f, W, H * .05f, 0, ink);
}
static void coloss(float W, float H) {
  float bx = .12f, by = .46f, R = .27f; light(SK_COLOSS, bx, by, R, 0, 0, 0, 0, 0); float cx = W / 2 + (bx - cam * .15f) * H, cy = by * H, r = R * H;
  for (int i = 0; i < nn(60, 220); i++) { float x = fmodf(hash(i) * W - cam * H * .06f + W * 9, W), y = hash(i + 200) * H, u = (x - cx) / r, v = (y - cy) / r, p = u * .94f - v * .34f, q = (u * .34f + v * .94f) / .26f; if (p * p + q * q < 6.3f || u * u + v * v < 1.1f) continue; box(x, y, 1, 1, .5f, glow(0xe8f0ffff, (.15f + .5f * hash(i + 7)) * (.6f + .4f * sinf(T * (1 + hash(i)) + (float)i)))); }      // the stars, but for those it and its ring stand before
  for (int i = 0; i < nn(2, 5); i++) { float o = 2.9f + .8f * (float)i, a = T * .11f / sqrtf(o) * 3 + (float)i * 2.1f, X = o * cosf(a), Z = o * sinf(a) * .26f, vx = X * .94f + Z * .34f, vy = -X * .34f + Z * .94f, s = 3.2f + 2.6f * hash(i + 400); if (Z < 0 && vx * vx + vy * vy < 1.1f) continue; float x = cx + vx * r, y = cy + vy * r; disc(x, y, s, mix(0xd8d0c0ff, 0x9098b0ff, hash(i + 410))); disc(x + s * .45f, y + s * .25f, s * .95f, 0x05060ed0); }      // its moons go round it, behind and before
}
static void solid(int kind, float s, float ax, float ay, float cx, float cy, Col c, float w) {      // a solid of wire, turned and seen from near: 0 eight faces, 1 twenty, 2 twelve
  static const float O[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}}; float v[20][3], p[20][3], g = 1.618034f, edge = kind == 0 ? 1.4142f : kind == 1 ? 2 : 1.2361f, rad = kind == 0 ? 1 : kind == 1 ? 1.9021f : 1.7321f; int n = 0;
  if (kind == 0) { memcpy(v, O, sizeof O); n = 6; } else for (int a = 0; a < 3; a++) for (int i = 0; i < 4; i++) { float q[3] = {0, (i & 1 ? -1 : 1) * (kind == 1 ? 1 : 1 / g), (i & 2 ? -1 : 1) * g}; for (int k = 0; k < 3; k++) v[n][(k + a) % 3] = q[k]; n++; }
  if (kind == 2) for (int i = 0; i < 8; i++) { v[n][0] = i & 1 ? -1 : 1; v[n][1] = i & 2 ? -1 : 1; v[n][2] = i & 4 ? -1 : 1; n++; }
  for (int i = 0; i < n; i++) { float x = v[i][0] / rad, y = v[i][1] / rad, z = v[i][2] / rad, x1 = x * cosf(ay) + z * sinf(ay), z1 = z * cosf(ay) - x * sinf(ay), y1 = y * cosf(ax) - z1 * sinf(ax), z2 = z1 * cosf(ax) + y * sinf(ax), f = 3.2f / (3.2f - z2); p[i][0] = cx + x1 * s * f; p[i][1] = cy + y1 * s * f; p[i][2] = .5f + .5f * z2; }
  for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) { float d = hypotf(hypotf(v[i][0] - v[j][0], v[i][1] - v[j][1]), v[i][2] - v[j][2]); if (fabsf(d - edge) > .05f) continue; float a = p[i][2], b = p[j][2]; bar(p[i][0], p[i][1], p[j][0], p[j][1], w * (.6f + .7f * (a + b) / 2), alpha(c, .22f + .78f * a * a), alpha(c, .22f + .78f * b * b)); }
  for (int i = 0; i < n; i++) { halo(p[i][0], p[i][1], w * 5, glow(c, .5f * p[i][2])); disc(p[i][0], p[i][1], w * (.7f + .6f * p[i][2]), alpha(0xfff0d0ff, .3f + .7f * p[i][2])); }
}
static void reliq(float W, float H) {
  float cx = W / 2 - cam * H * .2f, cy = H * .47f, b = .85f + .15f * sinf(T * .9f); light(SK_GLORY, -cam * .2f, .47f, b, 0, 0, 0, 0, 0);
  if (rich()) solid(2, H * .43f, T * .05f + 1, -T * .04f, cx, cy, 0x9aa8d0ff, 1.1f); solid(1, H * .30f, T * .11f, T * .17f, cx, cy, 0xe8b050ff, 1.8f); solid(0, H * .13f, -T * .23f, T * .31f + 1, cx, cy, 0xe04030ff, 1.6f);
  halo(cx, cy, 40, glow(0xff7030ff, .7f * b)); disc(cx, cy, 5, 0xfff0d0ff);
  for (int i = 0; i < nn(30, 110); i++) { float a = hash(i) * PI2 + T * .03f * (hash(i + 3) + .3f), r = H * (.2f + .7f * hash(i + 60)) + sinf(T * .3f + (float)i) * 6, x = cx + cosf(a) * r, y = cy + sinf(a) * r * .8f; disc(x, y, .5f + .6f * hash(i + 5), glow(0xffd898ff, .45f * (.5f + .5f * sinf(T * (.6f + hash(i)) + (float)i * 2)))); }
}
static void litany(float W, float H) {
  light(SK_LITANY, 0, 0, 0, 0, 0, 0, 0, 0);
  for (int i = 0; i < nn(20, 80); i++) { float s = .5f + hash(i), x = fmodf(hash(i + 3) * W + sinf(T * .4f * s + (float)i) * 10 - cam * H * .5f + W * 9, W), y = fmodf(hash(i + 40) * H + T * 5 * s, H); disc(x, y, .4f + .5f * s, glow(0xff9060ff, .22f * (.5f + .5f * sinf(T * (1 + s) + (float)i * 2)))); }
}
static void pen(float u, int k, float sh, float *x, float *y) {      // where the pen is at u seconds into its k-th figure: two swings across, two up and down, all dying away
  static const float Q[6][2] = {{2, 3}, {3, 4}, {1, 2}, {3, 5}, {2, 5}, {4, 5}}; float a = Q[k % 6][0], b = Q[k % 6][1], d = expf(-u * .045f), f = 1.9f; *x = d * (.62f * sinf(u * f * a * 1.003f + sh) + .38f * sinf(u * f * b + 1.1f + (float)k)); *y = d * (.62f * sinf(u * f * b * .997f + .7f * (float)k) + .38f * sinf(u * f * a + 2.3f + sh));
}
static void harmon(float W, float H) {
  light(SK_MIST, -cam * .2f, .46f, 2.6f, .7f, .30f, .15f, .06f, .12f); float cx = W / 2 - cam * H * .2f, cy = H * .48f, R = H * .42f, u = fmodf(T + 16, 46); int k = (int)((T + 16) / 46), n = nn(620, 1500); float fade = smooth(46, 43, u), span = 26;
  rule(cx - R * 1.12f, cy - R * 1.12f, R * 2.24f, R * 2.24f, R * 1.12f, 1, 0xc08a3c70); for (int i = 0; i < 72; i++) { push(); turn((float)i / 72 * PI2, cx, cy); box(cx - .4f, cy - R * 1.12f, .8f, i % 6 ? 3 : 7, 0, 0xc08a3c90); pop(); }
  for (int j = 0; j < (rich() ? 2 : 1); j++) { float x0 = 0, y0 = 0; Col c = j ? 0xa8c0e8ff : 0xf0c060ff; for (int i = 0; i <= n; i++) { float v = u - span * (1 - (float)i / (float)n), x, y; if (v < 0) continue; pen(v, k, j ? 1.3f : 0, &x, &y); x = cx + x * R * (j ? .8f : 1); y = cy + y * R * (j ? .8f : 1); float a = (float)i / (float)n; if (x0 != 0) bar(x0, y0, x, y, .8f + .6f * a, alpha(c, fade * (.12f + .88f * a * a)), alpha(c, fade * (.12f + .88f * a * a))); x0 = x; y0 = y; } halo(x0, y0, 9, glow(c, fade)); disc(x0, y0, 1.6f, 0xffffffff); bar(x0, y0, cx + (x0 - cx) * .2f + (j ? 90 : -90), -10, 1.2f, 0x1a1016ff, 0x1a1016ff); }
}
static void murmur(float W, float H) {
  light(SK_DUSK, 0, 0, 0, 0, 0, 0, 0, 0); float cx = W / 2 + sinf(T * .07f) * W * .16f - cam * H * .3f, cy = H * (.36f + .08f * sinf(T * .11f + 1)); int n = nn(280, 1000);
  for (int i = 0; i < n; i++) { float s = hash(i) + T * .02f * (.6f + .8f * hash(i + 7)), q = s * PI2, wd = .25f + .75f * powf(.5f + .5f * sinf(q * 2 - T * .8f), 2), x = sinf(q + T * .23f) * (1 + .3f * sinf(T * .17f)) + .35f * sinf(q * 3 - T * .31f), y = sinf(q * 2 + T * .37f + 1) * (.6f + .25f * sinf(T * .13f)) + .2f * cosf(q * 3 + T * .29f), ox = (hash(i + 100) - .5f) * wd, oy = (hash(i + 200) - .5f) * wd, f = sinf(T * 14 + (float)i);
    x = cx + (x + ox * .9f) * H * .42f; y = cy + (y + oy * .9f) * H * .19f; float z = 1 + 1.1f * hash(i + 300); box(x - z, y - (f > 0 ? 1.0f : .3f), z * 2, .7f, 0, 0x0a0612e8); box(x - .6f, y - .5f, 1.2f, 1.2f, .6f, 0x0a0612ff); }      // every bird of them a body and two wings, up or down
}
static float swell(float k, float x, float t) { float a = x * .45f + t * (.05f + .03f * k), b = x * 1.07f - t * (.09f + .02f * k) + .3f; a = fabsf((a - floorf(a)) * 2 - 1); b = fabsf((b - floorf(b)) * 2 - 1); return .50f + .44f * k * k + .06f * k + (.012f + .045f * k) * ((a * a * (6 - 4 * a) - 1) * .65f + (b * b * (6 - 4 * b) - 1) * .35f); }      // the sea's own height (the program's, to the letter)
#define SP(u, v) V2(x + ((u) * c - (v) * z) * s, y + ((u) * z + (v) * c) * s)
static void ship(float x, float y, float a, float s, float gl) {      // a ship of the dead: one can see through her
  float c = cosf(a), z = sinf(a); Col hull = alpha(0x0c2a2cff, .92f), pale = glow(0x9ae8d0ff, .30f * gl), rim = alpha(0x7ad8c0ff, .55f * gl);
  skin(SP(-30, -7), SP(34, -9), SP(-24, 3), hull, hull, 0x0c2a2c00); skin(SP(34, -9), SP(24, 3), SP(-24, 3), hull, 0x0c2a2c00, 0x0c2a2c00); skin(SP(-30, -7), SP(-38, -15), SP(-22, -7), hull, hull, hull); float *b0 = SP(-30, -7), *b1 = SP(34, -9), *b2 = SP(52, -14); bar(b0[0], b0[1], b1[0], b1[1], 1.1f * s, rim, rim); bar(b1[0], b1[1], b2[0], b2[1], .9f * s, rim, rim);
  for (int m = 0; m < 3; m++) { float mx = -18 + 19 * (float)m, mh = m == 1 ? 58 : 46, *f = SP(mx, -8), *t = SP(mx, -8 - mh); bar(f[0], f[1], t[0], t[1], 1.1f * s, rim, rim); for (int k = 0; k < 3; k++) { float y0 = -14 - (float)k * mh * .29f, hh = mh * .24f, w0 = 11 - 2.2f * (float)k, bl = 2.5f + 1.5f * sinf(T * .7f + (float)(m + k)); skin(SP(mx - w0, y0), SP(mx + w0, y0), SP(mx - w0 * .85f + bl, y0 - hh), pale, pale, pale); skin(SP(mx + w0, y0), SP(mx + w0 * .85f + bl, y0 - hh), SP(mx - w0 * .85f + bl, y0 - hh), pale, pale, pale); } }
  float *l = SP(-34, -20); halo(l[0], l[1], 14 * s, glow(0x60ffb0ff, .8f * gl * (.7f + .3f * sinf(T * 5 + x)))); disc(l[0], l[1], 1.3f * s, 0xd0ffe8ff);
}
#undef SP
static void fleet(float W, float H) {
  light(SK_FLEET, 0, 0, 0, 0, 0, 0, 0, 0); int n = nn(3, 5); static const float KK[5] = {.34f, .62f, .16f, .80f, .48f};
  for (int i = 0; i < n; i++) { float k = KK[i], sx = fmodf(hash(i + 20) * (W + 300) + T * (3 + 5 * k) + (W + 300) * 9, W + 300) - 150, xs = ((sx - W / 2) / H + cam * (.2f + .8f * k)) * (1.6f - .9f * k) + k * 3.7f, e = .04f, y0 = swell(k, xs - e, T), y1 = swell(k, xs + e, T), sc = .45f + 1.1f * k; ship(sx, (y0 + y1) / 2 * H + 2 * sc, atanf((y1 - y0) / (2 * e / (1.6f - .9f * k))) * .8f + .03f * sinf(T * .9f + (float)i), sc, .6f + .4f * k); }
  for (int i = 0; i < nn(20, 70); i++) { float s = .5f + hash(i), x = fmodf(hash(i + 3) * W + T * 4 * s + W * 9, W), y = H * (.45f + .5f * hash(i + 40)) + sinf(T * .5f * s + (float)i) * 8; halo(x, y, 10 * s, glow(0x70d8c0ff, .10f * (.5f + .5f * sinf(T * s + (float)i * 2)))); }
}
static void geode(float W, float H) {
  float a = T * .37f; light(SK_GEODE, cosf(a), sinf(a), 0, 0, 0, 0, 0, 0); float cx = W / 2 - cam * .25f * H, cy = H * .5f; halo(cx + cosf(a) * H * .30f, cy + sinf(a) * H * .30f, 50, glow(0xe0c8ffff, .22f));
  for (int i = 0; i < nn(14, 54); i++) { float b = sinf(T * (.9f + hash(i)) + (float)i * 2.4f); if (b < .55f) continue; b = (b - .55f) * 2.2f; float g = hash(i + 4) * PI2, r = H * (.08f + .40f * hash(i + 44)), x = cx + cosf(g) * r, y = cy + sinf(g) * r; halo(x, y, 6, glow(0xd0b0ffff, b * .5f)); box(x - 6 * b, y - .4f, 12 * b, .8f, 0, glow(0xffffffff, b * .8f)); box(x - .4f, y - 6 * b, .8f, 12 * b, 0, glow(0xffffffff, b * .8f)); }
}
static void tarn(float W, float H) {
  light(SK_TARN, 0, 0, 0, 0, 0, 0, 0, 0);
  for (int i = 0; i < nn(50, 190); i++) { float q = .6f + hash(i), x = fmodf(hash(i + 5) * W - cam * H * q + W * 9, W), y = fmodf(hash(i + 95) * H + T * 300 * q, H + 20) - 10; box(x, y, .6f, 9 * q, 0, glow(0xb8d0d8ff, .16f)); }
  for (int i = 0; i < nn(16, 44); i++) { float x = fmodf(hash(i + 300) * W * 1.4f - cam * H * 1.3f + W * 9, W + 40) - 20, h = H * (.10f + .20f * hash(i + 310)), sw = sinf(T * .8f + hash(i + 320) * 6 + x * .02f) * (4 + 6 * hash(i + 330)), mx = x + sw * .4f, my = H - h * .55f; bar(x, H + 2, mx, my, 1.5f, 0x04080aff, 0x04080aff); bar(mx, my, x + sw, H - h, 1.1f, 0x04080aff, 0x04080aff); if (hash(i + 340) > .55f) { bar(x + sw, H - h, x + sw * 1.15f, H - h - 11, 2.8f, 0x090b0cff, 0x090b0cff); } }      // reeds at the near bank, some with their heads on
}
static void laby(float W, float H) {
  float a = .35f * sinf(T * .021f) + T * .004f; light(SK_LABY, cosf(a), sinf(a), 0, 0, T * .05f + cam * 2, T * .031f, 0, 0); (void)W; (void)H;
  for (int i = 0; i < nn(16, 60); i++) { float s = .5f + hash(i), x = fmodf(hash(i + 3) * W + T * 3 * s + sinf(T * .4f + (float)i) * 9 + W * 9, W), y = fmodf(hash(i + 40) * H - T * 2 * s + H * 900, H); disc(x, y, .5f + .5f * s, glow(0x90f0d8ff, .28f * (.5f + .5f * sinf(T * (1 + s) + (float)i * 2)))); }
}
static void city(float W, float H) {
  float a = -1.15f + .45f * sinf(T * .31f), b = -1.95f + .5f * sinf(T * .23f + 2); light(SK_CITY, cosf(a), sinf(a), cosf(b), sinf(b), 0, 0, 0, 0);
  float x = fmodf(T * 5 + W * .3f, W + 240) - 120 - cam * H * .3f, y = H * (.20f + .02f * sinf(T * .4f)); Col ink = 0x0a0814ff; box(x - 44, y - 9, 88, 18, 9, ink); box2(x - 44, y - 9, 88, 18, 9, 0x4a2a5080, 0x00000000); box(x - 14, y + 8, 28, 6, 2, ink); skin(V2(x - 40, y - 2), V2(x - 58, y - 10), V2(x - 52, y + 2), ink, ink, ink); skin(V2(x - 40, y + 2), V2(x - 58, y + 10), V2(x - 52, y - 2), ink, ink, ink); if (fmodf(T, 1.6f) < .18f) { halo(x, y + 15, 12, glow(0xff3020ff, .9f)); disc(x, y + 15, 1.2f, 0xffc0b0ff); } box(x - 9, y + 10, 2, 2, 0, 0xffd080ff); box(x + 5, y + 10, 2, 2, 0, 0xffd080ff);      // an airship goes over, slowly, its lamp winking
  for (int i = 0; i < nn(40, 170); i++) { float q = .6f + hash(i), px = fmodf(hash(i + 5) * (W + 60) - T * 30 * q - cam * H * q * .5f + (W + 60) * 9000, W + 60), py = fmodf(hash(i + 95) * H + T * 240 * q, H + 20) - 10; push(); turn(.12f, px, py); box(px, py, .6f, 8 * q, 0, glow(0xb0a8d8ff, .13f)); pop(); }
}
static void thorn(float W, float H) {
  float a = T * .037f + 2.2f, r = 1.012f + .022f * sinf(T * .093f), b = T * .017f; light(SK_THORN, r * (cosf(a) / 2 - cosf(2 * a) / 4), r * (sinf(a) / 2 - sinf(2 * a) / 4), cosf(b), sinf(b), 2.1f + .35f * sinf(T * .05f), 0, 0, 0);      // the number goes round the edge of the set of all such figures, a hair outside it: there they are at their richest
  for (int i = 0; i < nn(0, 50); i++) { float s = .5f + hash(i), x = fmodf(hash(i + 3) * W + sinf(T * .3f * s + (float)i) * 12 + W * 9, W), y = fmodf(hash(i + 40) * H - T * 3 * s + H * 900, H); disc(x, y, .4f + .5f * s, glow(0xffb070ff, .22f * (.5f + .5f * sinf(T * (1 + s) + (float)i * 2)))); }
}
static void flask(float W, float H) {
  float b[8]; for (int i = 0; i < 4; i++) { float u = T * (.21f + .06f * (float)i) + (float)i * 1.7f + 1.2f, v = T * (.17f + .05f * (float)i) + (float)i * 2.1f + .9f; b[i * 2] = .27f * sinf(u) * (.6f + .4f * sinf(v * .7f)); b[i * 2 + 1] = .29f * sinf(v) + .03f; } light(SK_FLASK, b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7]);
  float cx = W / 2 - cam * .2f * H, cy = H * .5f, R = H * .445f; Col gl = 0xa8b4d0ff; bar(cx - R * .22f, cy - R * .97f, cx - R * .17f, -4, 1.4f, alpha(gl, .55f), alpha(gl, .2f)); bar(cx + R * .22f, cy - R * .97f, cx + R * .17f, -4, 1.4f, alpha(gl, .55f), alpha(gl, .2f)); box2(cx - R * .21f, 0, R * .42f, cy - R * .96f, 0, 0x0c0a1270, 0x20100c90);
  for (int i = 0; i < nn(10, 44); i++) { float s = .6f + 2.2f * hash(i) * hash(i + 1), l = fmodf(T * (.06f + .04f * hash(i + 2)) + hash(i + 40), 1), a = (hash(i + 9) - .5f) * 1.6f, x = cx + sinf(a) * R * .8f * (1 - l * .5f) + sinf(T * 2 + (float)i * 2) * 2, y = cy + R * (.9f - 1.75f * l); if (hypotf(x - cx, y - cy) < R - 3) rule(x - s, y - s, s * 2, s * 2, s, .6f, glow(0xffd8a0ff, .5f * sinf(l * 3.14159f))); }
  halo(cx, cy + R * 1.15f, 90, glow(0xff7a20ff, .35f + .08f * sinf(T * 7) * sinf(T * 4.3f))); box(cx - R * .7f, cy + R * 1.0f, R * 1.4f, 4, 2, 0x1a1210ff); box(cx - R * .7f, cy + R * 1.0f, R * 1.4f, 1, 0, 0xa07840ff);      // the ring it stands on, and the fire under it
}
static void henge(float W, float H) {
  float u = fmodf(T / 24 + .30f, 2), s = u < 1 ? u : u - 1, el = sinf(s * 3.14159f), night = u < 1 ? 1 - smooth(0, .40f, el) : 1, bx = -.80f * cosf(s * 3.14159f), by = .70f - .56f * el, k = u < 1 ? smooth(0, .40f, el) : 0; light(SK_HENGE, bx, by, el, night, .015f + .20f * k, .018f + .085f * k, .050f + .11f * k, 0);
  float cx = W / 2 - cam * .2f * H, sx = cx + bx * H, sy = by * H, L = fminf(1 / (el + .10f), 5.5f), sa = (u < 1 ? .50f : .30f) * smooth(.02f, .25f, el); Col ink = 0x07060aff, rim = u < 1 ? mix(0xff8030ff, 0xffd8a0ff, el) : 0xa8b8e0ff; int n = nn(9, 15);
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n; i++) { float a = 3.14159f * (1.12f - 1.24f * (float)i / (float)(n - 1)), dp = .5f - .5f * sinf(a), z = .75f + .75f * (1 - dp), x = cx + cosf(a) * H * .66f, yb = H * (.735f + .20f * (1 - dp)), w = 7.5f * z * (.8f + .4f * hash(i + 500)), h = 62 * z * (.8f + .35f * hash(i + 510));
    if (!pass) { skin(V2(x - w, yb), V2(x + w, yb), V2(x - w + (x - sx) * .22f * L, yb + (yb - sy) * .07f * L + 2), alpha(0x000000ff, sa), alpha(0x000000ff, sa), 0x00000000); skin(V2(x + w, yb), V2(x + w + (x - sx) * .22f * L, yb + (yb - sy) * .07f * L + 2), V2(x - w + (x - sx) * .22f * L, yb + (yb - sy) * .07f * L + 2), alpha(0x000000ff, sa), 0x00000000, 0x00000000); continue; }
    float tw = w * (.70f + .2f * hash(i + 540)), lean = (hash(i + 550) - .5f) * w * .5f; skin(V2(x - w, yb + 1), V2(x + w, yb + 1), V2(x - tw + lean, yb - h), ink, ink, ink); skin(V2(x + w, yb + 1), V2(x + tw + lean, yb - h), V2(x - tw + lean, yb - h), ink, ink, ink); skin(V2(x - tw + lean, yb - h), V2(x + tw + lean, yb - h), V2(x + lean + (hash(i + 520) - .5f) * w, yb - h - w * .5f), ink, ink, ink); float sd = sx < x ? -1 : 1; bar(x + sd * w, yb, x + sd * tw + lean, yb - h, w * .16f, alpha(rim, .45f * (.3f + .7f * el)), alpha(rim, .45f * (.3f + .7f * el)));      // a stone: wider at its foot, never quite upright, its lit side toward the light
    if (i % 2 == 0 && i + 1 < n && hash(i + 530) > .3f) { float a2 = 3.14159f * (1.12f - 1.24f * (float)(i + 1) / (float)(n - 1)), x2 = cx + cosf(a2) * H * .66f, d2 = .5f + .5f * sinf(a2), z2 = .75f + .75f * d2, y2 = H * (.735f + .20f * d2) - 62 * z2 * (.8f + .35f * hash(i + 511)); bar(x + lean, yb - h - 1, x2, y2 - 1, 7 * z, ink, ink); } }      // every other pair still has its lintel
}
static void field(float W, float H) {
  light(SK_FIELD, 0, 0, 0, 0, 0, 0, 0, 0); float x = W * .68f - cam * H * .95f, y = H * .93f, g = sinf(T * .7f) * .04f + .06f; Col ink = 0x030709ff;
  push(); turn(g, x, y); box(x - 1.6f, y - 92, 3.2f, 96, 0, ink); box(x - 30, y - 74, 60, 2.8f, 0, ink); disc(x, y - 84, 7, ink); skin(V2(x - 13, y - 91), V2(x + 13, y - 91), V2(x + 1, y - 103), ink, ink, ink); box(x - 16, y - 91.5f, 32, 2, 1, ink); for (int k = -1; k < 2; k += 2) { float f = sinf(T * 2.1f + (float)k) * 4; skin(V2(x + (float)k * 30, y - 74), V2(x + (float)k * 8, y - 74), V2(x + (float)k * 26 + f, y - 50), ink, ink, ink); } skin(V2(x - 9, y - 74), V2(x + 9, y - 74), V2(x - 12 + sinf(T * 1.7f) * 3, y - 30), ink, ink, ink); skin(V2(x + 9, y - 74), V2(x + 13 + sinf(T * 1.9f + 1) * 3, y - 34), V2(x - 12 + sinf(T * 1.7f) * 3, y - 30), ink, ink, ink); pop();      // what keeps the birds off: its rags go with the wind
  for (int i = 0; i < nn(14, 56); i++) { float fx = fmodf(hash(i) * W + sinf(T * .31f + (float)i * 1.7f) * 26 + sinf(T * .83f + (float)i) * 9 - cam * H * .6f + W * 9, W), fy = H * (.55f + .38f * hash(i + 20)) + sinf(T * .47f + (float)i * 2.3f) * 13, b = fmaxf(0, sinf(T * (.5f + hash(i + 5) * .5f) + (float)i * 2.1f)); b *= b; disc(fx, fy, .8f, glow(0xe8f0a0ff, b)); halo(fx, fy, 7, glow(0x90a838ff, b * .6f)); }
}
static void stair(float W, float H) {
  float ta = T * .16f; light(SK_STAIR, ta, 0, 0, 0, 0, 0, 0, 0); float sc = 1.9f, wx = (cam * sc + ta + (float)(nn(2, 4) - 1) * 1.3f) * 4, fr = wx - floorf(wx), x = W / 2, y = H * (.62f + (.15f * (fr < .85f ? fr : (1 - fr) * 5.67f) - .6f * cam * sc) / sc);      // the nearest flight passes under whoever climbs it exactly as fast as they climb: they stay where they are, and step up as every step goes by
  skin(V2(x - 6, y), V2(x + 6, y), V2(x, y - 21), 0x050409ff, 0x050409ff, 0x050409ff); disc(x, y - 21, 3.4f, 0x050409ff); bar(x + 2, y - 15, x + 10, y - 17, 1.2f, 0x050409ff, 0x050409ff); halo(x + 10, y - 13, 26, glow(0xffa040ff, .75f + .15f * sinf(T * 9) * sinf(T * 5.3f))); disc(x + 10, y - 13, 1.8f, 0xffe0a0ff);      // whoever climbs it, a lamp held out before them
  for (int i = 0; i < nn(16, 60); i++) { float s = .5f + hash(i), px = fmodf(hash(i + 3) * W - T * 4 * s + W * 900, W), py = fmodf(hash(i + 40) * H + T * 3 * s, H); disc(px, py, .4f + .5f * s, glow(0xffc080ff, .22f * (.5f + .5f * sinf(T * (1 + s) + (float)i * 2)))); }
}
static void ascent(float W, float H) {
  light(SK_ASCENT, 0, 0, 0, 0, 0, 0, 0, 0); float cx = W / 2 - cam * .55f * H;
  for (int i = 0; i < nn(34, 130); i++) { float l = fmodf(T * .035f * (.6f + hash(i)) + hash(i + 40), 1), sp = .7f + .5f * hash(i + 7), ro = 1.35f + .9f * hash(i + 11); for (int k = 0; k < nn(4, 7); k++) { float y = H * (1.04f - 1.12f * l) + (float)k * 2.2f, th = hash(i) * PI2 + T * sp - (float)k * .10f, hw = (.105f + .03f * y / H) * H, x = cx + sinf(th) * hw * ro, dp = cosf(th); if (dp < 0 && fabsf(x - cx) < hw) continue; float a = sinf(l * 3.14159f) * (.55f + .45f * dp) * (1 - (float)k / 7); if (!k) halo(x, y, 7 + 3 * dp, glow(0x90b8ffff, a * .7f)); disc(x, y, (1.1f + .5f * dp) * (1 - (float)k * .1f), glow(0xe0ecffff, a)); } }      // they wind up round it, before it and behind, and none comes down
}
static const struct { const char *id; void (*draw)(float, float); int rows; } K[] = {{"moon", moon_, 448}, {"eye", NULL, 480}, {"rift", rift, 480}, {"rose", rose, 480}, {"silk", silk, 420}, {"drive", drive, 480}, {"forge", forge, 480}, {"fall", fall, 432}, {"clock", clock_, 720}, {"nave", nave, 448}, {"chart", chart, 720}, {"wyrm", wyrm, 540}, {"maelstrom", maelstrom, 448}, {"heart", heart, 432}, {"vigil", vigil, 448}, {"ladder", ladder, 400}, {"toll", toll, 480}, {"frost", hoar, 420}, {"ink", ink, 540}, {"plate", plate, 480}, {"kaleid", kaleid, 448}, {"seals", seals, 432}, {"witch", witch, 600}, {"beacon", beacon, 540}, {"organ", organ, 440}, {"comet", harbinger, 540}, {"colossus", coloss, 440}, {"reliquary", reliq, 540}, {"litany", litany, 448}, {"harmon", harmon, 720}, {"murmur", murmur, 540}, {"fleet", fleet, 440}, {"geode", geode, 448}, {"tarn", tarn, 420}, {"labyrinth", laby, 480}, {"city", city, 400}, {"thorn", thorn, 432}, {"flask", flask, 440}, {"henge", henge, 448}, {"field", field, 420}, {"stair", stair, 448}, {"ascent", ascent, 432}};
const char *sky_id(int i) { return i >= 0 && i < (int)(sizeof K / sizeof *K) ? K[i].id : NULL; }
int sky_rows(const char *id) { for (unsigned i = 0; i < sizeof K / sizeof *K; i++) if (!strcmp(K[i].id, id)) return K[i].rows; return 0; }
bool sky_draw(const char *id, float W, float H, float camx) { cam = camx / H * .35f; wide_ = W / H; for (unsigned i = 0; i < sizeof K / sizeof *K; i++) if (!strcmp(K[i].id, id)) { if (K[i].draw) K[i].draw(W, H); else eye(W, H, camx); return true; } return false; }
