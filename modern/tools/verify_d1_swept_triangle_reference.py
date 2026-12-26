#!/usr/bin/env python3
"""Independent exact-rational finite swept-ball/triangle research oracle.

This is not D1 FVI, a gameplay modification, or a C89 runtime algorithm.
No original levels, assets or host collision implementation are needed.
"""
import argparse
from dataclasses import dataclass
from fractions import Fraction as F
from itertools import product
from math import isqrt
from random import Random


ZERO, ONE = F(0), F(1)


def require(ok, message):
    if not ok:
        raise AssertionError(message)


def vec(*coords):
    require(len(coords) == 3, "three coordinates required")
    require(all(isinstance(x, (int, F)) for x in coords), "exact rational coordinates required")
    return tuple(F(x) for x in coords)


def add(a, b):
    return tuple(x+y for x, y in zip(a, b))


def sub(a, b):
    return tuple(x-y for x, y in zip(a, b))


def scale(a, k):
    return tuple(x*k for x in a)


def dot(a, b):
    return sum((x*y for x, y in zip(a, b)), ZERO)


def norm2(a):
    return dot(a, a)


def at(p, d, t):
    return add(p, scale(d, t))


def gram(tri):
    a, b, c = tri
    e, f = sub(b,a), sub(c,a)
    ee, ef, ff = dot(e,e), dot(e,f), dot(f,f)
    det = ee*ff-ef*ef
    if det <= 0:
        raise ValueError("degenerate triangle outside model")
    return e, f, ee, ef, ff, det


def barycentric(tri, p):
    """Affine orthogonal-plane projection weights (also valid off plane)."""
    e, f, ee, ef, ff, det = gram(tri)
    w = sub(p, tri[0])
    we, wf = dot(w,e), dot(w,f)
    u, v = (ff*we-ef*wf)/det, (ee*wf-ef*we)/det
    return ONE-u-v, u, v


def restrict(interval, intercept, slope):
    """Intersect a closed rational interval with intercept+slope*t >= 0."""
    if interval is None:
        return None
    lo, hi = interval
    if slope > 0:
        lo = max(lo, -intercept/slope)
    elif slope < 0:
        hi = min(hi, -intercept/slope)
    elif intercept < 0:
        return None
    return (lo, hi) if lo <= hi else None


@dataclass(frozen=True)
class Feature:
    triangle: int
    primitive: str
    lo: F
    hi: F
    foot: tuple
    foot_delta: tuple
    a: F
    b: F
    c: F

    def value(self, t):
        return (self.a*t+self.b)*t+self.c

    def minimum(self, end):
        """Minimum squared-distance-minus-radius² on the valid prefix."""
        hi = min(self.hi, end)
        if self.lo > hi:
            return None
        t = self.lo
        if self.a > 0:
            t = min(hi,max(self.lo,-self.b/(2*self.a)))
        elif self.b < 0:
            t = hi
        return self.value(t)

    def exists(self, end):
        v = self.minimum(end)
        return v is not None and v <= 0

    def rational_first(self):
        """Return exact rational first event, or None for an irrational root.

        Only call on a feature that has a contact in [lo,hi].
        """
        if self.value(self.lo) <= 0:
            return self.lo
        require(self.a > 0, "positive quadratic for a new event")
        disc = self.b*self.b-4*self.a*self.c
        require(disc >= 0, "reachable root")
        sn, sd = isqrt(disc.numerator), isqrt(disc.denominator)
        if sn*sn != disc.numerator or sd*sd != disc.denominator:
            return None
        t = (-self.b-F(sn,sd))/(2*self.a)
        require(self.lo <= t <= self.hi and self.value(t)==0, "root in feature interval")
        return t


def features(start, end, radius, triangles):
    d = sub(end,start)
    result = []

    def emit(idx, name, interval, foot, foot_delta):
        if interval is None:
            return
        w, v = sub(start,foot), sub(d,foot_delta)
        result.append(Feature(idx,name,*interval,foot,foot_delta,
                              norm2(v),2*dot(w,v),norm2(w)-radius*radius))

    for idx, tri in enumerate(triangles):
        gram(tri)  # Reject degenerate input explicitly, before any result.
        w0, w1 = barycentric(tri,start), barycentric(tri,end)
        dw = sub(w1,w0)
        interval = (ZERO,ONE)
        for a,b in zip(w0,dw):
            interval = restrict(interval,a,b)
        # Affine plane foot via three weights.
        foot = tuple(sum((w0[i]*tri[i][k] for i in range(3)),ZERO) for k in range(3))
        foot_delta = tuple(sum((dw[i]*tri[i][k] for i in range(3)),ZERO) for k in range(3))
        emit(idx,"face",interval,foot,foot_delta)
        for i,j in ((0,1),(1,2),(2,0)):
            e = sub(tri[j],tri[i])
            u0, du = dot(sub(start,tri[i]),e)/norm2(e), dot(d,e)/norm2(e)
            interval = restrict((ZERO,ONE),u0,du)
            interval = restrict(interval,ONE-u0,-du)
            emit(idx,f"edge{i}{j}",interval,at(tri[i],e,u0),scale(e,du))
        for i,p in enumerate(tri):
            emit(idx,f"vertex{i}",(ZERO,ONE),p,vec(0,0,0))
    return result


