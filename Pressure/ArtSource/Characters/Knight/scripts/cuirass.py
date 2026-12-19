"""Torso, waist, pendant construction, shoulder load and overlapping plates."""
from forms import *

CHEST=[(105,15.4,11.89,-3.32,0),(110,15.22,11.53,-3.7,0),(114,15.19,11.65,-3.83,0),
       (119,15.73,12.42,-3.47,0),(124,17.1,13.92,-2.78,0),(129,18.83,15.33,-1.98,0),
       (134,19.4,16.13,-1.04,0),(138,19.16,15.94,-.71,0),(143,18.2,14.9,-.31,0),
       (148,17.35,12.33,.48,0),(151,15.74,10.53,.9,0),(154,11.43,9.34,.77,0),(157,8.2,8.47,.04,0)]
HIP=[(80,16.1,10.8,-1.75,0),(84,18.35,12.0,-1.71,0),(92,18.42,13.77,-1.3,0),
     (98,18.12,13.4,-1.47,0),(103,17,12.66,-2.51,0),(108,15.83,12.16,-3.42,0),(112,15.25,11.45,-3.52,0)]
def chestpoint(v,angle,z,add=0):
    w,d,y,x=interp(CHEST,z)
    front=max(0,cos(angle))
    W=bell((z-135)/12)
    if v=='A':
        pw=.99
        d+=front**6*(1.65+.58*bell(angle/.126))*W+.85*front**8
        y-=.43*W
        w-=.34*bell((z-116)/7)
        # Five long forged flutes in the medial field.
        flute=(abs(angle)-.28-.27*clamp((z-120)/28))
        d+=.55*bell(flute/.056)*front
    elif v=='B':
        pw=.92
        w+=.63*W
        d+=1.2*bell((z-132)/10)*front
        y-=.61*front
    else:
        pw=.79
        w-=.09
        d+=front**2*(.62+.94*bell(angle/.28))
    p=oval(z,w+add,d+add,y,x,pw,angle)
    # A shallow impact dish distorts the silhouette of the highlight.
    if v=='A':p.y+=.51*bell((angle+.68)/.21)*bell((z-135.9)/2.32)
    if v=='B':p.y+=.51*bell((angle-.83)/.13)*bell((z-129.91)/1.61)
    if v=='C':p.y+=.41*bell((angle-.87)/.17)*bell((z-139.1)/1.77)
    return p

