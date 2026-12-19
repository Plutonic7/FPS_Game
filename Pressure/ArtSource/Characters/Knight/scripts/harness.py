"""The common articulated kit fitted in measured Manny coordinates."""
from forms import *
from hands import hand

def fit(s,a,b):
    top=rigref.H[a+'_'+pair(s)]
    bottom=rigref.H[b+'_'+pair(s)]
    return bottom,axis_z(top-bottom)@Matrix.Diagonal((s,1,1)),(top-bottom).length
def tube(g,mat,base,fm,rows,s,power=.94,n=24,warp=None):
    fn=barrel(rows,power=power,base=base,frame=fm,warp=warp)
    g.shape(mat,fn,n=n,cuts=[(x[0]-rows[0][0])/(rows[-1][0]-rows[0][0]) for x in rows],flip=s<0)
    return fn
def strap(g,base,fm,s,z,shape,width,kind='leather',buckle=False,tilt=0,depth=.28):
    w,d,y,x=shape
    def belt(u,t):
        a=u*tau
        k,p=[(width*.43,-depth),(width*.5,0),(width*.38,depth),(-width*.38,depth),(-width*.5,0),(-width*.43,-depth)][t]
        return base+fm@oval(z+k+tilt*sin(a),w+p,d+p,y,x,.96,a)
    g.surface(kind,[[belt(i/36,j) for i in range(36)] for j in reversed(range(6))],flip=s<0)
    g.wire('welt',[belt(i/44,2) for i in range(44)],.063,5,True)
    if buckle:
        center=base+fm@V((w+depth+x,y,z+tilt))
        g.buck(center,fm@Y,fm@Z,width*1.28,width*.94,th=.135)
        for i in (1,2,3):
            a=pi/2+.2*i
            g.pin('darkgold',base+fm@oval(z+tilt*sin(a),w+depth,d+depth,y,x,.96,a),fm@X,.16)
def cap_oval(g,mat,p,frame,dim):
    g.oval(mat,p,dim,frame,20,10)