@dataclass(frozen=True)
class Contact:
    triangle: int
    feature: str
    point: tuple
    barycentric: tuple
    distance2: F
    normal: tuple | None


@dataclass(frozen=True)
class Hit:
    state: str
    lower: F | None
    upper: F | None
    exact: bool
    center: tuple | None
    contacts: tuple
    possible: tuple


def contacts_at(t, start, end, radius, triangles, active):
    """Exact nearest point per contacting triangle, not a feature tie-break."""
    center = at(start,sub(end,start),t)
    result = []
    for idx, tri in enumerate(triangles):
        candidates = [f for f in active if f.triangle == idx and f.lo <= t <= f.hi]
        best = min((f.value(t),at(f.foot,f.foot_delta,t)) for f in candidates)
        value, point = best
        if value > 0:
            continue
        require(all(at(f.foot,f.foot_delta,t)==point
                    for f in candidates if f.value(t)==value), "unique closest point on convex triangle")
        weights = barycentric(tri,point)
        require(all(w>=0 for w in weights) and sum(weights)==1, "point on closed triangle")
        nz = [i for i,w in enumerate(weights) if w>0]
        if len(nz)==1:
            kind = f"vertex{nz[0]}"
        elif len(nz)==2:
            kind = "edge"+"".join(str(i) for i in nz)
        else:
            kind = "face"
        ds = norm2(sub(center,point))
        require(ds==value+radius*radius, "point and distance agreement")
        # No unique ball-contact normal at zero radius or strict overlap.
        normal = scale(sub(center,point),ONE/radius) if radius>0 and ds==radius*radius else None
        result.append(Contact(idx,kind,point,weights,ds,normal))
    return center,tuple(result)


def earliest(start, end, radius, triangles, bits=48):
    """Closed two-sided wall union. Exact rational or certified dyadic enclosure.

    Inputs deliberately require Fraction/integer values; no implicit floating
    point or tolerance. A hit at t=0 is not a new impact. For an irrational
    time the bracket is clear at lower and hit in the prefix at upper; upper
    need not itself overlap, e.g. an isolated tangency. No fabricated point.
    """
    if not isinstance(bits,int) or not 1 <= bits <= 128:
        raise ValueError("bits outside 1..128")
    if not isinstance(radius,(int,F)) or radius<0:
        raise ValueError("nonnegative exact rational radius required")
    start,end=vec(*start),vec(*end)
    radius=F(radius)
    triangles=tuple(tuple(vec(*p) for p in tri) for tri in triangles)
    active=features(start,end,radius,triangles)
    hits=[f for f in active if f.exists(ONE)]
    if not hits:
        return Hit("clear",None,None,False,None,(),())
    rational, irrational = [], []
    for f in hits:
        t=f.rational_first()
        if t is None:
            irrational.append(f)
        else:
            rational.append(t)
    best=min(rational) if rational else None
    # An irrational root cannot equal a rational time. Existence by best
    # proves that it is strictly earlier than the rational candidate.
    if best is not None and not any(f.exists(best) for f in irrational):
        c, contacts=contacts_at(best,start,end,radius,triangles,active)
        require(contacts, "exact contact has a witness")
        if best>0:
            require(all(x.distance2==radius*radius for x in contacts),"first impact must be on boundary")
            state="impact"
        else:
            state="initial-overlap" if any(x.distance2<radius*radius for x in contacts) else "initial-touch"
        return Hit(state,best,best,True,c,contacts,())
    lo,hi=ZERO,ONE
    require(not any(f.exists(lo) for f in hits), "nonrational event later than start")
    for _ in range(bits):
        mid=(lo+hi)/2
        if any(f.exists(mid) for f in hits):
            hi=mid
        else:
            lo=mid
    require(not any(f.exists(lo) for f in hits) and any(f.exists(hi) for f in hits), "bracket invariant")
    possible=tuple((f.triangle,f.primitive) for f in hits if f.exists(hi))
    return Hit("impact",lo,hi,False,None,(),possible)