def foundation(d):
    v=d.id
    g=d.piece('u','spine_04','Padded doublet','soft')
    f=barrel([(108,13.7,10.3,-3.6,0),(115,13.95,11,-3.66,0),(123,15.62,12.9,-2.48,0),(132,17.9,14.9,-1.6,0),(141,17.1,13.96,0,0),(147,17.5,10.7,.91,0),(152,15.4,8.6,.89,0),(156,7.1,7.33,.2,0)])
    g.shape('padding',f,n=34,m=16)
    g.send()
    g=d.piece('u','neck_01','Aventail ground','soft')
    c=barrel([(148,10,9.6,.6,0),(151,9.9,9.36,.81,0),(155,8.9,9.31,.22,0),(160,8.4,8.65,-.9,0),(166,8.19,9.64,-1.23,0)])
    g.shape('deep',c,n=32,m=10)
    g.send()
    g=d.piece('u','neck_01','Mail · collar','mail')
    mail(g,lambda u,t:c(u,.25+t*.48),57,10,.51)
    g.send()
    hip=d.piece('u','pelvis','Short padded skirts','soft')
    hp=barrel([(78,3.92,4.88,-1,0),(80,9.41,7.6,-1,0),(85,16.26,10.7,-1.4,0),(95,17.15,12.75,-1.52,0),(104,15.67,11.69,-2.33,0),(111,14.9,10.94,-3.26,0)])
    hip.shape('padding',hp,n=28,m=10)
    hip.send()
    # The yoke rides the belt. Each skirt section turns about its own leg axis.
    # A pelvis-centred tube on each thigh swings out in space on hard lunges.
    def yoke(u,t):
        a=tau*(u-.5)
        z=lerp(85.54+2.3*cos(a),97.37,t)
        w,b,y,x=interp(HIP,z)
        return oval(z,w+.05,b-.06,y,0,.84,a)
    d.part('u','pelvis','Mail yoke','deep',yoke,cycle=True,n=52,m=4,thick=.18,zone='soft')
    g=d.piece('u','pelvis','Mail · seat','mail')
    mail(g,yoke,94,11,.545)
    g.send()
    # A separate, tapered mail gusset laps onto both upper chausses.
    for sign in (1,-1):
        def gusset(u,t):
            a=(u-.5)*(.59+.68*t)
            z=79.58+3.22*abs(2*u-1)**1.57+t*(11.7-3.17*abs(2*u-1)**1.57)
            x=17.3*sin(a)
            y=-(9.47+4.35*t+.73*sin(t*pi))*cos(a)-1.57
            return V((x,y if sign==1 else -y-3.3,z))
        name='front' if sign==1 else 'seat'
        d.part('u','pelvis','Mail gore · '+name,'deep',gusset,n=23,m=8,thick=.18,flip=sign<0,zone='soft')
        g=d.piece('u','pelvis','Links · '+name,'mail')
        mail(g,gusset,17,12,.529,sign)
        g.send()
    from harness import fit
    for s in (-1,1):
        l=pair(s)
        knee,frame,h=fit(s,'thigh','calf')
        def skirt(u,t):
            a=lerp(-pi,pi,u)
            z=lerp(26.1-2.17*cos(a*2.1)+.86*sin(8*a+s)+1.99*sin(a),41.27,t)-.91*(s<0)
            return knee+frame@oval(z,9.09+.27*(1-t),10.33-.34*t,-.79,.0,.92,a)
        d.part('u','thigh_'+l,'Mail backing '+l,'deep',skirt,n=51,m=8,flip=s<0,cycle=True,thick=.22,zone='soft')
        g=d.piece('u','thigh_'+l,'Mail · skirt '+l,'mail')
        mail(g,skirt,56,17,.551,s)
        g.send()

