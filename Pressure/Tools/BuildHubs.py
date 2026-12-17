"""Compare two playable refuges in a fresh world. See ArtSource/Hubs/README.md."""
import unreal as ue
import json
import math
from pathlib import Path

V = ue.Vector
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
maps = ue.EditorLoadingAndSavingUtils
tools = ue.AssetToolsHelpers.get_asset_tools()
assets = ue.EditorAssetLibrary
mel = ue.MaterialEditingLibrary
STAGE = "07-Walls"
DEST = "/Game/Pressure/Hubs"
SRC = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir()))/"Hubs"
manifest = json.loads((SRC/"hubs.json").read_text())


def load(name):
    return ue.load_asset(DEST+"/"+name)


def imports():
    tasks = []
    for f in sorted(SRC.glob("SM_HB_*.fbx"))+sorted(SRC.glob("T_HB_*.png")):
        if f.suffix==".fbx" and f.stem not in manifest["meshes"]:
            continue
        target = SRC.parents[1]/"Content"/"Pressure"/"Hubs"/(f.stem+".uasset")
        if target.exists() and target.stat().st_mtime > f.stat().st_mtime:
            continue
        task = ue.AssetImportTask()
        for key,value in dict(filename=str(f),destination_path=DEST,destination_name=f.stem,
                              automated=True,replace_existing=True,save=True).items():
            task.set_editor_property(key,value)
        if f.suffix==".fbx":
            opts = ue.FbxImportUI()
            for key,value in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,
                                  import_textures=False,mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH).items():
                opts.set_editor_property(key,value)
            settings = opts.get_editor_property("static_mesh_import_data")
            settings.set_editor_property("combine_meshes", True)
            settings.set_editor_property("auto_generate_collision", False)
            settings.set_editor_property("generate_lightmap_u_vs", False)
            task.set_editor_property("options", opts)
        tasks.append(task)
    if tasks:
        tools.import_asset_tasks(tasks)
    for name in ("T_HB_Ciel","T_HB_Patina","T_HB_Wind"):
        tex = load(name)
        if not tex.get_editor_property("never_stream"):
            tex.set_editor_property("never_stream",True)
            assets.save_loaded_asset(tex)
    for name,spec in manifest["meshes"].items():
        obj = load(name)
        assert isinstance(obj,ue.StaticMesh),name
        slots = [str(s.material_slot_name) for s in obj.get_editor_property("static_materials")]
        bounds = obj.get_bounding_box()
        ue.log(f"HUBS {name} {bounds.min} {bounds.max} {slots}")


def asset(name,cls,factory):
    if assets.does_asset_exist(DEST+"/"+name):
        return load(name)
    return tools.create_asset(name,DEST,cls,factory())


