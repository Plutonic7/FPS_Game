"""Pauldron geometry, removable cloth, and throat protection."""
from forms import *
from cuirass import chestpoint,HIP

def shoulder(d,s):
    v=d.id
    l=pair(s)
    tag='cap_'+l
    p=rigref.H['upperarm_'+l]
    # Sweep the rim higher at the shoulder socket. The flange stops under the arm.
    big=v=='A' and s==1
    xrad={'A':12.65 if big else 10.38,'B':10.07,'C':11.42}[v]
    yrad={'A':12.12 if big else 10.63,'B':10.54,'C':11.17}[v]
    high={'A':11.4 if big else 9.76,'B':9.29,'C':10.5}[v]
    flat={'A':.9,'B':1,'C':.68}[v]
    x0=1.77 if big else 1.34
    def spaulder(u,t):
        a=lerp(-1.01,pi+1.01,u)
        h=max(.0,sin(a))
        b=cos((.031+.45*t)*pi)
        if v=='C':b=cos((.026+.452*t)*pi)**.61
        z=sin((.026+.452*t)*pi)*high-1.8
        z+=(-2.1*h+2.36*max(0,-sin(a)))*(1-t)**2
        z+=1.84*abs(cos(a))**3*(1-t) if v=='A' else 0
        z+=2.6*(1-t)**3 if v=='B' else 0
        if v=='C':z-=1.18*abs(cos(2*a))*(1-t)
        w=xrad*b+.34*(1-t)**5
        y=yrad*b
        if v=='A':
            w+=.24*cos(a*9)*b
            y+=.22*cos(a*9)*b
        return p+V((s*(x0+w*signed(sin(a),flat)+1.46*(1-t)),y*signed(-cos(a),flat)-.52,z))
    d.part('s',tag,'Crown of shoulder '+l,'plate' if v!='B' else 'blue',spaulder,n=43,m=16,flip=s<0,thick=.42,bevel=.16,zone='pauldron')
    g=d.piece('s',tag,'Shoulder crown lines '+l,'pauldron')
    g.oval('plate',p+V((s*x0,-.55,high-1.83)),(1.61,1.66,.43),steps=14,rings=5)
    border(g,spaulder,0,'gold' if big else 'silver',.22,9,sgn=s,twice=True,n=43)
    for u in [.015,.985]:g.ridge('darkgold',spaulder,[(u,.02),(u,.98)],.24)
    if v=='A':
        for u in [.18,.32,.5,.67,.82]:
            g.ridge('silver' if u==.5 else 'blue',spaulder,[(u,.11),(u,.86)],lambda t:.082+.23*sin(pi*t))
        if big:scars(g,spaulder,.31,.44,.17,.42,4)
    if v=='C':
        for i in (.12,.32,.63,.86):
            g.ridge('darkgold',spaulder,[(i,.02),(i,.72)],.19)
        if s<0:mend(g,spaulder,.247,.46,.154,.34)
    g.send()
    # Shoulder lames follow the upper arm socket. Their length and edge breaks differ.
    count={'A':3 if big else 2,'B':4,'C':2}[v]
    for j in range(count):
        band=j/max(1,count-1)
        def leaves(u,t):
            a=lerp(-.57,pi+.47,u)
            h=max(0,sin(a))
            height={'A':4.38,'B':4.10,'C':5.81}[v]
            z=1.1-height*(1-t)-j*(height-1.02)
            z+=(-2.58*h+max(0,-sin(a))*3)
            if v=='A':z+=-1.87*h**5+1.4*cos(a)**2
            if v=='B':z+=2.45-1.39*h**4
            if v=='C':z-=1.99*sin(3*pi*u)**2*(1-t)
            r1=xrad-1.16-1.38*band+.78*(1-t)
            r2=yrad-1.32-1.57*band+1.16*(1-t)
            x=x0+1.56+(1.11 if v!='B' else .95)*(j+1-t)+r1*signed(sin(a),flat)
            if v=='C':x+=.68*h**6
            return p+V((s*x,-.54-r2*signed(cos(a),flat),z))
        d.part('s',tag,'Pauldron %s · %02d'%(l,j+1),'blue' if v=='A' else ('plate' if j%2==0 else 'blue'),leaves,n=35,m=6,flip=s<0,thick=.29,bevel=.095,zone='pauldron')
        g=d.piece('s',tag,'Shoulder lap %s · %02d'%(l,j+1),'pauldron')
        border(g,leaves,0,'gold' if j==count-1 and v=='C' else 'silver',.134,sgn=s,n=35)
        for u in [.044,.188,.805,.955]:
            g.pin('gold',leaves(u,.38),normal(leaves,u,.38)*s,.31)
        if j==count-1 and s<0:scars(g,leaves,.29,.46,.17,.51,2)
        g.send()
    if big:
        # A short, broad sword breaker folded from the lip of a cracked bell.
        # A missing corner is visible in silhouette without any horn above the head.
        def stop(u,t):
            a=lerp(-.38,2.46,u)
            nick=2.04*bell((u-.562)/.039)+.54*bell((u-.513)/.023)
            h=3.31+9.17*sin(pi*u)**.79-nick
            x=6.8*sin(a)+.64+1.2*t+1.33*t**4
            return p+V((x,(-9.13-.67*t)*cos(a)-.72,4.36+1.63*cos(a)+t*h))
        d.part('s',tag,'Broken bell · raised left stop','blue',stop,n=60,m=10,thick=.64,bevel=.14,zone='stop')
        g=d.piece('s',tag,'Bell mouth and crack','stop')
        border(g,stop,1,'gold',.32,0,False,twice=True,n=60)
        for u in (.005,.998):
            g.ridge('silver',stop,[(u,0),(u,1)],.195)
        for u in (.07,.23,.39,.55,.71,.87):
            g.pin('gold',stop(u,.25),normal(stop,u,.25),.327)
            g.ridge('darkgold',stop,[(u,.29),(u,.86)],lambda t:.125+.092*sin(pi*t))
        for a,b in [((.56,.99),(.534,.79)),((.534,.79),(.563,.75)),((.563,.75),(.527,.56))]:
            g.ridge('hole',stop,[a,b],.116)
        mend(g,stop,.545,.712,.031,.36)
        g.send()
    if v=='A' or (v=='C' and s<0):
        center=p+V((-s*1.34,-yrad-.91,-1.13))
        disk(d,tag,center,unit((.25*s,-1,.21)),4.4 if big else 3.08,'s','Besagew '+l)

