"""Slim articulated glove mock-ups use every original digit, including thumbs."""
from forms import *
def hand(d,s):
    from harness import tube
    l=pair(s)
    group='l' if s==1 else 'g'
    tag='hand_'+l
    H=rigref.H
    W=H[tag]
    fw=H['middle_01_'+l]-W
    D=unit(fw)
    across=H['pinky_01_'+l]-H['index_01_'+l]
    N=D.cross(across).normalized()*s
    A=N.cross(D)*s
    frame=Matrix((A,N,D)).transposed()
    g=d.piece(group,tag,'Glove and thumb gusset '+l,'glove')
    palm=[(-1.43,3.16,2.21,.11,.14),(.8,3.65,2.42,0,.1),(3.81,4.09,2.17,.08,-.08),(7.38,4.34,1.82,-.11,-.19),(9.74,3.89,1.29,-.21,-.18),(10.34,2.63,.6,-.29,-.1)]
    tube(g,'hide',W,frame,palm,s,n=22)
    g.oval('leather',W+D*4.24-A*2.11-N*.75,(1.82,1.34,3.49),frame,14,7)
    for k in (-1,0,1):
        g.wire('leather',[W+D*j-A*(j*.056+k*1.57)-N*(1.97-.059*j) for j in range(2,10)],.13,5)
    g.send()
    # Articulated bell cuff, open toward the heel of the palm.
    def cuff(u,t):
        a=lerp(-1.5,1.5,u)
        depth=lerp(-2.78-.9*cos(a),1.22+1.08*cos(a),t)
        return W+frame@V((sin(a)*(3.81-.17*t),cos(a)*(3.82-.81*t),depth))
    d.part(group,tag,'Gauntlet · hinged cuff '+l,'blue',cuff,n=22,m=4,flip=s>0,thick=.24,bevel=.075,zone='gauntlet')
    g=d.piece(group,tag,'Cuff and brass closure '+l,'gauntlet')
    for t in (0,1):border(g,cuff,t,'gold' if not t else 'silver',.125,4,n=22,sgn=-s)
    g.send()
    for j in range(3):
        def back(u,t):
            a=lerp(-1.18,1.18,u)
            v=j*2.46+1.22+t*3.22
            w,b,y,x=interp(palm,v)
            tip=cos(a)**3*(1.34 if d.id=='A' else .69)
            return W+frame@V((x+sin(a)*(w+.28),y+cos(a)*(b+.49+.20*t)+.17+bell(a/.21)*.28,v+tip-.45*u))
        d.part(group,tag,'Metacarpal lame %s %02d'%(l,j+1),'plate',back,n=18,m=4,flip=s>0,thick=.17,bevel=.05,zone='gauntlet')
        g=d.piece(group,tag,'Backhand roll %s %02d'%(l,j+1),'gauntlet')
        border(g,back,1,'silver' if j!=1 else 'darkgold',.099,n=22)
        for a in (.09,.91):g.pin('gold',back(a,.46),N,.185)
        g.ridge('darkgold',back,[(.5,.02),(.5,1)],.087,n=6)
        g.send()
    for fi,finger in enumerate(['index','middle','ring','pinky','thumb']):
        pts=[H[finger+'_%02d_'%j+l] for j in range(1,4)]
        pts.append(pts[-1]+unit(pts[-1]-pts[-2])*[2.28,2.34,2.35,2.11,2.52][fi])
        size=[.963,1,.945,.824,1.17][fi]
        for j in range(3):
            a,b=pts[j:j+2]
            L=(b-a).length
            r=size*[1.0,.91,.83][j]
            z=unit(b-a)
            if fi==4:
                side=unit(A*.34+N*.44-D*.68)
                x=unit(side.cross(z))
                if z.cross(x).dot(-A)<0:x=-x
            else:x=unit(N.cross(z))
            y=z.cross(x)
            fm=Matrix((x,y,z)).transposed()
            nm=finger+'_%02d_'%(j+1)+l
            g=d.piece(group,nm,'Leathers · '+nm,'digit')
            tube(g,'hide',a,fm,[(-.56*r,.70*r,.72*r,0,0),(.11,.955*r,.967*r,0,0),(L*.67,.90*r,.93*r,0,0),(L,.72*r,.71*r,0,0),(L+.33*r,.35*r,.45*r,0,0)],1,.88,10)
            g.oval('hide',a,(r,r,r*.86),fm,10,5)
            g.send()
            def scale(u,t):
                angle=lerp(-1.28,1.28,u)
                end=(L+.2*r if j==2 else L-.076*r)
                h=lerp(-.65*r,end,t)
                R=r*(1.16-.15*t+.18*bell((t-.21)/.27))
                if j==2:
                    R*=1-.43*t**5
                    h+=.19*r*cos(angle)*t
                return a+fm@V((sin(angle)*R,cos(angle)*R+.065,h+.24*(1-cos(angle))))
            d.part(group,nm,'Finger plate · '+nm,'blue' if j==1 else 'plate',scale,n=9,m=6,flip=True,thick=.112,bevel=.039,zone='digit')
            g=d.piece(group,nm,'Knuckle · '+nm,'digit')
            g.stripe('silver',scale,.89,.068,n=10)
            if j==0:
                g.pin('gold',scale(.52,.22),y,.195,.081,7)
                g.ridge('deep',scale,[(.5,.32),(.5,.82)],.064,n=4)
            g.send()