# Independent prefix decision: closest pair on segment x triangle prism.
# Enumerate affine strata and solve their unconstrained least-squares system.
# A singular stratum need not be regularized: any attained minimum in it
# has a null direction and can be moved to a bounded subface with equal value.
def solve_linear(matrix, rhs):
    a=[list(row)+[r] for row,r in zip(matrix,rhs)]
    n=len(rhs)
    for k in range(n):
        pivot=next((i for i in range(k,n) if a[i][k]),None)
        if pivot is None:
            return None
        a[k],a[pivot]=a[pivot],a[k]
        factor=a[k][k]
        a[k]=[x/factor for x in a[k]]
        for i in range(n):
            if i!=k:
                factor=a[i][k]
                a[i]=[x-factor*y for x,y in zip(a[i],a[k])]
    return tuple(row[-1] for row in a)


def prism_minimum(start,end,tri,end_time):
    """Independent exact minimum over movement prefix and closed triangle."""
    direction=scale(sub(end,start),end_time)
    stop=add(start,direction)
    motion=((start,()),(stop,()),(start,(direction,)))
    triangle=[(p,()) for p in tri]
    triangle += [(tri[i],(sub(tri[j],tri[i]),)) for i,j in ((0,1),(1,2),(2,0))]
    triangle.append((tri[0],(sub(tri[1],tri[0]),sub(tri[2],tri[0]))))
    best=None
    for (p, pv),(q,qv) in product(motion,triangle):
        w=sub(p,q)
        cols=pv+tuple(scale(x,-ONE) for x in qv)
        system=[[dot(x,y) for y in cols] for x in cols]
        x=solve_linear(system,[-dot(w,v) for v in cols])
        if x is None:
            continue
        t=x[:len(pv)]
        u=x[len(pv):]
        if any(y<0 for y in t+u) or sum(t)>1 or sum(u)>1:
            continue
        displacement=w
        for direction,parameter in zip(cols,x):
            displacement=at(displacement,direction,parameter)
        dist=norm2(displacement)
        best=dist if best is None else min(best,dist)
    require(best is not None,"prism has vertices")
    return best