def disk(d,tag,c,normal,R,group,name):
    n=unit(normal)
    f=axis_z(n)
    g=d.piece(group,tag,name,'pauldron' if group=='s' else 'clasp')
    g.oval('deep',c,(R,R,R*.29),f,28,8)
    g.ring('gold',c+n*R*.103,n,R*.917,.187)
    g.ring('darkgold',c+n*R*.232,n,R*.65,.16)
    g.pin('gold',c+n*R*.28,n,R*.24,R*.09,12)
    for i in range(7):
        a=tau*i/7
        g.pin('silver',c+f@V((R*.74*cos(a),R*.74*sin(a),R*.21)),n,.17)
    if name=='Ferry token':
        g.ring('gold',c+n*(R*.269),n,R*.397,.104)
        # Three punches round one edge of the token and a worn slot at the top.
        for i in (-1,0,1):
            a=-pi/2+i*.49
            g.pin('hole',c+f@V((R*.51*cos(a),R*.51*sin(a),R*.263)),n,.25,.111)
        g.link('hole',c+f@V((0,R*.47,R*.274)),f@X,f@Y,.78,.22,.128)
    g.send()

def throat(d):
    v=d.id
    tag='spine_04'
    g=d.piece('t',tag,'Gorget rolls','gorget')
    for j in range(1):
        def ring(u,t):
            a=tau*(u-.5)
            z=145.18+6.15*t+2.3*abs(sin(a))-5.46*max(0,cos(a))**4*(1-.33*t)
            if v=='A':z-=2.21*max(0,cos(a))**2
            return chestpoint(v,a,z,1.77-.39*t)
        d.part('t',tag,'Falling gorget %d'%j,'blue',ring,n=56,m=6,cycle=True,thick=.39,bevel=.09,zone='gorget')
        border(g,ring,0,'gold' if not j else 'silver',.224,12,True,n=56)
    g.send()
    if v=='C':
        # A pair of splayed standing leaves. Space between them is the outline cue.
        for s in (-1,1):
            def collar(u,t):
                a=s*lerp(.78+.25*t,pi+.01,u)
                h=7.51+10.71*sin(pi*u)**.94+2.43*sin(2*pi*u)
                return oval(148.3+t*h,13.41+4.43*t,12.31+2.6*t,.84+2.03*t,0,.88,a)
            d.part('t',tag,'Standing leaf '+pair(s),'blue',collar,n=36,m=8,flip=s<0,thick=.67,bevel=.17,zone='collar')
            g=d.piece('t',tag,'Brass bound leaf '+pair(s),'collar')
            border(g,collar,1,'gold',.39,8,sgn=s,n=36)
            g.ridge('gold',collar,[(0,0),(0,1)],.29)
            g.ridge('silver',collar,[(.04,.1),(.04,.92)],.12)
            for a in (.28,.52,.76):g.ridge('darkgold',collar,[(a,.24),(a-.09,.89)],.19)
            g.send()
    if v in ('A','B'):
        # Cloth has its own silhouettes and object boundaries. It never closes behind the sword.
        def cowl(u,t):
            a=tau*(u-.5)
            front=max(cos(a),0)
            hang=(9.61 if v=='B' else 4.2)*front**2
            folds=.53*cos(19*t+1.8*sin(2*a+1))+.48*sin(9*t+4*a)+.19*cos(15*a+t*2)
            z=lerp(149.9-hang+1.71*sin(a+.98)+2.11*abs(sin(a)),155.98+.72*sin(a-1.6),t)
            add=(3.27 if v=='B' else 2.24)+folds
            outer=chestpoint(v,a,z,add)
            inner=oval(z,10.2+folds,10.37+folds,-.65,0,.96,a)
            wrap_in=clamp((z-153.82)/1.98)
            return outer.lerp(inner,wrap_in**1.19)
        d.part('c',tag,'Folded neck wrap',v,cowl,n=62,m=27,cycle=True,thick=.18,zone='cloth')
        g=d.piece('c',tag,'Neckband binding','cloth')
        g.stripe(v,cowl,.01,.185,cycle=True,n=60)
        g.send()
    if v=='B':
        # Sloping folded baldrick. The high end collects by the compact left shoulder.
        def sash(u,t):
            a=lerp(-1.42,1.32,t)+.23*(u-.5)
            z=lerp(116.5,151.46,t)-7.74*(u-.5)
            offset=2.45+.73*bell((z-129)/6)+.61*sin(u*14+t*5)+.27*sin(24*u-4*t)+.24*cos(9*t)+1.51*bell((z-145)/4)
            return chestpoint(v,a,z,offset)
        d.part('c','spine_04','Ferryman’s baldrick','B',sash,n=20,m=56,thick=.23,zone='cloth')
        g=d.piece('c','spine_04','Woven border','cloth')
        for u in (.041,.939):
            g.ridge('B',sash,[(u,.02),(u,.99)],.23,n=52)
            for i in range(34):g.ridge('thread',sash,[(u,.014+.028*i),(u,.031+.028*i)],.072,n=3)
        g.send()
        disk(d,'spine_04',sash(.43,.797)+V((.2,-.48,.1)),(.54,-1,.3),3.46,'t','Ferry token')
    if v=='C':
        # A stole folded across the left shoulder. It clears the open front of the collar.
        section=[(0,-11.53,129.4),(.12,-11.21,138),(.22,-10.4,144.3),(.294,-9.37,148.75),
                 (.345,-7.46,151.37),(.405,-4.7,153.2),(.52,1.51,153.87),(.616,7.1,153.4),
                 (.687,11.47,151.65),(.74,13.69,148.27),(.8,14.9,144),(.92,15.16,136.45),(1,15.68,131.2)]
        damage=[d.seed.uniform(-.74,.78) for j in range(65)]
        def cloth(u,t):
            y,z=interp(section,t)
            curve=sin(pi*t)
            ripple=.43*sin(18*u+.81*sin(11*t))+.285*cos(34*u-4*t)+.11*sin(52*u+3*t)
            x=lerp(16.32,28.28,u)+.86*cos(t*3*pi)*(1-curve)+1.43*(1-curve)
            z+=ripple*curve-1.24*u**3*curve
            y+=(-ripple+1.22*(u-.55))*cos(pi*t)
            tear=damage[round(clamp(u)*64)]+2.86*bell((u-.25)/.033)+4.49*bell((u-.701)/.025)
            z+=(1-t)**5*(5.2*u+tear)+t**6*(3.17*(1-u)+tear)
            return V((x,y,z))
        d.part('c','cap_l','Archive stole · short','C',cloth,n=64,m=53,thick=.22,zone='cloth')
        g=d.piece('c','cap_l','Mantle loose ends','cloth')
        for u in (.04,.966):
            g.ridge('C',cloth,[(u,0),(u,1)],.119,n=58)
            for i in range(39):
                if i in (2,6,33,35):continue
                g.ridge('thread',cloth,[(u,.043+i*.0236),(u,.059+i*.0236)],.069,n=3)
        for t in (0,1):
            for i in range(42):
                a=d.seed.uniform(.03,.96)
                p=cloth(a,t)
                g.wire('C',[p,p-Z*.47,p+V((d.seed.uniform(-.55,.55),-.28,-d.seed.uniform(.69,2.71)))],.083,4)
        g.send()
        disk(d,'cap_l',cloth(.53,.229)-Y*.27,(.05,-1,.3),2.43,'c','Stole pin')
        # A broken chain of office hangs from two concealed studs.
        g=d.piece('t','spine_04','Chain of office','clasp')
        path=[chestpoint(v,lerp(-.94,.96,t),146.49-9.23*sin(pi*t),2.33) for t in polyline(0,1,25)]
        for i,p in enumerate(path):
            a=unit(path[min(i+1,25)]-path[max(0,i-1)])
            b=unit(a.cross(Y)+Y*(.88 if i%2 else -.96))
            g.link('gold' if i%4 else 'darkgold',p,a,b,1.12,.7,.172,11)
        g.send()
        disk(d,'spine_04',path[13]-Z*2.5,-Y,2.18,'t','Seal weight')