def legs(d,s):
    v=d.id
    l=pair(s)
    T='thigh_'+l
    C='calf_'+l
    P='knee_'+l
    knee,F,h=fit(s,'thigh','calf')
    ankle,G,k=fit(s,'calf','foot')
    inner=s<0
    g=d.piece('u',T,'Stuffed chausses '+l,'soft')
    tube(g,'padding',knee,F,[(-.8,5.1,5,-1.1,0),(3,5.8,6.2,-1.3,0),(13,6.8,7.9,-1.5,.25),(28,8.6,9.7,-.78,0),(35,8.65,9.3,-.76,0),(42,7.9,8.9,-.48,0),(46,6.4,7.4,-.32,0)],s)
    g.oval('padding',knee+F@V((0,-.5,0)),(5.65,6.6,6.7),F)
    g.send()
    g=d.piece('u',C,'Hose and boot shaft '+l,'soft')
    tube(g,'hide',ankle,G,[(-3,3.8,4.5,-.4,0),(6,3.55,4.8,.38,.1),(13,4.1,5.1,2,.3),(23,5.5,6.7,3,.4),(29,6.14,7.28,2.5,.47),(36,5.5,6.79,1.6,.42),(42,5.4,5.5,-.4,0)],s)
    g.send()
    # Cuisse, shallow at the inside bend, with the leather hinge behind it.
    thigh=[(4.4,6.95,7.72,-1.4,.07),(9,7.42,8.17,-1.63,.28),(18,8.21,8.94,-1.59,.22),(26,8.97,9.64,-1.12,.15),(33,9.34,10.38,-.65,.05)]
    def thigh_form(u,t,a,z,w,b,y,x):
        z+=t*t*(2.9*sin(a)-3.1*cos(a)-.96)+(1-t)**3*(3.1-3.23*cos(a)+2.28*max(0,sin(a))**2)
        b+=.64*bell(a/.17) + .2*cos(a*8)*sin(pi*t) if v=='A' else .34*bell(a/.24)
        return z,w,b,y,x
    fn=barrel(thigh,(-1.62,1.69),.91,knee,F,thigh_form)
    d.part('b',T,'Cuisse '+l,'plate' if v!='B' else 'blue',fn,n=32,m=10,flip=inner,thick=.26,bevel=.08,zone='thigh')
    g=d.piece('b',T,'Cuisse leather and rolls '+l,'thigh')
    for u in (.004,.996):
        g.ridge('darkgold',fn,[(u,.02),(u,.98)],.16)
    border(g,fn,0,'silver',.14,6,sgn=s,n=35)
    g.ridge('silver' if v=='A' else 'deep',fn,[(.49,.1),(.49,.96)],lambda t:.083+.14*sin(pi*t))
    g.send()
    g=d.piece('b',T,'Cuisse buckles '+l,'thigh_strap')
    strap(g,knee,F,s,16.16,(8.14,9.12,-1.58,.27),1.98,buckle=True,tilt=-.98)
    strap(g,knee,F,s,25.2,(8.94,9.83,-1.3,.12),2.4,tilt=1)
    g.send()
    # Tassets ride the thigh, not the waist. Cut short at the groin.
    count={'A':3,'B':4,'C':2}[v]
    track='tiles_'+l
    g=d.piece('w',track,'Tasset hinges '+l,'tasset')
    for j in range(count):
        q=j/(count-1)
        z0=17.6+q*12.6+{'A':0,'B':-.53,'C':.67}[v]
        height=12.6/(count-1)+2.71
        def tasset(u,t):
            a=lerp(-.67+.13*q,2.23,u)
            w=9.74+.47*q+.37*(1-t)
            dep=10.96+.36*q+.58*(1-t)
            point=(1-abs(u-.51)*2)
            hem={'A':-3.55*point,'B':-1.65*sin(pi*u),'C':-.8-2.7*min(1,4*u,4*(1-u))}[v]
            z=z0+t*height+hem*(1-q*.53)*(1-.76*t)+1.4*u+(.8*q-1)*sin(pi*u)
            z+=2.41*(1-u)**4*(1-q)
            if j==count-1:z-=max(0,z-(37.25-3.18*max(0,cos(a))**2))*.879+2.33*u**7
            off=(.38*bell((u-.47)/.06)+.32*bell((u-.62)/.05)) if v=='A' else 0
            return knee+F@oval(z,w+off,dep+off,-1.02,.12,.9,a)
        d.part('w',track,'Tasset %s · %d'%(l,j+1),'blue' if (j%2 and v=='B') else 'plate',tasset,n=26,m=6,flip=inner,thick=.29,bevel=.085,zone='tasset')
        border(g,tasset,0,'gold' if j==0 and v!='B' else 'silver',.16,sgn=s,n=28,twice=j==0)
        for a in [.055,.87,.956]:
            g.pin('gold',tasset(a,.30),normal(tasset,a,.30)*s,.29)
        if j==0 and s==1:scars(g,tasset,.38,.39,.17,.45,3)
        if j==count-1:
            for t in [.18,.79]:
                g.ridge('leather',tasset,[(t,.21),(t,1)],.73,7)
                g.pin('gold',tasset(t,.36)+normal(tasset,t,.36)*s*.67,normal(tasset,t,.36)*s,.37)
        if j==0:
            if v=='A':
                for k in [0,.05]:
                    g.ridge('darkgold' if not k else 'silver',tasset,[(.23,.92),(.405+k,.57),(.5,.14+k)],.131)
                    g.ridge('darkgold' if not k else 'silver',tasset,[(.76,.92),(.605-k,.57),(.5,.14+k)],.131)
                for u in (.388,.612):
                    g.pin('gold',tasset(u,.57),normal(tasset,u,.57)*s,.37)
            elif v=='B':
                g.stripe('darkgold',tasset,.19,.145,n=30)
                for u in (.22,.32,.43,.54,.65):
                    g.pin('gold',tasset(u,.34),normal(tasset,u,.34)*s,.22)
            else:
                g.ridge('darkgold',tasset,[(.42,.07),(.42,.88)],.19)
                g.ridge('darkgold',tasset,[(.58,.07),(.58,.88)],.19)
                for k in (.23,.57,.88):
                    g.ridge('silver',tasset,[(.4,k),(.6,k)],.114)
                    for u in (.42,.58):g.pin('gold',tasset(u,k),normal(tasset,u,k)*s,.275)
                if s<0:mend(g,tasset,.267,.28,.083,.39)
    g.send()
    # Shins. The front arris tightens under the knee and flares again at the ankle.
    shin=[(1,4.59,5.73,0,.14),(4.6,4.08,5.35,.09,.1),(10,4.2,5.47,1.03,.35),(16,5.13,6.22,1.93,.4),(22,6.1,7.24,2.46,.37),(28,6.66,7.98,2.46,.51),(34.7,6.51,7.61,1.32,.3),(38.5,6.32,7.58,.57,.12)]
    def plane(u,t,a,z,w,b,y,x):
        z+=((cos(a)-.38)*1.8-.3-3.09*max(0,-cos(a))**2)*t**4+(1-t)**4*(1.1*cos(a)-1.4*abs(sin(a)))
        b+=1.15*bell(a/.22)
        if v=='A':b+=.37*bell((abs(a)-.47)/.13)*sin(t*pi)
        return z,w,b,y,x
    f=barrel(shin,(-pi,pi),.90,ankle,G,plane)
    d.part('b',C,'Hinged greave '+l,'blue' if v=='C' else 'plate',f,cycle=True,flip=inner,n=40,m=20,thick=.27,bevel=.11,zone='shin')
    g=d.piece('b',C,'Greave rear closures '+l,'shin')
    for t in [0,1]:border(g,f,t,'silver',.14,cycle=True,n=40)
    g.ridge('silver',f,[(.5,.015),(.5,.99)],lambda t:.075+.095*sin(t*pi))
    for u in (.24,.82):
        g.ridge('deep',f,[(u,.01),(u,.985)],.13)
        for t in (.16,.8):
            g.ridge('darkgold',f,[(u,t-.04),(u,t+.04)],.28,6)
    strap_g=d.piece('b',C,'Greave buckles '+l,'shin_strap')
    for z in (6.8,26.64):
        w,b,y,x=station(shin,z)
        strap(strap_g,ankle,G,s,z,(w+.06,b+.06,y,x),1.66,'leather',True,tilt=.5)
    strap_g.send()
    if s==-1:scars(g,f,.55,.53,.08,.18,3)
    if s==1 and v=='B':mend(g,f,.59,.69,-.05,.12)
    g.send()
    # Poleyn and fan. The bowl turns halfway between the thigh and the shin.
    Fk=axis_z(unit(F@Z+G@Z))@Matrix.Diagonal((s,1,1))
    g=d.piece('b',P,'Knee hinge · stuffed voider '+l,'knee')
    g.oval('padding',knee+Fk@V((.04,-.58,.18)),(6.15,7.4,7.57),Fk,28,18)
    g.oval('deep',knee+Fk@V((.04,-1.77,.21)),(6.49,6.88,7.41),Fk,28,18)
    for direction in (-1,1):
        # Convex overlap turns back toward the joint on both sides. The
        # smaller radius at the ends keeps the edge on the articulation.
        def runout(u,t):
            a=lerp(-1.57,1.84,u)
            u0=(1-t) if direction<0 else t
            b=lerp(.49,1.524,u0)
            z=direction*8.16*sin(b)
            return knee+Fk@oval(z,7.04*cos(b)**.73,7.98*cos(b)**.83,-1.15,.09,.92,a)
        d.part('b',P,'Knee return %s %d'%(l,direction),'blue',runout,n=21,m=7,flip=inner,thick=.27,bevel=.072,zone='knee')
        border(g,runout,.78 if direction>0 else .22,'darkgold',.14,n=22)
    g.send()
    def knee_bowl(u,t):
        a=lerp(-1.35,1.78,u)
        h=sin(pi*t)
        b=lerp(-.704,.783,t)+.29*(t-.5)*max(cos(a),0)**5
        z=8.18*sin(b)
        w=7.48*cos(b)**.68
        dep=(8.41+bell(a/.28)*.94*h)*cos(b)**.83
        return knee+Fk@oval(z,w,dep,-1.23,.12,.89,a)
    d.part('b',P,'Floating poleyn '+l,'plate',knee_bowl,n=26,m=10,flip=inner,thick=.35,bevel=.12,zone='knee')
    g=d.piece('b',P,'Fan and pivots '+l,'knee')
    border(g,knee_bowl,0,'silver',.18,sgn=s)
    border(g,knee_bowl,1,'gold' if v=='C' else 'silver',.17,sgn=s)
    g.ridge('darkgold',knee_bowl,[(0,.43),(.43,.51),(1,.4)],.12)
    def fan(u,t):
        h=sin(pi*u)**.86
        w=6.82+1.91*h+.39*u
        return knee+Fk@V((w,lerp(-6.23,7.04,u),(.52-t)*(2.5+(9.8 if v=='A' else 8.1)*h)+u*3.4-1.04))
    d.part('b',P,'Poleyn wing '+l,'blue',fan,n=16,m=3,flip=not inner,thick=.34,bevel=.09,zone='knee')
    for t in [0,1]:border(g,fan,t,'silver',.14,n=17)
    g.ridge('silver',fan,[(.24,.62),(.69,.61),(.96,.54)],.16)
    for u in [.36,.74]:
        p=fan(u,.5)
        g.pin('darkgold',p,Fk@X,.91,.22)
        g.pin('gold',p+Fk@X*.19,Fk@X,.44)
    g.send()
    boot(d,s)