def breast(d):
    v=d.id
    tag='spine_04'
    def shell(u,t):
        a=(u-.5)*tau
        low={'A':114.5-3.25*max(0,cos(a))**6,'B':117.9-1.6*cos(a),'C':113.81+cos(a*2.2)}[v]
        top=150.6+2.9*abs(sin(a))**1.4-(1.56 if v=='B' else 0)*max(0,cos(a))
        z=lerp(low,top,t)
        return chestpoint(v,a,z)
    d.part('t',tag,'Breast and back · main block','plate' if v!='C' else 'blue',shell,n=80,m=26,cycle=True,thick=.39,bevel=.13,zone='chest')
    g=d.piece('t',tag,'Cuirass edge and side pins','chest')
    border(g,shell,1,'darkgold',.23,18,cycle=True,n=80)
    border(g,shell,0,'silver',.18,cycle=True,n=80)
    for s in (-1,1):
        u=.5+s*.25
        g.ridge('deep',shell,[(u,0),(u,.94)],.17)
        for i in (.16,.31,.76):
            p=shell(u,i)
            g.buck(p,X.cross(Z),Z,3.9,2.48,th=.18)
        for i in [.08,.21,.34,.48,.64,.79]:
            g.pin('darkgold',shell(u-s*.012,i),X*s,.32)
    g.send()
    def cp(a,z,d=.0):return chestpoint(v,a,z,d)
    # Front-stamped designs have different major breaks and profiles.
    if v=='A':
        g=d.piece('t',tag,'Bell ribs · hand-stopped flutes','chest')
        for s in (1,-1):
            for i in range(3):
                top=146-i*3.2
                a=.075+i*.086
                path=[cp(s*lerp(a,.43+i*.32,t**1.55),lerp(116.5+i*2,top,t),.13) for t in polyline(0,1,36)]
                g.wire('blue',path,lambda t:.062+.52*sin(pi*t)**.69,8)
                g.wire('gold' if i==0 else 'silver',[p-Y*.35 for p in path[4:-3]],lambda t:.08+.091*sin(pi*t),6)
            p=[cp(s*q,145-6.6*(1-q/1.21)**2,.25) for q in polyline(.006,1.21,26)]
            g.wire('darkgold',p,.3)
            g.wire('gold',[a-Z*.42 for a in p],.13)
        g.wire('silver',[cp(0,z,.065) for z in range(112,141)],.159)
        scars(g,shell,.38,.53,.063,.21,3)
        mend(g,shell,.643,.44,-.044,.19)
        g.send()
    if v=='B':
        g=d.piece('t',tag,'Plackart rolls','chest')
        for j in range(3):
            def brace(u,t):
                a=lerp(-1.67,1.67,u)
                z=116.21+j*5.06+t*6.95+4.28*cos(a)-2.26*(1-j/3)*sin(a)
                return cp(a,z,1.03-.55*t)
            d.part('t',tag,'Horizontal plackart · %d'%(j+1),'blue' if j==0 else 'plate',brace,n=44,m=6,thick=.32,bevel=.11,zone='chest')
            border(g,brace,0,'silver',.19,n=44)
            for u in [.12,.17,.79,.86]:
                g.pin('darkgold',brace(u,.36),normal(brace,u,.36),.36)
            if j==1:scars(g,brace,.67,.48,-.138,.48,3)
        g.send()
    if v=='C':
        def plaque(u,t):
            a=(u-.5)*(1.24+.91*t)
            z=116.6+34*t+4.38*abs(2*u-1)*(1-t)
            return cp(a,z,.72+.71*bell(a/.145))
        d.part('t',tag,'Central folding door','plate',plaque,n=40,m=16,thick=.43,bevel=.12,zone='chest')
        g=d.piece('t',tag,'Missing seal · recess and straps','chest')
        for u in [0,.018,.44,.56,.982,1]:
            g.ridge('gold' if u in [0,1] else 'blue',plaque,[(u,0),(u,1)],.23 if u in (0,1) else .15)
        for u in [.171,.84]:
            for t in (.1,.28,.46,.64,.82):g.pin('darkgold',plaque(u,t),-Y,.3)
        g.ridge('deep',plaque,[(.5,0),(.5,.95)],.26)
        g.ridge('gold',plaque,[(.44,0),(.44,.79)],.12)
        border(g,plaque,0,'silver',.23,n=44)
        for t in (.23,.51):
            a,b=plaque(.42,t),plaque(.57,t)
            g.wire('darkgold',[a,(a+b)*.5-Y*.64,b],.48,8)
            for p in [a,b]:g.pin('gold',p-Y*.38,-Y,.348)
        mend(g,plaque,.75,.32,.085,.26,4)
        scars(g,plaque,.222,.42,.18,.22,2)
        g.send()
    # Backplate ribs and functional shoulder leathers.
    g=d.piece('t',tag,'Scapular ribs and back straps','backplate')
    for s in (-1,1):
        for i in range(2):
            g.wire('blue' if not i else 'darkgold',[cp(s*(pi-(.12+i*.26+t*t*.7)),118+29*t,.12) for t in polyline(0,1,28)],lambda t:.12+(.32 if i==0 else .16)*sin(pi*t))
        def belt(u,t):
            z=118.1+t*32.5
            a=(pi-(.34+.55*t+(u-.5)*.206))*s
            return cp(a,z,.49)
        d.part('t',tag,'Back brace '+pair(s),'leather',belt,n=5,m=14,flip=s>0,thick=.32,bevel=.07,zone='backplate')
        p=belt(.5,.48)
        g.buck(p+Y*.15,Z,X*-.85+Y*.4*s,4.67,3.55,'darkgold',.22)
        for t in (.16,.79,.87):
            g.pin('gold',belt(.5,t),Y,.29)
        for u in [.1,.9]:g.ridge('welt',belt,[(u,0),(u,1)],.075,n=26)
    g.send()
    # Flexible waist lames. The back stops short of the scabbard.
    g=d.piece('w','spine_02','Waist articulations','fauld')
    for j in range(3):
        def hoops(u,t):
            a=lerp(-pi,pi,u)
            z=106.94+j*3.44+4.57*t-1.64*cos(a)**3
            w,b,y,x=interp(CHEST,z)
            return oval(z,w+.98-.4*t,b+.93-.32*t,y-.13,x,.93,a)
        d.part('w','spine_02','Waist lame · %d'%j,'blue',hoops,n=42,m=3,cycle=True,thick=.28,bevel=.07,zone='fauld')
        border(g,hoops,0,'silver' if j!=2 else 'darkgold',.136,12,True,n=42)
    g.send()
    belt_and_skirt(d)