def belt_tack(o,tag):
    # The upper edge stays under the girdle in these stills. Only the top of
    # the cloth blends to the pelvis. This is an art-directed fit, no cloth solve.
    o.shape_key_add(name='Bind')
    from harness import fit
    knee,F,length=fit(1 if tag[-1]=='l' else -1,'thigh','calf')
    for pose in rigref.tests:
        if pose.frame==9:continue
        dst=o.shape_key_add(name=rigref.POSES[pose.frame-1],from_mix=False)
        delta=pose.moves[tag].inverted()@pose.moves['pelvis']
        for p,q in zip(o.data.vertices,dst.data):
            k=clamp((p.co.z-.826)/.165)
            if k>0:q.co=p.co.lerp(delta@p.co,k*k*(3-2*k))
            # Constant nominal clearance over the upper plate. Ease off above
            # its sliding top so the braid can turn back into the belt.
            if p.co.z>1.017:continue
            loc=F.transposed()@(q.co*100-knee)
            falloff=clamp((41-loc.z)/3.85)*clamp((loc.z-7.2)/5.9)*clamp((1.017-p.co.z)/.046)
            if falloff>0:
                rx=(loc.x-.12)/11.72
                ry=(loc.y+1.02)/13.32
                rho=max(.02,math.hypot(rx,ry))
                if rho<1:
                    boost=falloff*(1/rho-1)
                    loc.x+=11.72*rx*boost
                    loc.y+=13.32*ry*boost
                    q.co=(knee+F@loc)*.01
        for n in range(1,len(rigref.POSES)+1):
            dst.value=1.0 if n==pose.frame else 0.
            dst.keyframe_insert('value',frame=n)
    o.data.shape_keys.animation_data.action.name='Tack  /  '+o.name