def boot(d,s):
    l=pair(s)
    tag='foot_'+l
    a=rigref.H[tag]
    u=unit(V((rigref.H['ball_'+l].x-a.x,rigref.H['ball_'+l].y-a.y,0)))
    f=Matrix((u.cross(-Z)*s,-u,Z)).transposed()
    base=V((a.x,a.y,0))
    profile=[(-6.2,2.6,7.8),(-5,4,10.9),(-2,4.63,12),(1,4.61,12.9),(4,4.35,11.3),(8,4.91,8.3),(12,5.44,6.6),(16,5.26,5.3),(19.8,4.51,4.98),(22,3.63,4.6),(23.8,1.5,3.65)]
    def cross(u,t,role):
        a=t*tau
        w,h=interp(profile,u)
        bottom=.02+max(0,u-16)**2*.017
        if role=='sole':
            return base+f@V(((w+.31)*signed(cos(a),.43),-u,bottom+.83+signed(sin(a),.49)*.83))
        return base+f@V((w*signed(cos(a),.75),-u,bottom+1.16+(.5+.5*signed(sin(a),.72))*(h-1.7)))
    g=d.piece('f',tag,'Last and welt '+l,'foot')
    for role in ['sole','boot']:
        g.surface('hide' if role=='boot' else 'deep',[[cross(row[0],i/24,role) for i in range(24)] for row in profile],True,True,s<0)
    g.send(bevel=.075)
    g=d.piece('f',tag,'Sabaton returns '+l,'foot')
    for sign in [0,.5]:
        g.wire('welt',[cross(row[0],sign,'sole') for row in profile],.15)
    for j,(lo,hi) in enumerate([(-1.2,4.8),(3.16,8.35),(7.0,11.97),(10.7,15.25),(14.2,18.15),(17.03,23.83)]):
        def sh(u,t):
            a=lerp(-1.575,1.575,u)
            distance=lerp(lo,hi,t)+cos(a)**3*(.96 if j<5 else .14)
            w,h=interp(profile,distance)
            taper=1 if j<5 else 1-.43*t**8
            return base+f@V(((w+.38+(1-t)*.22)*signed(sin(a),.81)*taper,-distance,
                    1.54+(h-.93+.71*t)*signed(cos(a),.76)+.57*bell(a/.28)+max(0,distance-16)**2*.017))
        d.part('f',tag,'Sabaton %s · %d'%(l,j+1),'plate' if j!=5 else 'blue',sh,n=20,m=5,flip=s>0,thick=.23,bevel=.065,zone='foot')
        border(g,sh,1,'gold' if j==5 else 'silver',.119,n=22)
        for t in (.095,.905):g.pin('gold',sh(t,.59),f@(Z*.3+X*(t-.5)),.203)
        if j==5:
            scars(g,sh,.64,.34,.21,.38,2)
            def toe(u,t):
                q=f.transposed()@(sh(u,1)-base)
                q.y-=.41*sin(pi*t)
                q.z=lerp(1.25+.65*math.sin(pi*u),q.z,t)
                return base+f@q
            d.part('f',tag,'Turned toe cap '+l,'plate',toe,n=20,m=4,flip=s<0,thick=.23,bevel=.11,zone='foot')
            g.stripe('darkgold',toe,0,.148,n=22)
    def heel(u,t):
        angle=lerp(-2.26,2.26,u)
        return base+f@V((4.93*sin(angle),6.64*cos(angle)-.29,lerp(1.2,8.21,t)+.8*t*cos(angle)))
    d.part('f',tag,'Heel return '+l,'blue',heel,n=28,m=5,flip=s>0,thick=.24,bevel=.09,zone='foot')
    border(g,heel,1,'silver',.15,6,sgn=-s,n=28)
    g.send()