def fixture_tests():
    tri=(vec(0,0,0),vec(4,0,0),vec(0,4,0))
    half=F(1,2)
    cases=[
        ("face",vec(1,1,2),vec(1,1,-1),half,F(1,2),"face",vec(1,1,0)),
        ("later-edge",vec(2,F(-3,10),2),vec(2,F(-3,10),0),half,F(4,5),"edge01",vec(2,0,0)),
        ("raw-16.16-edge",vec(2,F(-3,8),2),vec(2,F(-3,8),0),F(5,8),F(3,4),"edge01",vec(2,0,0)),
        ("vertex",vec(-3,-4,0),vec(0,0,0),half,F(9,10),"vertex0",vec(0,0,0)),
        ("isolated-tangent",vec(F(-3,10),F(-2,5),1),vec(F(-3,10),F(-2,5),-2),half,F(1,3),"vertex0",vec(0,0,0)),
        ("edge-boundary",vec(2,0,2),vec(2,0,0),half,F(3,4),"edge01",vec(2,0,0)),
        ("point-ray",vec(1,1,1),vec(1,1,-2),ZERO,F(1,3),"face",vec(1,1,0)),
        ("end-touch",vec(1,1,2),vec(1,1,half),half,ONE,"face",vec(1,1,0)),
        ("reverse-side",vec(1,1,-2),vec(1,1,0),half,F(3,4),"face",vec(1,1,0)),
        ("parallel-entry",vec(-2,1,half),vec(2,1,half),half,F(1,2),"edge02",vec(0,1,0)),
    ]
    for name,p,q,r,t,kind,point in cases:
        hit=earliest(p,q,r,[tri])
        require(hit.exact and hit.lower==t and hit.state=="impact",name+" time")
        require(len(hit.contacts)==1 and hit.contacts[0].feature==kind and hit.contacts[0].point==point,name+" feature")
        if r==0:
            require(hit.contacts[0].normal is None,name+" no zero-radius normal")
        else:
            require(norm2(hit.contacts[0].normal)==1,name+" unit normal")
        require(prism_minimum(p,q,tri,t)==r*r,name+" independent witness")
    # Compare one exactly 16.16-representable edge witness with the
    # already qualified historical bounded ordinary model, not the oracle.
    from verify_d1_fvi_folded_face import ordinary
    qraw=65536
    raw=lambda v: tuple(int(x*qraw) for x in v)
    p,q,r=vec(2,F(-3,8),2),vec(2,F(-3,8),0),F(5,8)
    kind,center,plane,edge=ordinary(raw(p),raw(q),tuple(raw(x) for x in tri),
                                    (0,0,qraw),raw(tri[0]),int(r*qraw))
    require(kind=="EDGE" and center==raw(vec(2,F(-3,8),r))
            and plane==raw(vec(2,F(-3,8),0)) and edge==raw(vec(2,0,0)),"historical premature edge")
    old_t=(p[2]-F(center[2],qraw))/(p[2]-q[2])
    require(old_t==F(11,16) and earliest(p,q,r,[tri]).lower==F(3,4),"old vs actual first time")
    # Explicit status distinctions and zero movement.
    require(earliest(vec(1,1,F(1,4)),vec(1,1,2),half,[tri]).state=="initial-overlap","initial overlap")
    touch=earliest(vec(1,1,half),vec(1,1,half),half,[tri])
    require(touch.state=="initial-touch" and touch.lower==0,"stationary tangent")
    require(earliest(vec(1,1,half),vec(1,1,2),half,[tri]).state=="initial-touch","touch moving away")
    require(earliest(vec(1,1,half),vec(1,1,0),half,[tri]).state=="initial-touch","touch moving inward")
    require(earliest(vec(1,1,0),vec(1,1,1),ZERO,[tri]).state=="initial-touch","zero-radius initial touch")
    require(earliest(vec(1,1,2),vec(1,1,2),half,[tri]).state=="clear","stationary clear")
    require(earliest(vec(1,1,2),vec(1,1,-2),half,[]).state=="clear","empty wall union")
    # Non-dyadic irrational edge entry: r=1/2, in-plane gap=1/4 -> z=sqrt(3)/4.
    p,q=vec(2,F(-1,4),2),vec(2,F(-1,4),0)
    h=earliest(p,q,half,[tri])
    require(not h.exact and h.upper-h.lower==F(1,2**48) and h.center is None
            and h.contacts==() and (0,"edge01") in h.possible,"irrational enclosure")
    require(prism_minimum(p,q,tri,h.lower)>half*half and prism_minimum(p,q,tri,h.upper)<=half*half,"irrational bracket independent")
    # Simultaneous diagonal contact in both closed triangles (not a unique
    # material/normal decision): local feature labels follow each winding.
    other=(vec(4,0,0),vec(4,4,0),vec(0,4,0))
    seam=earliest(vec(2,2,2),vec(2,2,0),half,[tri,other])
    require(seam.exact and seam.lower==F(3,4) and len(seam.contacts)==2
            and all(c.point==vec(2,2,0) for c in seam.contacts),"simultaneous diagonal")
    # FVI-09: exact reference agrees with earlier independent distance proof.
    folded=(vec(0,0,0),vec(4,0,0),vec(4,4,0),vec(0,4,-1))
    faces=(folded[:3],(folded[2],folded[3],folded[0]))
    p,q=vec(F(3,2),2,2),vec(F(3,2),2,F(7,16))
    require(earliest(p,q,half,faces).state=="clear","FVI-09 remains clear")
    require(prism_minimum(p,q,faces[0],ONE)==F(81,256),"FVI-09 ABC exact minimum")
    require(prism_minimum(p,q,faces[1],ONE)>=F(9,32),"FVI-09 CDA lower bound")
    # Nearby longer sweep contacts the same folded wall; first real touch
    # must be later than the historical offset-plane center z=1/2.
    longer=vec(F(3,2),2,0)
    h=earliest(p,longer,half,faces)
    require(h.state=="impact" and h.lower>F(3,4),"later folded collision")
    require(prism_minimum(p,longer,faces[0],h.lower)>half*half
            and prism_minimum(p,longer,faces[1],h.lower)>half*half,"longer prefix clear")
    # Exact first event from two rational walls.
    near=tuple(add(x,vec(0,0,1)) for x in tri)
    p,q=vec(1,1,2),vec(1,1,-2)
    h=earliest(p,q,half,[tri,near])
    require(h.exact and h.lower==F(1,8) and h.contacts[0].triangle==1,"earliest of two walls")
    # Mixed candidates: the rational face can win before the irrational edge
    # or lose to it. The two surfaces are deliberately independent triangles.
    p,q=vec(2,F(-1,4),2),vec(2,F(-1,4),0)
    broad=(vec(0,-4,0),vec(4,-4,0),vec(0,4,0))
    h=earliest(p,q,half,[tri,broad])
    require(h.exact and h.lower==F(3,4) and h.contacts[0].triangle==1,"rational beats irrational")
    lowered=tuple(add(x,vec(0,0,F(-1,4))) for x in broad)
    h=earliest(p,q,half,[tri,lowered])
    require(not h.exact and h.upper<F(7,8) and (0,"edge01") in h.possible
            and all(i==0 for i,_ in h.possible),"irrational beats rational")
    # Same time, distinct physical points and wall-to-center directions.
    vwall=(vec(0,-4,0),vec(0,4,0),vec(0,0,8))
    floor=(vec(-4,-4,0),vec(4,-4,0),vec(0,8,0))
    p,q=vec(2,0,2),vec(0,0,0)
    h=earliest(p,q,ONE,[vwall,floor])
    require(h.exact and h.lower==F(1,2) and len(h.contacts)==2
            and {c.point for c in h.contacts}=={vec(0,0,1),vec(1,0,0)}
            and {c.normal for c in h.contacts}=={vec(1,0,0),vec(0,0,1)},"simultaneous distinct contacts")
    # Validate domain rather than silently reinterpret malformed geometry.
    for bad in ((-half,[tri]),(half,[(tri[0],tri[0],tri[2])])):
        try:
            earliest(p,q,bad[0],bad[1])
        except ValueError:
            pass
        else:
            raise AssertionError("invalid input accepted")
    print("PASS: named face/edge/vertex/tangent, zero motion/radius, overlap, tie, irrational and FVI-09 controls")
    print("FVI-09: exact prism minimum ABC=81/256, CDA>=9/32, r²=1/4; no hit")
    print("true edge: t=4/5, surface=(2,0,0), center=(2,-3/10,2/5); raw 16.16 edge t=3/4 (old t=11/16); isolated tangent t=1/3")