def pennants(d):
    """Cloth attached on one thigh only. Split the hems to avoid bridging a stride."""
    v=d.id
    from harness import fit
    parts={'A':[(1,-.29,.77,40),(-1,-.31,.73,30)],
           'B':[(-1,.35,.84,35),(1,1.50,.61,27)],
           'C':[(1,-.19,1.21,37)]}[v]
    for s,a,w,L in parts:
        tag='thigh_'+pair(s)
        knee,F,h=fit(s,'thigh','calf')
        noise=[d.seed.uniform(-1.4,1.4) for j in range(51)]
        def ribbon(u,t):
            # t=0 lower hem. Follow the volume of the outer thigh rather than the root pelvis.
            rip=3.88*bell((u-.22)/.026)+6.32*bell((u-.74)/.018)+2.86*bell((u-.63)/.044)
            z=104.22-(L-3.11*u+2.18*sin(u*7.12))*(1-t)+(1-t)**5*(rip+noise[int(clamp(u)*50)])
            expand=.63*cos(13*u+1.8*t)+.51*sin(24*u-3*t)+.24*cos(35*u+2.58*t)
            air=1.42*(1-t)**2+expand*(1-.37*t)
            theta=a+w*(u-.5)*(1+.32*(1-t))+.079*sin(4*t)
            x=sin(theta)*(11.87+air)
            y=-1.18-cos(theta)*(13.05+air)
            if a<0:
                x-=.67
                y-=1.66*max(0,-sin(theta))**2
            p=knee+F@V((x,y,z-50.27))
            if z>82.1:
                wgt=clamp((z-82.1)/10.2)
                angle=({'A':.302,'C':.45}.get(v,.841) if a<1 else a+.05)+w*.57*(u-.5)
                lift=1.43*sin(s*angle+.3)
                height=z+lift*clamp((z-93)/7)
                W,D,cy,cx=interp(HIP,height)
                fold=clamp((z-101)/2.96)
                pad=2.41+.48*expand-2.28*fold+.86*bell((z-90.)/4.3)
                target=oval(height,W+pad,D+pad+.34,cy-.29,cx,.83,s*angle)
                p=p.lerp(target,wgt*wgt*(3-2*wgt))
            return p
        panel=d.part('c',tag,'Torn favour '+pair(s),v,ribbon,n=50,m=32,flip=s<0,thick=.13,zone='cloth')
        belt_tack(panel,tag)
        g=d.piece('c',tag,'Faded braid and fray '+pair(s),'cloth')
        for u in (.038,.952):
            g.ridge(v,ribbon,[(u,0),(u,.99)],.147,n=48)
            for j in range(9):
                t=.126+j*.087
                if j!=4:g.ridge('thread',ribbon,[(u,t),(u,t+.056)],.068,n=3)
        for j in range(46):
            t=d.seed.uniform(0,1)
            p=ribbon(t,0)
            disp=V((d.seed.uniform(-.43,.43),-.11,d.seed.uniform(-2.82,-.4)))
            g.wire(v,[p,p+disp*.52-X*.16,p+disp],d.seed.uniform(.038,.106),4)
        belt_tack(g.send(),tag)