def arm(d,s):
    l=pair(s)
    v=d.id
    U,L='upperarm_'+l,'lowerarm_'+l
    E='elbow_'+l
    elbow,f,length=fit(s,'upperarm','lowerarm')
    wrist,g,lw=fit(s,'lowerarm','hand')
    z=d.piece('u',U,'Padded sleeve '+l,'soft')
    tube(z,'padding',elbow,f,[(-1,4.5,5,.41,-.46),(6,4.83,5.55,.51,-1.11),(12,5.2,6,.54,-.97),(20,6.02,7.25,.43,.21),(25,7.09,8.31,.21,.54),(30,6.45,7.6,.4,.58),(33,3.72,5.5,.13,.31)],s)
    z.oval('padding',elbow,(5.47,5.63,5.69),f)
    z.send()
    z=d.piece('a',U,'Rerebrace '+l,'upperarm')
    tube(z,'blue',elbow,f,[(6.43,5.51,5.99,.7,-1.1),(7.48,5.46,5.99,.71,-1.02),(11,5.81,6.68,.76,-.92),(15.4,6.41,7.15,.64,-.42),(17.9,6.82,7.54,.33,-.19)],s)
    strap(z,elbow,f,s,8.4,(5.76,6.41,.67,-1.07),1.68,buckle=True,tilt=1.12)
    strap(z,elbow,f,s,13.3,(6.3,7.02,.65,-.6),.94,'darkgold',tilt=.85,depth=.16)
    z.send(bevel=.08)
    fore=[(.31,3.15,3.69,0,.25),(4,3.57,3.93,.12,.34),(9,3.98,4.14,.23,.44),(15,4.86,4.86,.39,.12),(19,5.42,5.15,.58,-.31),(23.5,5.43,5.1,.6,-.47),(27.4,4.9,4.94,.47,-.52)]
    z=d.piece('u',L,'Underbracer '+l,'soft')
    base=tube(z,'hide',wrist,g,fore,s)
    if s>0:
        for h in (5.21,13.71,19.92):
            w,b,y,x=station(fore,h)
            strap(z,wrist,g,s,h,(w,b,y,x),1.42,'leather',False,tilt=.29,depth=.139)
        for u in (.107,.384):
            z.ridge('leather',base,[(u,.18),(u,.73)],.115,n=21)
            for i in range(10):
                z.ridge('thread',base,[(u-.009,.2+.052*i),(u+.009,.22+.052*i)],.05,n=3)
    z.send()
    # The full left dorsal plate lifts out for the wrist module.
    def foreform(u,t,a,z,w,b,y,x):
        # Scoop the inside of the elbow to leave space for the return stroke.
        z+=(1.75*sin(a)-4.63*max(cos(a),0)**2.03)*t**3-1.1*(1-t)**3*sin(a)
        w+=.53+.48*bell((a-1.57)/.32)
        b+=.55
        return z,w,b,y,x
    rows=[(3.52,*station(fore,3.52)),*fore[2:-2],(20.24,*station(fore,20.24))]
    fn=barrel(rows,(-.05,3.35),.86,wrist,g,foreform)
    d.part('a',L,'Lift-out wrist cover L' if s==1 else 'Vambrace R','plate',fn,n=30,m=11,flip=s<0,thick=.255,bevel=.09,zone='cover' if s==1 else 'bracer')
    z=d.piece('a',L,'Vambrace bindings '+l,'cover' if s==1 else 'bracer')
    for t in (0,1):border(z,fn,t,'silver',.145,5,sgn=s,n=32)
    for u in (.01,.48,.99):
        z.ridge('darkgold' if u!=.48 else 'silver',fn,[(u,.04),(u,.99)],.13)
    if s==-1:
        for a in (.29,.68):z.ridge('deep',fn,[(a,.9),(.48,.27)],.09)
        scars(z,fn,.37,.65,.26,.24,3)
    for h in (6.84,14.36):
        w,b,y,x=station(fore,h)
        strap(z,wrist,g,s,h,(w+.57,b+.45,y,x),1.62,'leather',True,tilt=-.96)
    z.send()
    z=d.piece('a',E,'Couter '+l,'elbow')
    cap_oval(z,'blue',elbow+f@V((.4,1.15,0)),f,(5.81,5.69,5.76))
    z.send()
    def shell(u,t):
        a=lerp(.10,3.46,u)
        b=sin(pi*t)
        return elbow+f@oval((t-.5)*(9.9+4.7*sin(pi*u)),4.96+1.94*b,4.92+1.87*b,1.05,.19,.83,a)
    d.part('a',E,'Couter wing '+l,'plate',shell,n=22,m=8,flip=s<0,thick=.32,bevel=.09,zone='elbow')
    z=d.piece('a',E,'Elbow pivot '+l,'elbow')
    for t in [0,1]:border(z,shell,t,'silver',.16,n=24)
    n=normal(shell,.45,.5)*s
    p=shell(.45,.5)
    z.pin('darkgold',p,n,1.76,.43)
    z.pin('gold',p+n*.41,n,.68,.25)
    z.send()
    hand(d,s)
