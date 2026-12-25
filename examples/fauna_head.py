"""An ungulate skull, mobile-looking ears and facial landmarks from the fauna recipe."""
import numpy as np


def _curve(knots, t):
    """Piecewise cubic interpolation with slope limits at peaks and narrow ends."""
    x = knots[:, 0]
    values = knots[:, 1:]
    slopes = np.diff(values, axis=0)/np.diff(x)[:, None]
    left, right = slopes[:-1], slopes[1:]
    tangent = np.sign(left)*np.minimum(np.minimum(abs(left), abs(right))*2,
                                        abs(left+right)*.5)
    tangent[left*right <= 0] = 0
    tangent = np.vstack((slopes[0], tangent, slopes[-1]))
    index = np.clip(np.searchsorted(x, t)-1, 0, len(x)-2)
    span = x[index+1]-x[index]
    f = ((t-x[index])/span)[..., None]
    smooth = f*f*(3-2*f)
    return (values[index]*(1-smooth)+values[index+1]*smooth +
            span[..., None]*f*(1-f)*((1-f)*tangent[index]-f*tangent[index+1]))


def _circle(n):
    return np.arange(n)*2*np.pi/n


def _unit(a):
    return a/np.linalg.norm(a)


def _skull(web, coat):
    # X, crown, jaw, half width. Coordinates are fractions of head length.
    profile = np.array([
        [-.28,.040,.032,.006],[-.273,.106,-.034,.061],
        [-.236,.195,-.128,.134],[-.153,.263,-.212,.199],
        [-.055,.282,-.254,.223],[.060,.266,-.269,.229],
        [.148,.214,-.262,.211],[.227,.129,-.266,.173],
        [.298,.047,-.282,.141],[.415,-.060,-.329,.117],
        [.515,-.129,-.367,.113],[.592,-.162,-.385,.127],
        [.637,-.182,-.377,.129],[.670,-.213,-.349,.102],
        [.680,-.258,-.302,.040],[.681,-.275,-.282,.006]])
    # A heavier cheek and a less pitched, wider muzzle near water.
    x = profile[:,0]
    snout = np.clip((x-.14)/.52,0,1)
    profile[:,1:3] += .153*web*snout[:,None]
    profile[:,3] *= 1+.08*coat+.25*web*snout
    return profile


def _ear(grid, side, scale, web, hunter=False):
    base = np.array([-.121,.158,side*.138])
    direction = _unit(np.array([-.57,.79-.40*web,side*.64]))
    if hunter:
        direction = _unit(np.array([-.12,.98-.24*web,side*.26]))
    facing = np.array([.78,.04,side*.75])
    front = _unit(facing-direction*(facing@direction))
    cross = np.cross(front,direction)
    length = .49*scale*(1-.5*web)
    s = np.linspace(0,1,25)[:,None]
    # The curled rim is raised on the concave face of the pinna.
    shape = np.array([[0,.046,.039],[.16,.077,.050],[.43,.120,.042],
                      [.73,.090,.032],[.92,.036,.014],[1,.003,.003]])
    if hunter:
        shape[:,1] = [.089,.126,.101,.060,.019,.003]
    w, d = _curve(shape,s[:,0]).T
    w *= np.sqrt(scale)*(1-.30*web)
    d *= np.sqrt(scale)*(1-.30*web)
    center = base + length*(s*direction+.109*s**2*front)
    def pinna(a, t, depth):
        f = t*np.cos(a)
        u = f*w[:,None]
        v = (np.sin(a)*depth+.96*f*f)*d[:,None]
        return center[:,None,:]+u[...,None]*cross+v[...,None]*front
    outer = pinna(_circle(32),1,1)
    grid("coat",outer)
    # Smaller, nested closed shells protrude on the front side only.
    lining = pinna(_circle(28),.84,.93)+.30*d[:,None,None]*front
    grid("cream",lining[3:-2])
    recess = pinna(_circle(24),.64,.84)+.52*d[:,None,None]*front
    grid("ear",recess[4:-4])
    grid("dark",center[-5:,None,:]+(outer[-5:]-center[-5:,None,:])*1.04)


def _horn(tube, side, size, coat):
    # A short upright point grows into a ridged, swept-back arc.
    if size <= 0:
        return
    t = np.linspace(0,1,18+int(86*size))
    length = .10+.96*size
    angle = t*(.48+size*1.93)
    x = .035 + length*(.12*t-(1-np.cos(angle))/(.48+size*1.93))
    y = .191 + length*np.sin(angle)/(.48+size*1.93)
    z = side*(.119+length*(.20*t+.11*np.sin(t*np.pi)))
    center = np.stack((x,y,z),axis=-1)
    thickness = (.028+.066*size)*(1+.11*coat)
    scale = np.maximum(.016,(1-t)**.74)
    ridges = 1+.067*np.sin(2*np.pi*t*(4+size*16))*(1-t*t)
    tube("horn",center,thickness*scale*ridges)
    tube("mane",center[:4],thickness*np.linspace(1.16,1.02,4))