def random_tests():
    rng=Random(0xD1F109)
    def point():
        return vec(*(F(rng.randint(-8,8),2) for _ in range(3)))
    count=0
    outcomes={"clear":0,"initial-overlap":0,"initial-touch":0,"impact":0}
    exacts=irrationals=prefix_tests=0
    while count<240:
        tri=(point(),point(),point())
        try:
            gram(tri)
        except ValueError:
            continue
        p,q=point(),point()
        radius=F(rng.randint(0,8),4)
        hit=earliest(p,q,radius,[tri],bits=32)
        active=features(p,q,radius,[tri])
        for t in (ZERO,F(1,7),F(2,3),ONE):
            expected=prism_minimum(p,q,tri,t)<=radius*radius
            require(any(f.exists(t) for f in active)==expected,"independent prefix agreement")
            prefix_tests+=1
        outcomes[hit.state]+=1
        if hit.state=="clear":
            require(prism_minimum(p,q,tri,ONE)>radius*radius,"clear independent")
        elif hit.exact:
            exacts+=1
            require(prism_minimum(p,q,tri,hit.upper)<=radius*radius,"exact independent")
            if hit.lower>0:
                require(prism_minimum(p,q,tri,hit.lower)==radius*radius,"tight first hit")
                for t in (hit.lower/2,hit.lower*(1-F(1,2**20))):
                    require(prism_minimum(p,q,tri,t)>radius*radius,"earlier clear")
        else:
            irrationals+=1
            require(prism_minimum(p,q,tri,hit.lower)>radius*radius
                    and prism_minimum(p,q,tri,hit.upper)<=radius*radius,"isolated independent")
        # Reversing/cycling triangle winding changes labels, not physical result.
        reversed_hit=earliest(p,q,radius,[(tri[0],tri[2],tri[1])],bits=32)
        require((hit.state,hit.lower,hit.upper,hit.exact)==
                (reversed_hit.state,reversed_hit.lower,reversed_hit.upper,reversed_hit.exact),"winding invariance")
        if hit.exact:
            require(tuple(c.point for c in hit.contacts)==tuple(c.point for c in reversed_hit.contacts),"physical point invariant")
        count+=1
    print(f"PASS: {count} deterministic random sweeps, {prefix_tests} independent prism prefixes, "
          f"{exacts} exact events, {irrationals} isolated irrational events; outcomes={outcomes}")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test",action="store_true",required=True)
    parser.parse_args()
    fixture_tests()
    random_tests()


if __name__=="__main__":
    main()
