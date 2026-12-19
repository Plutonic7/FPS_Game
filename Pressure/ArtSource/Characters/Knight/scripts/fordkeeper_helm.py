"""Fordkeeper revision. A separate storm brim and tapered rain cover over the closed visor.
All drafts and final review renders are made from original mesh surfaces in Blender.
"""
from forms import *

def storm_helm(d):
    tag='head'
    # The brim rises on the sword side. The nape is cut back above the mantle.
    def rim(u,t):
        a=(u-.5)*tau
        f=max(0,cos(a))
        rear=max(0,-cos(a))
        sweep=bell((a+1.58)/.62)
        scoop=bell((a-1.16)/.58)
        # Broken edge on the wearer's left, and a rolled-under corner near the ear.
        rips=1.65*bell((a-.86)/.039)+.73*bell((a-.99)/.024)+.76*bell((a+2.02)/.046)
        turn=bell((a+.974)/.586)
        w=lerp(23.8-1.46*sweep+1.16*scoop-6.37*turn,10.17,t)
        dep=lerp(22.97-7.7*rear**1.17-6.51*turn,13.91,t)
        free=1-t
        fall=169.37-1.49*f**5+.13*rear+4.72*sweep-1.15*scoop
        fall+=1.15*sin(a*2-.86)+.51*cos(a*5-.1)+.2*sin(7*a+.18)
        fall+=2.23*bell((a-1.69)/.31)+1.29*bell((a+.49)/.25)
        fall+=.25*sin(a*12+.27)*(.32+.68*scoop)
        fall+=3.12*f**3+1.67*turn+3.24*rear**1.5
        z=lerp(fall,173.73+.28*cos(a),signed(t,1.43))
        z+=.85*sin(pi*t)*cos(3*a+.7)-.56*sin(pi*t)*sweep
        z+=.77*bell((a-1.85)/.38)*free**6
        z+=.15*sin(11*a+2*t)*sin(pi*t)
        dev=.48*cos(4*a-.5)+.39*sin(5*a+.8)+.26*cos(9*a+.37)
        fade=dev*free**2-rips*free**4
        return oval(z,w+fade,dep+fade,-2.01+.68*rear*free,.26*free,.965,a)
    cover=d.part('h',tag,'Rain brim · rolled sword edge','rain',rim,n=192,m=17,cycle=True,
                 thick=.39,bevel=.081,zone='brim')
    cover['purpose']='Worn leather over a sprung steel rim. Clearance for the shoulder carry on the right.'
    g=d.piece('h',tag,'Blackened edge · two splits and a riveted mend','brim')
    # A narrow exposed lip catches highlights from beneath the wide overhang.
    g.stripe('deep',lambda u,t:rim(u,t)-Z*.22,.008,.226,n=224,cycle=True)
    g.stripe('welt',rim,.038,.082,n=210,cycle=True)
    g.stripe('hide',rim,.079,.105,n=212,cycle=True)
    g.stripe('darkgold',lambda u,t:rim(u,t)-Z*.407,.064,.112,n=204,cycle=True)
    for lo,hi in ((.15,.254),(.415,.489),(.592,.627),(.664,.731),(.759,.786),(.938,.981)):
        g.stripe('silver',lambda u,t:rim(u,t)-Z*.267,-.005,.061,lo,hi,n=29)
    for i in range(117):
        u=i/117
        if .626<u<.661 or .17<u<.185:continue
        g.stripe('welt' if i%7 else 'thread',rim,.132,.046,u,u+.0043,n=3)
    for i in range(16):
        a=(i+.5)/16
        v=rim(a,.86)
        g.pin('darkgold',v+Z*.06,Z,.231,.15)
        g.pin('darkgold',v-Z*.44,-Z,.22,.132)
    mend(g,rim,.643,.31,.027,.38,3)
    scars(g,rim,.392,.52,-.084,.36,2)
    g.send()
    # Stitched gores, a strong pinch at the front and an off-centre sunken top.
    keys=[(0,10.98,14.11,-2.16,0,172.79),
          (.105,11.25,14.21,-2.12,.02,174.26),
          (.31,10.65,13.21,-1.67,.27,177.29),
          (.405,10.55,13.18,-1.39,.36,178.39),
          (.576,9.38,11.97,-.94,.75,181.6),
          (.75,7.97,10.26,-.14,1.56,184.57),
          (.91,6.17,8.16,.57,2.14,186.89),
          (.974,5.63,7.7,.86,2.32,187.54),
          (1.,5.25,7.29,1.04,2.44,187.65)]
    def crown(u,t):
        a=tau*(u-.5)
        w,b,cy,cx,z=interp(keys,t)
        pinches=bell((abs(a)-.623-.048*sin(t*9))/.321)
        shape=clamp((t-.265)/.63)
        divot=bell((a+1.74)/.56)*bell((t-.55)/.135)
        strain=.25*sin(a*6+2.9*t)*sin(2.7*t)**2+.18*cos(a*5-1.3)*t
        fold=.29*bell((t-.39-.029*cos(a*2))/.05)-.18*bell((t-.46-.035*cos(a*2))/.04)
        delta=strain+fold-1.62*pinches*shape-.91*divot+.34*bell(a/.15)*shape
        z+=t**1.4*(.94*cos(a-.12)-.86*sin(a)+.34*cos(3*a-.7))-.14*sin(a+.44)
        z+=.17*math.sin(t*4.3+a*2.0)+2.88*t*t-.58*sin(a)*t**3
        cx+=2.64*t**3
        w-=1.78*t**2
        b-=2.05*t**2
        return oval(z,w+delta,b+delta,cy,cx,.945,a)
    def top(u,t):
        a=tau*(u-.5)
        p=crown(u,1)
        end=V((5.13,1.45,189.45))
        q=p.lerp(end,t)
        q.z+=.16*sin(t*pi*2)-.92*sin(t*pi)*cos(a)**2
        return q
    g=d.piece('h',tag,'Tapered crown · pinched and folded','helm')
    profiles=[[crown(i/112,t) for i in range(112)]for t in polyline(0.,1.,43)]
    profiles.extend([[top(i/112,t) for i in range(112)]for t in (.018,.1,.24,.41,.62,.81,.964,.992)])
    g.surface('rain',profiles,True,True)
    g.send()
    g=d.piece('h',tag,'Crown seams and field repair','helm')
    g.stripe('hide',crown,.992,.105,n=120,cycle=True)
    for i,u in enumerate((.054,.308,.694,.948)):
        path=[(u,.318),(u+.017,.57),(u+.01,.84),(u,.992)]
        g.ridge('hide',crown,path,.106,n=36)
        for j in range(12):
            t=.39+.048*j
            u0=u+.007*sin((t-.39)*5)
            g.ridge('welt',crown,[(u0+.002,t),(u0+.003,t+.021)],.048,n=3)
    mend(g,crown,.738,.697,.038,.25,3)
    scars(g,crown,.404,.68,.065,.127,2)
    g.send()
    # A narrow belt keeps the crown on. The small brass buckle echoes the sword belt.
    def hatband(u,t):
        a=tau*(u-.5)
        ft=.093+.208*t+.031*sin(a-.76)+.01*cos(2*a+.1)
        p=crown(u,ft)
        side=unit((sin(a),-cos(a),.18))
        return p+side*(.357+.04*sin(5*a+3*t))
    d.part('h',tag,'Hatband · saddle leather','leather',hatband,n=104,m=5,cycle=True,thick=.27,bevel=.07,zone='helm')
    g=d.piece('h',tag,'Latten keeper and worn strap','helm')
    for t in (.022,.972):g.stripe('welt',hatband,t,.085,cycle=True,n=116)
    u=.605
    out=normal(hatband,u,.48)
    across=unit(hatband(u+.002,.5)-hatband(u-.002,.5))
    up=unit(hatband(u,.9)-hatband(u,.1))
    center=hatband(u,.51)+out*.38
    g.buck(center,across,up,4.82,3.42,'gold',.229)
    for z in (.544,.549,.654,.659,.97,.976):
        g.ridge('darkgold' if z in (.544,.654,.97) else 'gold',hatband,[(z,.01),(z,1.01)],.127,n=9)
    for i in range(6):
        x=.383+.026*i
        n=normal(hatband,x,.46)
        p=hatband(x,.46)+n*.043
        g.ring('darkgold',p,n,.22,.062,n=10)
        g.pin('hole',p+n*.01,n,.167,.059,steps=9)
    for j in range(3):
        x=.68+.022*j
        g.pin('gold',hatband(x,.55),normal(hatband,x,.55),.207)
    g.send()
