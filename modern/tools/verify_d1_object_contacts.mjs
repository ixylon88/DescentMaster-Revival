// Data-free D1 contact arithmetic and state-contract witnesses.
// Run: node modern/tools/verify_d1_object_contacts.mjs
// No engine, external dependencies, resources, or private input.
const Q = 65536n;
const check = (condition, label) => { if (!condition) throw new Error(label); };
const fixed = x => BigInt(x) * Q;
const truncDiv = (x, y) => x / y; // BigInt division truncates toward zero.
const mul = (a, b) => (a * b) >> 16n;
const inv = mass => truncDiv(Q * Q, mass);
const sub = (a,b) => a.map((v,i)=>v-b[i]);
const neg = a => a.map(v=>-v);
const add = (a,b) => a.map((v,i)=>v+b[i]);
const eq = (a,b) => a.every((v,i)=>v===b[i]);
const vec = (...v) => v.map(fixed);
const zero = vec(0,0,0);

// VECMAT.ASM scale2 uses signed multiply/divide per component;
// first the fixed mass product, then one integer ratio per component.
function impulse(v0,v1,m0,m1) {
    check(m0>0n && m1>0n,"positive mass fixture");
    const weight = 2n*mul(m0,m1);
    return sub(v0,v1).map(delta=>truncDiv(delta*weight,m0+m1));
}
function kick(v,j,m) { return add(v,j.map(x=>mul(x,inv(m)))); }
function quarter(j) { return j.map(x=>truncDiv(x,4n)); }
function quick(v) {
    const [a,b,c] = v.map(x=>x<0n?-x:x).sort((a,b)=>a>b?-1:a<b?1:0);
    const part=(b>>2n)+(c>>3n);
    return a+part+(part>>1n);
}

let cases=0;
for(const a of [1,2,4,8]) for(const b of [1,2,4,8])
for(const x of [-7,-2,0,2,7]) for(const y of [-3,0,3]) {
    const m0=fixed(a), m1=fixed(b);
    const v0=vec(x,y,1), v1=vec(-1,2,-1);
    const j=impulse(v0,v1,m0,m1);
    check(eq(j,neg(impulse(v1,v0,m1,m0))),"impulse antisymmetry");
    for(let i=0;i<3;i++) {
        // Independent rational numerator in raw velocity coordinates:
        // Jraw = 2*a*b*dv/(a+b); truncation error strictly < 1 raw unit.
        const residue=j[i]*BigInt(a+b)-2n*BigInt(a*b)*(v0[i]-v1[i]);
        check(residue<BigInt(a+b) && residue>-BigInt(a+b),"rational bound");
    }
    const w0=kick(v0,neg(j),m0), w1=kick(v1,j,m1);
    // For power-of-two masses inverse is exact. Fixed truncation of both
    // separate velocity changes bounds the total momentum residual.
    for(let i=0;i<3;i++){
        const error=BigInt(a)*(w0[i]-v0[i])+BigInt(b)*(w1[i]-v1[i]);
        check(error<=0n && error>-BigInt(a+b),"two full kicks rounding");
    }
    if(a===b) check(eq(w0,v1)&&eq(w1,v0),"equal full masses exchange vector");
    cases++;
}
check(cases===240,"impulse count");
const m=fixed(4), robot=vec(8,4,0), player=zero;
const j=impulse(robot,player,m,m);
check(eq(j,vec(32,16,0)),"equal mass impulse");
check(eq(kick(robot,neg(j),m),zero),"robot full kick");
check(eq(kick(player,quarter(j),m),vec(2,1,0)),"quarter pilot kick");
// Recipient policy: no general kick for persistent or unsupported
// recipients; a boss skips hull impulse, not every possible explosion path.
function applied(kind,persistent,boss,force) {
    if(persistent) return zero;
    if(kind==="player") return quarter(force);
    if(["robot","clutter","reactor"].includes(kind)&&!boss) return force;
    return zero;
}
for(const [kind,persistent,boss,want] of [
    ["player",false,false,vec(8,4,0)],["player",true,false,zero],
    ["robot",false,false,j],["robot",false,true,zero],
    ["robot",true,false,zero],["weapon",false,false,zero]
]) check(eq(applied(kind,persistent,boss,j),want),"recipient policy");
check(quick(vec(8,4,2))===fixed(9)+7n*Q/8n,"quick norm");
check(quick(vec(4,0,0))*Q/m/8n===Q/8n,"damage scale");
check(eq(kick(robot,robot.map(v=>mul(v,-m)),m),zero),"fixed obstacle ideal stop");
console.log("240 full-vector impulse rows; equal mass, quarter pilot, quick norm, stationary controls");