def belt_and_skirt(d):
    v=d.id
    g=d.piece('w','pelvis','Hip rolls','fauld')
    for j in [0,1]:
        def fauld(u,t):
            a=lerp(-pi,pi,u)
            z=94+4.12*j+t*5.66+1.31*cos(2*a)+1.27*sin(a)
            w,b,y,x=interp(HIP,z)
            dback=1.28*(max(0,-cos(a))**2)
            return oval(z,w+1.09-.43*t,b+1.16-.42*t-dback,y-.14,0,.88,a)
        d.part('w','pelvis','Hip band · %d'%j,'plate',fauld,n=48,m=4,cycle=True,thick=.32,bevel=.08,zone='fauld')
        border(g,fauld,0,'darkgold',.173,13,True)
    g.send()
    def band(u,t):
        a=(u-.5)*tau
        z=102.2+5.8*t+1.43*sin(a+.3)
        w,b,y,x=interp(HIP,z)
        return oval(z,w+1.81,b+2.01,y-.29,x,.83,a)
    g=d.piece('w','pelvis','Girdle · latten fittings','belt')
    d.part('w','pelvis','Girdle','leather',band,n=62,m=5,cycle=True,thick=.55,bevel=.12,zone='belt')
    for t in (.08,.92):g.stripe('welt',band,t,.086,cycle=True,n=64)
    u={'A':.5,'B':.548,'C':.468}[v]
    p=band(u,.48)
    n=normal(band,u,.48)
    g.buck(p+n*.28,unit(band(u+.003,.48)-p),Z,7.29,5.24,th=.35)
    for i in range(28):
        k=(i+.33)/28
        if abs(k-u)<.034:continue
        g.pin('gold',band(k,.5),normal(band,k,.5),.32)
    def tail(j,t):
        a=u-.173+.16*j
        y=.5+.33*(2*t-1)*(.5+.5*clamp(j*13))
        return band(a,y)+normal(band,a,y)*(.41+.18*sin(j*pi))
    d.part('w','pelvis','Creased belt end','hide',tail,n=28,m=4,thick=.3,bevel=.06,zone='belt')
    g.ridge('gold',tail,[(0,0),(0,1)],.2,n=4)
    for k in (.12,.26,.43,.6,.77):
        g.ring('darkgold',tail(k,.5),normal(tail,k,.5),.27,.084,12)
    for k in (.32,.84):
        g.ridge('leather',tail,[(k,-.29),(k,1.29)],.52,n=7)
        g.pin('gold',tail(k,.49)+normal(tail,k,.49)*.5,normal(tail,k,.49),.22)
    # The end bends at the keeper and splits through one punched hole.
    for path in [[(.118,.52),(.145,.61),(.117,.7),(.102,.97)],
                 [(.153,.81),(.129,.773),(.116,.714)],
                 [(.43,.53),(.395,.42),(.421,.31),(.407,.09)],
                 [(.42,.32),(.446,.31),(.456,.23)]]:
        g.ridge('hole',tail,path,.059,n=12)
        g.ridge('welt',tail,[(x-.007,y) for x,y in path],.036,n=12)
    for i in range(25):
        if i in [3,6,7,11,20]:continue
        for t in (.101,.898):
            g.ridge('welt',tail,[(.023+.038*i,t),(.043+.038*i,t)],.066,n=3)
    for i in range(2):
        u=.72+.15*i
        p=band(u,.48)
        g.ring('darkgold',p-Z*3.68,normal(band,u,.48),2.11,.28)
    g.send()
