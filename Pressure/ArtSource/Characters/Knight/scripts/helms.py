"""Three closed helm constructions. The ocular is a gap between two separately modelled shells."""
from forms import *

def helm(d):
    tag='head'
    v=d.id
    # Inner hood remains in deep shadow at the eyes.
    hood=barrel([(154.7,6,8,-3,0),(159,7.4,9.53,-3.61,0),(165,8.42,10.51,-3.34,0),(171,8.6,10.82,-2.78,0),(178,5,7,-2.42,0)])
    g=d.piece('h',tag,'Hood · black ocular well','helm')
    g.shape('hole',hood,n=40,m=14)
    g.send()
    if v=='A':power=.91
    elif v=='B':power=.97
    else:power=.75
    def slot(a):
        f=max(0,cos(a))
        if v=='A':
            return 167.19+1.9*abs(sin(a))-1.06*bell(a/.22)-2.36*(1-f)
        if v=='B':return 166.83+.77*f-2.02*(1-f)
        return 166.6+.36*f-1.29*(1-f)
    def gap(a):
        return (1.34 if v!='B' else 1.71)*clamp((1.39-abs(a))/.23)
    def bowl(u,t):
        a=tau*(u-.5)
        f=max(cos(a),0)
        if v=='A':
            k=t*pi*.5
            width=9.86*cos(k)**.82
            depth=(12.91+.98*max(0,-cos(a)))*cos(k)**.8
            z=lerp(slot(a),181.61,sin(k)**1.26)
            z+=.41*bell(sin(a)/.1)
            y=-2.76+.78*t-1.81*bell(a/.42)*(1-t)**2
        elif v=='B':
            k=t*pi*.5
            width=10.44*cos(k)**.84
            depth=13.27*cos(k)**.88
            y=-2.48+2.43*t
            z=lerp(slot(a),181.35,sin(k)**1.31)
        else:
            width=lerp(10.09,9.37,t)-2.42*t**9
            depth=lerp(12.42,11.34,t)-3.01*t**9
            y=-2.94+.96*t
            z=lerp(slot(a),181.85,t)+.46*cos(a)*sin(pi*t)
        width=max(.115,width)
        depth=max(.125,depth)
        return oval(z,width,depth,y,0,power,a)
    g=d.piece('h',tag,'Skull · '+{'A':'fluted ogive','B':'swept bowl','C':'hammered square'}[v],'helm')
    g.shape('blue' if v=='A' else 'plate',bowl,n=72,m=23)
    g.send(bevel=.095)
    def face(u,t):
        a=tau*(u-.5)
        front=max(0,cos(a))
        rear=max(0,-cos(a))
        if v=='A':
            bottom=156.12+3.52*sin(a)**2-2.01*front**5
            w=lerp(7.37,9.95,t)+.47*sin(pi*t)
            dep=lerp(10.31,12.83,t)
            y=lerp(-3.07,-2.79,t)-front**5*(2.11+.57*t)-1.26*bell(a/.13)
            pw=.91
        elif v=='B':
            bottom=155.41+1.42*sin(a)**2+.92*rear
            w=lerp(8.63,10.03,t)
            dep=lerp(10.38,13.06,t)
            y=-3.17-.98*front**3+rear**3*lerp(5.32,1.02,t)
            pw=.95
        else:
            bottom=154.93+2.07*abs(sin(a))**4+.98*rear
            w=lerp(9.22,10.09,t)
            dep=lerp(11.42,12.48,t)
            y=-3.19-1.49*front**3
            pw=.72
        z=lerp(bottom,slot(a)-gap(a),t)
        return oval(z,w,dep,y,0,pw,a)
    d.part('h',tag,'Bevor · '+{'A':'folded prow','B':'lapped neck','C':'prison door'}[v],'plate' if v!='B' else 'blue',face,n=76,m=13,cycle=True,thick=.39,bevel=.086,zone='helm')
    g=d.piece('h',tag,'Ocular bevels and bottom roll','helm')
    border(g,face,1,'silver',.185,cycle=True,n=78)
    border(g,face,0,'darkgold',.19,13,True,n=72)
    border(g,bowl,0,'gold' if v=='C' else 'silver',.19,cycle=True,n=78)
    for s in (-1,1):
        # Hinge axes, washers and retaining pins.
        u=.5+.236*s
        p=bowl(u,.107)
        n=unit((s,-.02,0))
        g.pin('deep',p,n,1.81,.61,18)
        g.pin('darkgold',p+n*.47,n,1.38,.45,16)
        g.ring('gold',p+n*.72,n,1.02,.171)
        g.pin('silver',p+n*.95,n,.52,.25,10)
        g.ridge('deep',face,[(u,.98),(u-.017*s,.41),(u-.072*s,.02)],.142)
        for i in range(3):
            p=face(u-.014*s,.7-.18*i)
            g.pin('darkgold',p,X*s,.23)
    g.send()
    if v=='A':
        # Low central keel and paired lobes. A single repair on the wearer’s right.
        g=d.piece('h',tag,'Belfry arris and stitch','helm')
        for s in (1,-1):
            for i in range(2):
                u=.5+s*(.051+i*.056)
                g.ridge('plate',bowl,[(u,.025),(u+s*.041,.21),(.5+s*.044,.82),(.5+s*.006,.977)],lambda t:.175+.27*sin(pi*t))
            g.ridge('darkgold',face,[(.5+s*.116,.976),(.5+s*.082,.67),(.5+s*.058,.47),(.5+s*.038,.125)],.192)
            g.ridge('gold',face,[(.5+s*.123,.976),(.5+s*.088,.68),(.5+s*.066,.47),(.5+s*.045,.125)],.079)
        g.ridge('silver',face,[(.5,.06),(.5,.99)],.12)
        for u in (.5,0):
            g.ridge('darkgold',bowl,[(u,.122),(u,.96)],lambda t:.39+.23*sin(pi*t))
            g.ridge('gold',bowl,[(u,.115),(u,.92)],.162)
        g.stripe('gold',bowl,.131,.14,lo=.239,hi=.761,n=50)
        for s in (-1,1):
            for j in range(4):
                u=.5+s*(.015+.011*j)
                z=.35+j*.062
                g.ridge('hole',face,[(u,z-.11),(u+.006*s,z+.184)],.179,n=9)
                g.ridge('silver',face,[(u+.0026,z-.108),(u+.006*s+.0026,z+.154)],.059,n=9)
        scars(g,bowl,.427,.364,.051,.34,3)
        mend(g,face,.365,.438,.044,.45)
        g.send()
    elif v=='B':
        # The long side corners shed spray. Cut the nape high to clear a backward glance.
        def brim(u,t):
            a=(u-.5)*tau
            rear=max(0,-cos(a))
            relief=bell((a+1.41)/.66)
            w=lerp(16.13-2.42*relief,9.48,t)
            b=lerp(17.53-.77*rear,12.01,t)
            z=lerp(168.89-1.64*rear**1.6+.87*max(0,cos(a))+2.31*relief,172.86,.8*t+.2*t*t)
            z-=1.18*bell((a-.92)/.115)*(1-t)**2
            return oval(z,w,b,-1.71+(1-t)*.83*rear,0,.955,a)
        d.part('h',tag,'War brim · turned under sword','plate',brim,n=90,m=9,cycle=True,thick=.48,bevel=.145,zone='brim')
        g=d.piece('h',tag,'Brim binding','brim')
        border(g,brim,0,'darkgold',.27,13,True,n=90)
        g.stripe('silver',brim,.111,.114,n=90,cycle=True)
        g.stripe('leather',brim,.904,.41,n=84,cycle=True)
        scars(g,brim,.62,.44,.037,.52,3)
        g.send()
        g=d.piece('h',tag,'Wind slots and nape','helm')
        for j in range(3):
            g.ridge('hole',face,[(.524,.29+j*.17),(.583,.39+j*.17),(.654,.34+j*.16)],.18)
            g.ridge('silver',face,[(.524,.269+j*.17),(.583,.37+j*.17),(.654,.32+j*.16)],.073)
        mend(g,face,.427,.526,.035,.52)
        # A turned nape, like the overlapping strakes of a boat.
        for t in (.14,.39,.61):
            for a,b in [(0,.223),(.777,1)]:g.stripe('silver',face,t,.21,a,b,n=23)
        g.send()
    else:
        g=d.piece('h',tag,'Stapled crown and barred return','helm')
        for t in [.095,.78,.86]:
            g.stripe('darkgold' if t<.86 else 'silver',bowl,t,.194,cycle=True,n=76)
        for j in range(13):
            u=(j+.5)/13
            g.pin('gold',bowl(u,.72),normal(bowl,u,.72),.27)
        for s in (1,-1):
            u=.5+s*.136
            g.ridge('darkgold',bowl,[(u,.02),(u,.8)],.211)
            g.ridge('gold',face,[(u,.98),(u-s*.049,.02)],.15)
        for i in range(-3,4):
            u=.5+i*.026
            t=.25+.034*abs(i)
            g.ridge('hole',face,[(u,t),(u,.74)],lambda x:.17+.21*sin(pi*x),n=11)
            g.ridge('silver',face,[(u+.005,t),(u+.005,.71)],.083,n=11)
        scars(g,face,.587,.58,.044,.71,3)
        mend(g,bowl,.44,.44,.052,.57)
        g.send()