// FVI uses reduced radii for special cases, handler uses actual sizes.
const hit=(target,mover,r0,r1)=>add(target,sub(mover,target).map(x=>mul(x,truncDiv(r0*Q,r0+r1))));
check(eq(hit(zero,vec(4,0,0),fixed(3),fixed(1)),vec(3,0,0)),"weighted point");
check(eq(hit(vec(4,0,0),zero,fixed(1),fixed(3)),vec(3,0,0)),"swap point");
check(fixed(3)*3n/4n===9n*Q/4n,"melee detection radius");
check(fixed(4)/2n===2n*Q,"cooperative/player radius");
console.log("Weighted hit point and collision-radius controls");

// The table describes whether processing continues, not a call sequence.
let retryCases=0;
for(const dead of [false,true]) for(const persistent of [false,true])
for(const changed of [false,true]) {
    const retry=!dead&&(persistent||!changed);
    const expected=dead?false:changed?persistent:true;
    check(retry===expected,"post-handler retry gate");
    retryCases++;
}
const last={slot:12,signature:71};
for(const [target, historical, desired] of [
    [{slot:12,signature:71},true,true],
    [{slot:12,signature:72},true,false],
    [{slot:13,signature:71},false,false],
    [{slot:13,signature:73},false,false],
]){
    check((last.slot===target.slot)===historical,"DOS last slot");
    check((last.slot===target.slot&&last.signature===target.signature)===desired,"identity control");
}
// A/B/A should remain eligible; no global per-projectile hit blacklist.
let remembered=-1;
for(const [slot, skip] of [[12,false],[12,true],[13,false],[12,false]]) {
    check((slot===remembered)===skip,"consecutive only");
    if(!skip) remembered=slot;
}

// Raw AI flags are never source identity. This is a hypothetical byte
// equality/inequality counterexample, not a claim about retail flag values.
const packed = (a,b,c,d)=>(a|(b<<8)|(c<<16)|(d<<24))>>>0;
check(packed(1,2,3,4)===0x04030201,"packed little endian flags");
const pilot=42;
for(const [kind,otherIdentity,alias,expected] of [
    ["player",42,0,true],["player",43,42,false],
    ["robot",77,42,false],["weapon",42,42,true],
    ["weapon",43,43,false],
]){
    const sourceCredit=kind==="weapon"?alias===pilot:kind==="player"&&otherIdentity===pilot;
    check(sourceCredit===expected,"typed reference policy");
    if(kind!=="weapon"&&alias!==otherIdentity)
        check((alias===pilot)!==sourceCredit,"alias discrepancy witness");
}
// Capacity arithmetic only; no out-of-range write or constructed game input.
// An array of 100 integers reserves one for the terminating sentinel.
for(const [n,appendAllowed] of [[0,true],[98,true],[99,false],[100,false]])
    check((n+1<100)===appendAllowed,"terminator capacity");
const charge = kinds => kinds.reduce((count,kind)=>count+(kind==="proximity"?0:1),0);
check(charge(["ordinary","proximity","ordinary","proximity","ordinary"])===3,"three charged attempts");
check(charge(["ordinary","proximity"])===1,"free proximity accounting");
console.log(retryCases+" retry gate cases, 4 identity and 4 consecutive-hit controls, 5 score and 4 capacity controls");
console.log("PASS: bounded contact witnesses; no original game execution");