def build_master(name,texture,lit):
    mat = asset(name,ue.Material,ue.MaterialFactoryNew)
    mel.delete_all_material_expressions(mat)
    mat.set_editor_property("two_sided",True)
    if not lit:
        mat.set_editor_property("shading_model",ue.MaterialShadingModel.MSM_UNLIT)

    def node(cls,x,y,**kwargs):
        n = mel.create_material_expression(mat,cls,x,y)
        for k,v in kwargs.items():
            n.set_editor_property(k,v)
        return n

    def multiply(a,b,y):
        n = node(ue.MaterialExpressionMultiply,-300,y)
        assert mel.connect_material_expressions(a,"",n,"A")
        assert mel.connect_material_expressions(b,"",n,"B")
        return n

    tint = node(ue.MaterialExpressionVectorParameter,-940,0,parameter_name="Tint",default_value=ue.LinearColor(1,1,1,1))
    if texture:
        sample = node(ue.MaterialExpressionTextureSample,-920,-330,texture=load(texture))
        tint = multiply(sample,tint,-60)
        if texture=="T_HB_Ciel":
            pan = node(ue.MaterialExpressionPanner,-1660,-600,speed_x=.00074,speed_y=0.)
            air = node(ue.MaterialExpressionTextureSample,-1280,-600,texture=load("T_HB_Wind"))
            assert mel.connect_material_expressions(pan,"",air,"Coordinates")
            tint = multiply(air,tint,-340)
            cross = node(ue.MaterialExpressionPanner,-1660,-970,speed_x=-.00058,speed_y=0.)
            wisps = node(ue.MaterialExpressionTextureSample,-1280,-970,texture=load("T_HB_Wind"))
            assert mel.connect_material_expressions(cross,"",wisps,"Coordinates")
            tint = multiply(wisps,tint,-670)
    prop = ue.MaterialProperty
    scalar = ue.MaterialExpressionScalarParameter
    if lit:
        mel.connect_material_property(tint,"",prop.MP_BASE_COLOR)
        # Cool bounce to keep the cloister legible on scalability tiers without Lumen.
        fill = node(ue.MaterialExpressionConstant3Vector,-650,545,constant=ue.LinearColor(.40,.42,.44,1))
        mel.connect_material_property(multiply(tint,fill,610),"",prop.MP_EMISSIVE_COLOR)
        for i,(key,p) in enumerate([("Metal",prop.MP_METALLIC),("Rough",prop.MP_ROUGHNESS)]):
            n = node(scalar,-340,230+i*190,parameter_name=key)
            mel.connect_material_property(n,"",p)
    else:
        n = node(scalar,-690,270,parameter_name="Power",default_value=1.0)
        mel.connect_material_property(multiply(tint,n,220),"",prop.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    assets.save_loaded_asset(mat)
    return mat


def materials():
    base = build_master("M_HB_Worn","T_HB_Patina",True)
    glow = build_master("M_HB_Glass",None,False)
    sky = build_master("M_HB_Sunset","T_HB_Ciel",False)
    result = {}
    for key,(h,rough,metal,power) in manifest["palette"].items():
        mi = asset("MI_HB_"+key,ue.MaterialInstanceConstant,ue.MaterialInstanceConstantFactoryNew)
        mel.set_material_instance_parent(mi,sky if key=="Heaven" else glow if power else base)
        rgb = [(c/255)**2.2 for c in bytes.fromhex(h)]
        mel.set_material_instance_vector_parameter_value(mi,"Tint",ue.LinearColor(*rgb,1))
        for param,value in ([("Power",power)] if power else [("Metal",metal),("Rough",rough)]):
            mel.set_material_instance_scalar_parameter_value(mi,param,value)
        if key=="Thread":
            mel.set_material_instance_scalar_parameter_value(mi,"Power",.61)
        if key=="Heaven":
            mel.set_material_instance_scalar_parameter_value(mi,"Power",2.1)
        assets.save_loaded_asset(mi)
        result[key] = mi
    return result



def place(cls,label,p,yaw=0,pitch=0):
    a = actors.spawn_actor_from_class(cls,V(*p)*100,ue.Rotator(yaw=yaw,pitch=pitch))
    group,tag = label.split("/")
    a.set_actor_label(tag)
    a.set_folder_path(group)
    return a


def assemble(plan,mats):
    for label,p,yaw,scale,hit in plan["parts"]:
        obj=load("SM_HB_"+label)
        assert obj.get_bounding_box().max.z!=obj.get_bounding_box().min.z,label
        for i,slot in enumerate(obj.get_editor_property("static_materials")):
            m=mats[str(slot.material_slot_name)]
            if obj.get_material(i)!=m:
                obj.set_material(i,m)
        if hit:
            obj.get_editor_property("body_setup").set_editor_property("collision_trace_flag",ue.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        assets.save_loaded_asset(obj)
        a=place(ue.StaticMeshActor,"Ruin/"+label,p,yaw)
        c=a.static_mesh_component
        c.set_static_mesh(obj)
        c.set_collision_profile_name("BlockAll" if hit else "NoCollision")
        if label in ("Weather","Distance","Citadel","Gorge"):
            c.set_cast_shadow(False)
        a.set_actor_scale3d(V(scale,scale,scale))
    cube = ue.load_asset("/Engine/BasicShapes/Cube")
    for name,p,size,yaw in plan["collision"]:
        a = place(ue.StaticMeshActor,"Collision/"+name,p,yaw)
        c = a.static_mesh_component
        c.set_static_mesh(cube)
        c.set_collision_profile_name("BlockAll")
        c.set_visibility(False)
        c.set_hidden_in_game(True)
        c.set_cast_shadow(False)
        a.set_actor_scale3d(V(*size))



def gallery(plan):
    for x,y,label,dest in plan["gates"]:
        gate=place(ue.PressureMapGate,"Gallery/"+label,(x,y,0),90)
        target="/Game/Maps/"+dest
        assert assets.does_asset_exist(target),target
        gate.set_editor_property("destination",ue.SoftObjectPath(target+"."+dest))
        gate.set_editor_property("inscription",ue.Text(label))
    sign=place(ue.TextRenderActor,"Gallery/West inscription",(-68.539,-11.059,3.03),123.37).text_render
    sign.set_font(ue.load_asset("/Game/Pressure/Fonts/F_PressureSolid"))
    sign.set_text("MAP GALLERY")
    sign.set_world_size(41.)
    sign.set_horizontal_alignment(ue.HorizTextAligment.EHTA_CENTER)
    sign.set_vertical_alignment(ue.VerticalTextAligment.EVRTA_TEXT_CENTER)
    sign.set_text_render_color(ue.Color(252,219,156))
    sign.set_collision_enabled(ue.CollisionEnabled.NO_COLLISION)
    # A grazing pool of light on the directional plaque, visible from the west door.
    lamp=place(ue.PointLight,"Gallery/Sign light",(-69.25,-10.03,3.32)).light_component
    lamp.set_mobility(ue.ComponentMobility.MOVABLE)
    lamp.set_editor_property("intensity_units",ue.LightUnits.CANDELAS)
    lamp.set_intensity(54.)
    lamp.set_light_color(ue.LinearColor(1,.59,.27,1))
    lamp.set_attenuation_radius(380.)
    lamp.set_cast_shadows(False)

def interact(hill):
    x0=-66 if hill else -75
    for i,(x,y) in enumerate([(x0+j,y) for j in [0,1.8] for y in [0,-1.7,1.7]]):
        a=place(ue.PlayerStart,"Start/Landing "+str(i),(x,y,1.13))
        if i<3:
            a.set_editor_property("player_start_tag","Bedroom"+str(i))
    table=place(ue.PressureLaunchTable,"Launch/Door" if hill else "Launch/Bell",(4,0,9) if hill else (0,0,0))
    table.set_editor_property("match_map","/Game/Maps/Lvl_TestArena")
    table.get_component_by_class(ue.TextRenderComponent).set_hidden_in_game(True)
    y,z=(-45,3) if hill else (45,0)
    bar=place(ue.PressureMonkeyBar,"Traverse/Beam",(5.4,y+.21,z+5.84))
    bar.set_editor_property("length",362.)
    bar.set_editor_property("thickness",16.)
    bar.get_component_by_class(ue.StaticMeshComponent).set_hidden_in_game(True)
    ladder=place(ue.PressureLadder,"Traverse/Ladder",(10.09,y+1,z))
    ladder.set_editor_property("height",284.)
    for x,v in [(0,-2),(8,0),(18,2)]:
        place(ue.PressureTarget,"Range/Practice "+str(x+8),(x,-y+v,z),180)
    for i,key in enumerate(("HAND_CANNON","NAILGUN","AXE","STAKE_GUN")):
        pickup=place(ue.PressureWeaponPickup,"Range/"+key,(-21+i*3,-y+2,z+.33))
        pickup.set_editor_property("weapon",getattr(ue.PressureWeapon,key))

def lights(hill,plan):
    def sun(name,yaw,pitch,power,color,shadow):
        c = place(ue.DirectionalLight,"Light/"+name,(0,0,20),yaw,pitch).light_component
        c.set_mobility(ue.ComponentMobility.MOVABLE)
        c.set_intensity(power)
        c.set_light_color(ue.LinearColor(*color,1))
        c.set_cast_shadows(shadow)
        c.set_editor_property("light_source_angle",3.)
    sun("Ash",-148 if hill else 132,-29,4.1,(1,.86,.67) if hill else (.79,.86,1.),True)
    sun("Cloud",27,-49,3.9,(.82,.86,.92),False)
    for p,power,radius in plan["lights"]:
        c=place(ue.PointLight,"Light/Coal",p).light_component
        c.set_mobility(ue.ComponentMobility.MOVABLE)
        c.set_editor_property("intensity_units",ue.LightUnits.CANDELAS)
        c.set_intensity(power)
        c.set_light_color(ue.LinearColor(1,.27,.042,1))
        c.set_attenuation_radius(radius*100)
        c.set_cast_shadows(False)
    mist=(.48,.442,.369) if hill else (.34,.39,.46)
    exposure=1.12
    fog = place(ue.ExponentialHeightFog,"Light/Salt mist",(0,0,4)).component
    fog.set_editor_property("fog_density",.054)
    fog.set_editor_property("fog_height_falloff",.42)
    fog.set_editor_property("fog_inscattering_luminance",ue.LinearColor(*mist,1))
    fog.set_editor_property("fog_cutoff_distance",0.)
    volume = place(ue.PostProcessVolume,"Light/Ash",(0,0,0))
    volume.set_editor_property("unbound",True)
    settings = volume.settings
    for key,value in dict(auto_exposure_min_brightness=1.,auto_exposure_max_brightness=1.,
                          auto_exposure_bias=exposure,bloom_intensity=.68,vignette_intensity=.36).items():
        settings.set_editor_property("override_"+key,True)
        settings.set_editor_property(key,value)
    volume.set_editor_property("settings",settings)


def ornament(label,p,yaw,scale,mats,collide=False,tilt=0):
    obj=ue.load_asset("/Game/Pressure/Tidewake/SM_TW_"+label)
    assert obj and obj.get_bounding_box().max.z>0,label
    a=place(ue.StaticMeshActor,"Relics/"+label,p,yaw,tilt)
    c=a.static_mesh_component
    c.set_static_mesh(obj)
    c.set_collision_profile_name("NoCollision")
    a.set_actor_scale3d(V(scale,scale,scale))
    for i,slot in enumerate(obj.get_editor_property("static_materials")):
        k=str(slot.material_slot_name)
        remap={"Wheat":"Moss","Honey":"Umber","Anther":"Copper","Milk":"Chalk","Lilac":"Dust","Petal":"Ivory","Pollen":"Gold"}
        c.set_material(i,mats[remap.get(k,k) if remap.get(k,k) in mats else "Slate"])
    if collide:
        a=place(ue.StaticMeshActor,"Collision/Plinth",(p[0],p[1],p[2]+scale*.64),yaw)
        c=a.static_mesh_component
        c.set_static_mesh(ue.load_asset("/Engine/BasicShapes/Cube"))
        c.set_hidden_in_game(True)
        c.set_visibility(False)
        c.set_cast_shadow(False)
        a.set_actor_scale3d(V(.59*scale,1*scale,1.29*scale))

def graves(mats):
    import random
    g=random.Random(333)
    for r,z,count in [(61,0,62),(50,3,44),(44,3,39),(34,6,35),(27,6,31),(17,9,20)]:
        for j in range(count):
            a=2*math.pi*(j+g.uniform(-.18,.18))/count
            d=r+g.uniform(-.95,.95)
            x,y=d*math.cos(a),d*math.sin(a)
            if min(abs(y),abs(x),abs(abs(x)-abs(y)))<5.3 or (abs(x)<29 and 37<abs(y)<53) or (r<20 and x>0):
                continue
            yaw=math.degrees(a)+180
            ornament(g.choice(["Sisters","Requiem","Reliquary"]),(x,y,z-.02),yaw,g.uniform(.69,1.18),mats,True,g.uniform(-16,13))
            ornament(g.choice(["Vigil","Bracken","Bracken","Asphodel"]),(x-.53,y+.12,z-.02),yaw+31,g.uniform(.69,1.36),mats)

def relics(hill,mats):
    p=(-2,9,9) if hill else (54,0,0)
    for label in ["Loom","Effigy"]:
        ornament(label,p,0,1,mats)
    # Cool key on the porcelain mask. Restrict the amber light to the stage.
    c=place(ue.PointLight,"Relics/Porcelain",(p[0]-1.64,p[1]+.58,p[2]+2.91)).light_component
    c.set_mobility(ue.ComponentMobility.MOVABLE)
    c.set_editor_property("intensity_units",ue.LightUnits.CANDELAS)
    c.set_intensity(39.)
    c.set_light_color(ue.LinearColor(.57,.75,1.,1))
    c.set_attenuation_radius(375.)
    c.set_cast_shadows(False)
    if hill:
        graves(mats)
        for x in (-4,3,9,14,19):
            for y in (41,48.6):
                ornament("Requiem" if x%2 else "Sisters",(x,y,2.95),14*x,.84,mats,True,-8)
    else:
        for j in range(11):
            for s in [-1,1]:
                if s<0 and j<2:
                    continue
                ornament("Bracken" if j%2 else "Asphodel",(-67+j*12,s*17,0),32*j,1.44,mats)

def verify(world,hill):
    placed = actors.get_all_level_actors()
    for cls,num in [(ue.PlayerStart,6),(ue.PressureLaunchTable,1),(ue.PressureMonkeyBar,1),(ue.PressureLadder,1),
                    (ue.PressureTarget,3),(ue.PressureWeaponPickup,4)]:
        assert sum(isinstance(a,cls) for a in placed)==num,cls
    for part in ("Loom","Effigy"):
        props=[a for a in placed if a.get_actor_label().startswith(part) and isinstance(a,ue.StaticMeshActor)]
        assert len(props)==1,(part,len(props))
        c=props[0].static_mesh_component
        assert c.static_mesh and c.get_material(0),part
        ue.log(f"HUBS {part} {props[0].get_actor_location()} {c.get_material(0).get_name()}")
    def path(*pts,half=96,blocked=False):
        for a,b in zip(pts,pts[1:]):
            hit = ue.SystemLibrary.capsule_trace_single(world,V(*a)*100+V(0,0,half+4),
                V(*b)*100+V(0,0,half+4),34,half,ue.TraceTypeQuery.ECC_VISIBILITY,
                False,[],ue.DrawDebugTrace.NONE,True)
            assert bool(hit)==blocked,(a,b,hit)
    def floor(x,y,z):
        assert ue.SystemLibrary.line_trace_single(world,V(x,y,z+.05)*100,V(x,y,z-.06)*100,
            ue.TraceTypeQuery.ECC_VISIBILITY,False,[],ue.DrawDebugTrace.NONE,True),(x,y,z)
    for a in placed:
        if isinstance(a,ue.PlayerStart):
            pos = a.get_actor_location()*.01
            floor(pos.x,pos.y,0)
            path((pos.x,pos.y,0),(pos.x+1,pos.y,0))
        if isinstance(a,ue.PressureTarget):
            end = a.get_actor_location()+V(0,0,130)
            assert not ue.SystemLibrary.line_trace_single(world,V(-800,end.y,end.z+35),end,
                ue.TraceTypeQuery.ECC_VISIBILITY,False,[a],ue.DrawDebugTrace.NONE,True)
        if isinstance(a,ue.PressureLaunchTable):
            pos=a.get_actor_location()*.01
            approach=V(2 if hill else -2,0,9 if hill else 0)
            assert (pos-approach).length()*100<a.get_editor_property("reach")
            floor(approach.x,0,approach.z)
    # Sweep the stair flights separately, allowing the 1/6 m step at each riser.
    if hill:
        for angle in (0,math.pi):
            for i,r in enumerate((55,39,23)):
                for j in range(18):
                    x=(r+7-.42*j)*math.cos(angle)
                    floor(x,0,i*3+(j+1)/6)
                    path((x-.08,0,i*3+(j+1)/6+.19),(x+.08,0,i*3+(j+1)/6+.19))
        for lo,hi,h in [(-65,-63,0),(-54,-47,3),(-38,-31,6),(-22,2,9)]:
            path((lo,0,h),(hi,0,h))
    else:
        path((-75,0,0),(-2,0,0))
        path((-5,0,0),(-4,6,0),(6,6,0),(9,0,0),(52,0,0))
        path((52,0,0),(54,0,0),blocked=True)
        # The two stone stair ribs flank the south-transept shortcut.
        for x in (5,20.5):
            for k in range(44):
                h=8.5*(k+1)/44
                y=24.165+k*.33
                floor(x,y,h)
                path((x,y-.06,h+.27),(x,y+.06,h+.27))
        path((5,39.64,8.5),(20.5,39.64,8.5))
        gates=[a for a in placed if isinstance(a,ue.PressureMapGate)]
        assert len(gates)==len(manifest["levels"]["Nave"]["gates"]),len(gates)
        path((-75,0,0),(-69,0,0),(-66,-7,0),(-66,-17,0),(-51,-17,0))
        for gate in gates:
            p=gate.get_actor_location()*.01
            floor(p.x,p.y+1.55,0)
            path((p.x,-17,0),(p.x,p.y+.77,0))
            assert str(gate.get_editor_property("inscription"))
        for x in (-66,-54):
            path((x,-5,0),(x,-17,0))
        assert not ue.SystemLibrary.line_trace_single(world,V(-7500,0,164),V(-190,0,405),
            ue.TraceTypeQuery.ECC_VISIBILITY,False,[],ue.DrawDebugTrace.NONE,True)
        for s in (-1,1):
            path((-20,s*5,0),(-18,s*12,0),(-18,s*32,0))
    y,z=(-45,3) if hill else (45,0)
    path((-23,-y,z),(-8,-y,z))
    if hill:
        path((-26.46,y+3,z),(-26.46,y,z),(-21,y,z))
    else:
        path((-18,32,0),(-25.34,32,0),(-25.34,45,0),(-21,45,0))
    if hill:
        path((-9,9,9),(-4,9,9))
    def route(*points,**kwargs):
        path(*[(x,v+19+y,h+z) for x,v,h in points],**kwargs)
    route((-21,-19,0),(-17,-19,0),blocked=True)
    route((-21,-19,0),(-14.6,-19,0),half=34)
    route((-14.5,-19,0),(-14.5,-19,1.46),(-10.5,-19,1.46),
         (-10.5,-19,2.87),(-6.6,-19,2.87),(-4.3,-19,4.4),(-2,-19,2.87),(3.4,-19,2.87))
    # 48 cm to the wall, inside the two-capsule-radii wall search.
    # The hoist ends 90 cm away, outside the 60 cm auto-grab radius.
    route((3.5,-21.5,2.87),(5,-21.5,4.1),(10,-21.5,4.1),(12,-21.5,2.87),(16,-21.5,2.87))
    for i in range(23):
        x = 3.5+i*.4
        assert ue.SystemLibrary.line_trace_single(world,V(x,y-2.5,4.9+z)*100,V(x,y-3.18,4.9+z)*100,
            ue.TraceTypeQuery.ECC_VISIBILITY,False,[],ue.DrawDebugTrace.NONE,True),x
    route((4.2,-19,3.4),(5.4,-19,3.75),(7.2,-19,7.9),(12,-19,2.87))
    # Ballistic clearance at normal run speed with the current fast fall.
    gravity = 9.8*1.15
    peak_time = 6/gravity
    flight = peak_time*(1+1/math.sqrt(1.25))
    arc = []
    for j in range(31):
        t = flight*j/30
        h = 3*peak_time-.5*gravity*(t-peak_time)**2*(1 if t<peak_time else 1.25)
        arc.append((-6.78+5.2*t,-19,2.84+h))
    route(*arc)
    assert arc[-1][0]>-2.26
    for x in (-9,1,14):
        # The last half metre should be the anchor itself.
        start = V(x-3,y,4.48+z)*100
        end = V(x,y+.07,8.04+z)*100
        assert not ue.SystemLibrary.line_trace_single(world,start,start+(end-start)*.82,
            ue.TraceTypeQuery.ECC_VISIBILITY,False,[],ue.DrawDebugTrace.NONE,True)
        assert ue.SystemLibrary.line_trace_single(world,start,end,ue.TraceTypeQuery.ECC_VISIBILITY,
            False,[],ue.DrawDebugTrace.NONE,True)
    route((25,-19,0),(25,-14,0),(-25,-14,0))
    for x in (-4.3,8):
        route((x,-21,0),(x,-14,0))
    route((10.09,-16,0),(10.09,-18,0),(10.09,-18,2.94),(12,-18,2.94))
    for x,h in [(-24,0),(-17,0),(-12,1.42),(-8,2.84),(-4,0),(1,2.84),(8,0),(13,2.84),(25,0)]:
        floor(x,y,z+h)
    for i in range(16):
        floor(17.23+.46*i,y,z+(16-i)*2.84/17)
    for x in range(-25,26):
        floor(x,y+5,z)
    ue.log("HUBS VERIFIED "+("Hill" if hill else "Nave")+" starts, launch, gallery sight lines, ledges, arc, wall, beam, grapple anchors, ladder, stairs and return")
    if not hill:
        ue.log(f'HUBS VERIFIED nave west sightline, buttress loop, chapel approaches and {len(gates)} gates')

def views(world,hill):
    out = SRC.parent/"HubReview"/(STAGE.replace("-", "-Hill-" if hill else "-Nave-",1))
    out.mkdir(exist_ok=True,parents=True)
    actor = place(ue.SceneCapture2D,"Preview/Lens",(-17,0,1.7))
    c = actor.get_component_by_class(ue.SceneCaptureComponent2D)
    c.set_editor_property("capture_every_frame",False)
    c.set_editor_property("capture_on_movement",False)
    c.set_editor_property("capture_source",ue.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
    target = ue.RenderingLibrary.create_render_target2d(world,1920,1080,ue.TextureRenderTargetFormat.RTF_RGBA8)
    c.set_editor_property("texture_target",target)
    shots = [
        ("Procession",(-64,4.6,2.05),-12,14,87),
        ("Gorge",(-9,-30,9.82),12,18,99),
        ("Yard",(-10,10.4,10.6),-9,10,74),
        ("Effigy",(-5.28,9.39,10.88),-7,2,52),
        ("Path",(-52,1.71,4.66),-7,15,92),
        ("Graves",(-48,-13,5.44),36,6,87),
        ("Winch",(-6,6,10.85),-22,24,91),
        ("Parish",(-36,5.97,9.84),-17,12,83),
        ("Gulf",(37,7,7.65),-1,19,95),
        ("South",(-65,0,1.68),0,13,90),
        ("Crown",(-18,0,10.66),0,15,85),
        ("West",(-18,-36,7.68),31,9,94),
        ("Across",(18,-14,10.65),5,13,81),
        ("Overlook",(-67,67,47),-41,-22,85),
        ("Traverse",(-13,-40.5,6.68),-16,5,95),
        ("Range",(-10,44,4.68),4,6,87)] if hill else [
        ("Gallery",(-60,-14.88,1.86),-90,4,134),
        ("GalleryEast",(-51.28,-15.04,1.69),-145,9,96),
        ("Study",(-56,-14.92,1.67),-67,9,105),
        ("Thresholds",(-66,-14.12,1.68),-82,9,98),
        ("Gate",(-57,-16.2,1.61),-90,9,74),
        ("FromSpawn",(-75,0,1.67),-51,8,87),
        ("OuterWall",(-43,42,9),-74,11,88),
        ("Arcade",(-29,-34,6.8),159,11,90),
        ("ChapelEntry",(-69,-4,1.66),-74,9,84),
        ("Transept",(-19,53,1.68),29,18,97),
        ("Walls",(-38,2,3.4),-119,16,91),
        ("Roofline",(-55,-82,81),53,-37,90),
        ("Breach",(31,1,2),38,21,95),
        ("Effigy",(50.67,-.46,1.82),8,5,57),
        ("Choir",(43,1,1.62),-5,13,79),
        ("Saints",(-69,-6,1.7),7,12,89),
        ("Buttresses",(4.97,38.74,10.21),-87,-9,93),
        ("Aisle",(-14,34,2.17),11,12,94),
        ("Tracery",(32,-5,2.2),11,33,84),
        ("Bell",(-8.7,-2.33,1.66),14,19,89),
        ("North",(-11,-43,2.1),73,14,84),
        ("West",(-75,0,1.67),0,10,93),
        ("Crossing",(-24,-6,1.69),14,11,94),
        ("Rose",(24,0,1.68),0,19,87),
        ("South",(-17,36,1.72),-65,19,94),
        ("Overlook",(-74,-58,51),35,-23,88),
        ("Traverse",(-13,49.5,3.68),-16,5,95),
        ("Range",(-10,-46,1.68),4,6,87)]
    for label,p,yaw,pitch,fov in shots:
        actor.set_actor_location_and_rotation(V(*p)*100,ue.Rotator(yaw=yaw,pitch=pitch),False,True)
        c.set_editor_property("fov_angle",float(fov))
        c.capture_scene()
        ue.RenderingLibrary.export_render_target(world,target,str(out),label+".png")
        ue.log("HUBS view "+label)
    actors.destroy_actor(actor)


def main():
    imports()
    mats=materials()
    # Only regenerate the secondary study on an explicit rebuild of both maps.
    for hill in ([True,False] if "-RebuildHill" in ue.SystemLibrary.get_command_line() else [False]):
        plan=manifest["levels"]["Hill" if hill else "Nave"]
        path="/Game/Maps/Lvl_PuppetmakersHill" if hill else "/Game/Maps/Lvl_UnstrungNave"
        world=maps.new_blank_map(False)
        settings=world.get_world_settings() if hasattr(world,"get_world_settings") else world.k2_get_world_settings()
        settings.set_editor_property("default_game_mode",ue.PressureShipGameMode)
        assemble(plan,mats)
        interact(hill)
        if not hill:
            gallery(plan)
        relics(hill,mats)
        lights(hill,plan)
        ue.get_editor_subsystem(ue.UnrealEditorSubsystem).set_level_viewport_camera_info(
            V(-6500 if hill else -7500,0,164),ue.Rotator(pitch=12,yaw=0))
        actors.select_nothing()
        verify(world,hill)
        assert maps.save_map(world,path)
        maps.new_blank_map(False)
        saved=maps.load_map(path)
        verify(saved,hill)
        views(saved,hill)

main()