# GPU-TWIN: exempt — static offline authoring of one skull and sensory features.
def head(mesh, traits, center):
    """Emit the complete head attached rigidly to the head joint."""
    origin = np.asarray(center,dtype=float)
    length = traits["headMm"]/1000
    ear = traits["earPermille"]/1000
    eye = traits["eyePermille"]/1000
    horn = traits["hornPermille"]/1000
    web = traits["webPermille"]/1000
    coat = traits["coatPermille"]/1000
    hunter = traits.get("predator",False)
    # Keep muzzle, lip, nostrils and eye sockets on the same reshaped surface.
    web_lift = web
    if hunter:
        web_lift = 1+.18*web
    profile = _skull(web_lift,coat)

    def grid(material, points):
        mesh.grid(material,origin+length*points,"head")

    def tube(material, points, radii):
        mesh.tube(material,origin+length*points,length*np.asarray(radii),"head",sides=12)

    def oval(material,position,radii,basis=None):
        mesh.ellipsoid(material,origin+length*np.asarray(position),length*np.asarray(radii),
                       "head",basis=basis)

    def sections(shape, n):
        # Keep the original profile stations, particularly along the nose tip.
        x = np.concatenate([np.linspace(a,b,n,endpoint=False)
                            for a,b in zip(shape[:-1,0],shape[1:,0])]+[shape[-1:,0]])
        top,bottom,width = _curve(shape,x).T
        a = _circle(48)
        y = (top+bottom)[:,None]*.5+(top-bottom)[:,None]*.5*np.cos(a)
        z = width[:,None]*np.sin(a)
        return np.stack((np.broadcast_to(x[:,None],z.shape),y,z),axis=-1)

    grid("coat",sections(profile,5))
    # Nose pad follows the transition into the muzzle, with a round upper lip.
    nose = np.array([[.573,-.169,-.194,.036],[.600,-.156,-.236,.088],
                     [.642,-.164,-.278,.113],[.685,-.184,-.292,.110],
                     [.711,-.215,-.285,.074],[.720,-.247,-.254,.006]])
    nose[:,1:3] += .153*web_lift*np.clip((nose[:,0]-.14)/.52,0,1)[:,None]
    nose[:,3] *= 1+.08*coat+.25*web_lift
    grid("nose",sections(nose,4))
    oval("cream",[.578,-.338+.127*web_lift,0],[.091,.056,.099+.023*web_lift])

    def skin(x,y,side,pad=0):
        top,bottom,width = np.moveaxis(_curve(profile,x),-1,0)
        t = (2*y-top-bottom)/(top-bottom)
        z = width*np.sqrt(np.maximum(0,1-t*t))+pad
        return np.stack((x,y,side*z),axis=-1)

    for side in (-1,1):
        _ear(grid,side,ear,web,hunter)
        _horn(tube,side,horn,coat)
        # Recessed nostril on the sloping flank of the nasal pad.
        normal = _unit(np.array([.53,.39,side*.82]))
        long = _unit(np.cross(normal,[.2,-1.,0.]))
        axes = np.stack([long,np.cross(normal,long),normal],axis=1)
        pad = np.array([.679,-.213+.153*web_lift,side*.103*(1+.08*coat+.25*web_lift)])
        oval("dark",pad,[.035,.020,.011],axes)
        oval("eye",pad+.008*normal,[.028,.013,.006],axes)
        x = np.linspace(.466,.668,19)
        y = -.267-.061*(x-.466)/.202+.153*web_lift*(x-.14)/.52
        y -= .012*np.sin(np.linspace(0,np.pi,len(x)))
        tube("dark",skin(x,y,side,.001),.0025+.0045*np.sin(np.linspace(0,np.pi,len(x))))
        # The eyelids and markings are sampled directly on the skull.
        radius = .058*eye
        cx,cy = (.199,.048) if hunter else (.121,.047)
        def orbital(u,v,lift=0):
            x = cx+u*radius
            y = cy+radius*(v-.19*u)
            return skin(x,y,side,lift)
        a = _circle(36)
        def marking(material,u,v,rw,rh,lift):
            # A thin lens with both edges tucked under the surrounding surface.
            t = np.linspace(-1.54,1.54,12)[:,None]
            f = np.cos(t)
            grid(material,orbital(u+rw*f*np.cos(a),v+rh*f*np.sin(a),
                                  lift+.008*np.sin(t)))
        marking("cream",0,.06,1.54,1.04,.002)
        marking("dark",.08,0,1.29,.87,.008)
        # Bare eye, iris and slit pupil. Each progressively smaller lens lies
        # on the sphere of the last, including on the largest twilight form.
        def lens(material,u,v,rw,rh,offset):
            t = np.linspace(-1.54,1.54,14)[:,None]
            f = np.cos(t)
            x = u+rw*f*np.cos(a)
            y = v+rh*f*np.sin(a)
            lift = .015+radius*.42*(1-x*x-(y/.68)**2)
            grid(material,orbital(x,y,lift+offset+.002*np.sin(t)))
        lens("eye",0,0,1,.68,.002)
        lens("iris",.08,0,.62,.56,.004)
        if hunter:
            lens("eye",.20,0,.31,.40,.006)
        else:
            lens("eye",.10,0,.49,.21,.006)
        width = .003+.002*eye
        for direction in (1,-1):
            u = np.linspace(-1.12,1.12,21)
            v = .66*direction*(1-(u/1.12)**2)**.68
            tube("dark",orbital(u,v,.014),np.full(len(u),width))
        oval("glint",orbital(.20,.22,.022+radius*.37),[.005*eye]*3)
        # Lacrimal stripe and pale brow fade into the adjoining fur.
        t = np.linspace(0,1,19)
        x = cx+radius*.97+.163*t
        y = cy-.25*radius-.119*t+.028*t*t+.052*t*web_lift
        tube("dark",skin(x,y,side,.001),.002+.012*(1-t)**1.4)
        u = np.linspace(-1.05,1.04,len(t))
        tube("cream",orbital(u,1.04+.15*np.sin(np.pi*t),.001),
             .001+.009*np.sin(np.pi*t))
