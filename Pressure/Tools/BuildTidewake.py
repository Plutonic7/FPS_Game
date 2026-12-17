"""Build Tidewake Abbey in a fresh world. See ArtSource/Tidewake/README.md."""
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
MAP = "/Game/Maps/Lvl_Tidewake"
DEST = "/Game/Pressure/Tidewake"
SRC = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir()))/"Tidewake"
manifest = json.loads((SRC/"abbey.json").read_text())


def load(name):
    return ue.load_asset(DEST+"/"+name)


def imports():
    tasks = []
    for f in sorted(SRC.glob("SM_TW_*.fbx"))+sorted(SRC.glob("T_TW_*.png")):
        if f.suffix==".fbx" and f.stem not in manifest["meshes"]:
            continue
        target = SRC.parents[1]/"Content"/"Pressure"/"Tidewake"/(f.stem+".uasset")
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
    for name in ("T_TW_Evening","T_TW_Patina","T_TW_Veil"):
        tex = load(name)
        if not tex.get_editor_property("never_stream"):
            tex.set_editor_property("never_stream",True)
            assets.save_loaded_asset(tex)
    water = load("T_TW_Swell_N")
    if water.get_editor_property("compression_settings")!=ue.TextureCompressionSettings.TC_NORMALMAP:
        water.set_editor_property("compression_settings",ue.TextureCompressionSettings.TC_NORMALMAP)
        water.set_editor_property("srgb",False)
        assets.save_loaded_asset(water)
    for name,spec in manifest["meshes"].items():
        obj = load(name)
        assert isinstance(obj,ue.StaticMesh),name
        slots = [str(s.material_slot_name) for s in obj.get_editor_property("static_materials")]
        bounds = obj.get_bounding_box()
        ue.log(f"TIDEWAKE {name} {bounds.min} {bounds.max} {slots}")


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
        if texture=="T_TW_Evening":
            pan = node(ue.MaterialExpressionPanner,-1660,-600,speed_x=.0017,speed_y=0.)
            air = node(ue.MaterialExpressionTextureSample,-1280,-600,texture=load("T_TW_Veil"))
            assert mel.connect_material_expressions(pan,"",air,"Coordinates")
            tint = multiply(air,tint,-340)
            cross = node(ue.MaterialExpressionPanner,-1660,-970,speed_x=-.00058,speed_y=0.)
            wisps = node(ue.MaterialExpressionTextureSample,-1280,-970,texture=load("T_TW_Veil"))
            assert mel.connect_material_expressions(cross,"",wisps,"Coordinates")
            tint = multiply(wisps,tint,-670)
    prop = ue.MaterialProperty
    scalar = ue.MaterialExpressionScalarParameter
    if name=="M_TW_Tide":
        blend = node(ue.MaterialExpressionAdd,-580,-370)
        for i,(vx,vy) in enumerate(((.041,.008),(-.023,.013))):
            y = -430-380*i
            uv = node(ue.MaterialExpressionTextureCoordinate,-2010,y,u_tiling=1.+i*.54,v_tiling=1.+i*.72)
            pan = node(ue.MaterialExpressionPanner,-1650,y,speed_x=vx,speed_y=vy)
            n = node(ue.MaterialExpressionTextureSample,-1210,y,texture=load("T_TW_Swell_N"),
                     sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_NORMAL)
            assert mel.connect_material_expressions(uv,"",pan,"Coordinate")
            assert mel.connect_material_expressions(pan,"",n,"Coordinates")
            assert mel.connect_material_expressions(n,"",blend,("A","B")[i])
        normal = node(ue.MaterialExpressionNormalize,-300,-370)
        assert mel.connect_material_expressions(blend,"",normal,"")
        mel.connect_material_property(normal,"",prop.MP_NORMAL)
    if lit:
        mel.connect_material_property(tint,"",prop.MP_BASE_COLOR)
        # Cool bounce to keep the cloister legible on scalability tiers without Lumen.
        fill = node(ue.MaterialExpressionConstant3Vector,-650,545,constant=ue.LinearColor(.33,.27,.37,1) if name=="M_TW_Shale" else ue.LinearColor(.19,.235,.35,1))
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
    base = build_master("M_TW_Worn","T_TW_Patina",True)
    glow = build_master("M_TW_Glass",None,False)
    sky = build_master("M_TW_Sunset","T_TW_Evening",False)
    tide = build_master("M_TW_Tide",None,True)
    shale = build_master('M_TW_Shale',None,True)
    result = {}
    for key,(h,rough,metal,power) in manifest["palette"].items():
        mi = asset("MI_TW_"+key,ue.MaterialInstanceConstant,ue.MaterialInstanceConstantFactoryNew)
        mel.set_material_instance_parent(mi,shale if key in ('Cape','Headland','Strait','Fjord') else tide if key=="Water" else sky if key=="Heaven" else glow if power else base)
        rgb = [(c/255)**2.2 for c in bytes.fromhex(h)]
        mel.set_material_instance_vector_parameter_value(mi,"Tint",ue.LinearColor(*rgb,1))
        for param,value in ([("Power",power)] if power and key not in ("Cape","Headland","Strait","Fjord") else [("Metal",metal),("Rough",rough)]):
            mel.set_material_instance_scalar_parameter_value(mi,param,value)
        assets.save_loaded_asset(mi)
        result[key] = mi
    return result



def place(cls,label,p,yaw=0,pitch=0):
    a = actors.spawn_actor_from_class(cls,V(*p)*100,ue.Rotator(yaw=yaw,pitch=pitch))
    group,tag = label.split("/")
    a.set_actor_label(tag)
    a.set_folder_path(group)
    return a


LOOM=(46,0,.02)

def assemble(mats):
    for name,spec in manifest["meshes"].items():
        obj = load(name)
        b = obj.get_bounding_box()
        for (low,high),l,h in zip(spec["bounds"],(b.min.x,b.min.y,b.min.z),(b.max.x,b.max.y,b.max.z)):
            assert abs(l-100*low)<8 and abs(h-100*high)<8,(name,l,h,low,high)
        if name[6:] in ("Asphodel","Bracken","Vigil","Sisters","Requiem","Reliquary","Willow","Effigy","Loom"):
            for i,slot in enumerate(obj.get_editor_property("static_materials")):
                obj.set_material(i,mats[str(slot.material_slot_name)])
            assets.save_loaded_asset(obj)
            continue
        a = place(ue.StaticMeshActor,"Abbey/"+name[6:],(0,0,0))
        c = a.static_mesh_component
        c.set_static_mesh(obj)
        if name.endswith(("Nave","Chancel","Gallery","Quay")):
            body = obj.get_editor_property("body_setup")
            body.set_editor_property("collision_trace_flag",ue.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            assets.save_loaded_asset(obj)
            c.set_collision_profile_name("BlockAll")
        else:
            c.set_collision_profile_name("NoCollision")
        if name.endswith(("Dusk","Coast","Sound0","Sound1","Sound2","Sound3","Sea")):
            c.set_cast_shadow(False)
        for i,slot in enumerate(obj.get_editor_property("static_materials")):
            k = str(slot.material_slot_name)
            if obj.get_material(i)!=mats[k]:
                obj.set_material(i,mats[k])
        assets.save_loaded_asset(obj)
    cube = ue.load_asset("/Engine/BasicShapes/Cube")
    for name,p,size,yaw in manifest["collision"]:
        a = place(ue.StaticMeshActor,"Collision/"+name,p,yaw)
        c = a.static_mesh_component
        c.set_static_mesh(cube)
        c.set_collision_profile_name("BlockAll")
        c.set_visibility(False)
        c.set_hidden_in_game(True)
        c.set_cast_shadow(False)
        a.set_actor_scale3d(V(*size))


def wayfinding(mats):
    # Enamel direction plates inset into the two approach lanterns.
    cube = ue.load_asset("/Engine/BasicShapes/Cube")
    font = ue.load_asset("/Game/Pressure/Fonts/F_PressureSolid")
    for y,words,tint in [(-4,"AQUEDUCT",(118,238,217)),(4,"GALLERY",(255,210,138))]:
        for x,w,h,mat in [(-24.49,1.56,.44,"Gold"),(-24.51,1.51,.39,"Coal")]:
            plate = place(ue.StaticMeshActor,"Guide/"+words,(x,y,.73))
            c = plate.static_mesh_component
            c.set_static_mesh(cube)
            c.set_material(0,mats[mat])
            c.set_collision_profile_name("NoCollision")
            plate.set_actor_scale3d(V(.038,w,h))
        t = place(ue.TextRenderActor,"Guide/"+words+" inscription",(-24.54,y,.73),180).text_render
        t.set_font(font)
        t.set_text(words)
        t.set_world_size(19.)
        t.set_horizontal_alignment(ue.HorizTextAligment.EHTA_CENTER)
        t.set_vertical_alignment(ue.VerticalTextAligment.EVRTA_TEXT_CENTER)
        t.set_text_render_color(ue.Color(*tint,255))
        t.set_collision_enabled(ue.CollisionEnabled.NO_COLLISION)


def interact():
    # Reserve the first three tags for the ship mode. With no single Bridge tag,
    # the engine picks an unoccupied fallback for the rest of a six-person lobby.
    for i,(x,y) in enumerate([(x,y) for x in (-25.8,-23.4) for y in (0,-1.9,1.9)]):
        a = place(ue.PlayerStart,"Sanctuary/Landing "+str(i),(x,y,1.11))
        if i<3:
            a.set_editor_property("player_start_tag","Bedroom"+str(i))
    table = place(ue.PressureLaunchTable,"Sanctuary/Solar chart",(0,0,.12))
    table.set_editor_property("match_map","/Game/Maps/Lvl_TestArena")
    # The native ship HUD shows the contextual action. Keep its floating title out of the sun.
    table.get_component_by_class(ue.TextRenderComponent).set_hidden_in_game(True)
    bar = place(ue.PressureMonkeyBar,"Aqueduct/Hoist",(5.4,-18.79,5.84))
    bar.set_editor_property("length",362.)
    bar.set_editor_property("thickness",16.)
    bar.get_component_by_class(ue.StaticMeshComponent).set_hidden_in_game(True)
    ladder = place(ue.PressureLadder,"Aqueduct/Trestle ladder",(10.09,-18,0))
    ladder.set_editor_property("height",284.)
    for x,y in [(0,18),(6,20.75),(16,23.5)]:
        place(ue.PressureTarget,"Gallery/Practice "+str(x+5),(x,y,0),180)
    for i,key in enumerate(("HAND_CANNON","NAILGUN","AXE","STAKE_GUN")):
        pickup = place(ue.PressureWeaponPickup,"Gallery/"+key,(-20+i*3,24,.27))
        pickup.set_editor_property("weapon",getattr(ue.PressureWeapon,key))


def specimen(name,p,yaw=0,scale=1):
    a=place(ue.StaticMeshActor,"Herbarium/"+name,p,yaw)
    a.static_mesh_component.set_static_mesh(load("SM_TW_"+name))
    a.static_mesh_component.set_collision_profile_name("NoCollision")
    a.set_actor_scale3d(V(scale,scale,scale))
    a.static_mesh_component.set_cast_shadow(name not in ("Vigil","Asphodel","Bracken"))
    return a

def specimens():
    for part in ("Effigy","Loom"):
        specimen(part,LOOM)
    light_loom()
    import random
    rng=random.Random(377)
    for x,y in [(46,-6),(49,6),(53,-10)]:
        specimen("Willow",(x,y,0),rng.uniform(0,360),rng.uniform(1.,1.22))
    for i,key in enumerate(("Reliquary","Requiem","Sisters")):
        specimen(key,(44+abs(i-1)*.28,-8+i*2,.06),(i-1)*10)
    for i in range(4):
        for j in range(7):
            key=rng.choice(["Vigil","Vigil","Bracken","Asphodel"]) if i else "Vigil"
            if i==1:
                key="Bracken"
            specimen(key,(41.85+i*1.56,-10.6+j*1.51,.02),rng.uniform(-26,26),rng.uniform(.94,1.13))
    for x,y,z in [(42,-5,1.62),(42.6,-8.3,1.1),(45,-6,3.6)]:
        c=place(ue.PointLight,"Herbarium/Lamp",(x,y,z)).light_component
        c.set_mobility(ue.ComponentMobility.MOVABLE)
        c.set_editor_property("intensity_units",ue.LightUnits.CANDELAS)
        c.set_intensity(38. if z<2 else 115.)
        c.set_light_color(ue.LinearColor(1,.56,.27,1) if z<2 else ue.LinearColor(.45,.53,1,1))
        c.set_attenuation_radius(540.)
        c.set_cast_shadows(False)

def light_loom():
    for dx,dy,z,col,power,r in [
            (-1.7,-1.1,3.27,(.78,.85,1),18,3.7),
            (-.59,.95,2.07,(1,.41,.18),7,2.4),
            (.41,0,2.68,(1,.25,.072),24,2.9),
            (-1.62,.1,5.87,(1,.71,.43),37,4.3),
            (-1.6,0,.6,(.39,.47,1),9,3.2)]:
        p=tuple(v+d for v,d in zip(LOOM,(dx,dy,z)))
        c=place(ue.PointLight,"Loom/Porcelain",p).light_component
        c.set_mobility(ue.ComponentMobility.MOVABLE)
        c.set_editor_property("intensity_units",ue.LightUnits.CANDELAS)
        c.set_intensity(power)
        c.set_light_color(ue.LinearColor(*col,1))
        c.set_attenuation_radius(r*100)
        c.set_cast_shadows(False)

def lights(mood):
    key,fill,mist,tint,exposure = mood
    def sun(name,yaw,pitch,power,color,shadow):
        c = place(ue.DirectionalLight,"Light/"+name,(0,0,20),yaw,pitch).light_component
        c.set_mobility(ue.ComponentMobility.MOVABLE)
        c.set_intensity(power)
        c.set_light_color(ue.LinearColor(*color,1))
        c.set_cast_shadows(shadow)
        c.set_editor_property("light_source_angle",3.)
    sun("Moontide",-155,-21,key,tint,True)
    sun("Sea bounce",28,-48,fill,(.56,.67,1),False)
    for p in ((-22,-19,2.35),(6,-18,4.9),(-21,21,3.8),(-13,22,3.8),
              (-3,19,3.4),(4,21,3.4),(14,23,3.4),(-17,0,5),(9,0,6)):
        c = place(ue.PointLight,"Light/Reflected sky",p).light_component
        c.set_mobility(ue.ComponentMobility.MOVABLE)
        c.set_editor_property("intensity_units",ue.LightUnits.CANDELAS)
        c.set_intensity(130. if p[1]<0 else 195.)
        c.set_light_color(ue.LinearColor(.44,.71,1.,1) if p[1]<0 else ue.LinearColor(1,.67,.41,1))
        c.set_attenuation_radius(850.)
        c.set_cast_shadows(False)
    for p,kind,power,radius in manifest["lights"]:
        c = place(ue.PointLight,"Light/"+kind,p).light_component
        c.set_mobility(ue.ComponentMobility.MOVABLE)
        c.set_editor_property("intensity_units",ue.LightUnits.CANDELAS)
        c.set_intensity(power*.69)
        c.set_light_color(ue.LinearColor(*(( 1,.32,.067) if kind=="Fire" else (.12,.91,.86)),1))
        c.set_attenuation_radius(radius*100)
        c.set_cast_shadows(False)
    fog = place(ue.ExponentialHeightFog,"Light/Salt mist",(0,0,-4)).component
    fog.set_editor_property("fog_density",.049)
    fog.set_editor_property("fog_height_falloff",.12)
    fog.set_editor_property("fog_inscattering_luminance",ue.LinearColor(*mist,1))
    fog.set_editor_property("fog_cutoff_distance",92000.)
    volume = place(ue.PostProcessVolume,"Light/Amber",(0,0,0))
    volume.set_editor_property("unbound",True)
    settings = volume.settings
    for key,value in dict(auto_exposure_min_brightness=1.,auto_exposure_max_brightness=1.,
                          auto_exposure_bias=exposure,bloom_intensity=.68,vignette_intensity=.36).items():
        settings.set_editor_property("override_"+key,True)
        settings.set_editor_property(key,value)
    volume.set_editor_property("settings",settings)


def verify(world):
    placed = actors.get_all_level_actors()
    for cls,num in [(ue.PlayerStart,6),(ue.PressureLaunchTable,1),(ue.PressureMonkeyBar,1),(ue.PressureLadder,1),
                    (ue.PressureTarget,3),(ue.PressureWeaponPickup,4)]:
        assert sum(isinstance(a,cls) for a in placed)==num,cls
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
            assert not ue.SystemLibrary.line_trace_single(world,V(-500,end.y,165),end,
                ue.TraceTypeQuery.ECC_VISIBILITY,False,[a],ue.DrawDebugTrace.NONE,True)
    path((-25.8,0,0),(-8,0,0),(-3,0,.09))
    path((-25.8,0,0),(-25.8,-14,0),(-24,-19,0),(-20.5,-19,0))
    path((-25,0,0),(-25,13,0),(-21,13,0),(-21,21,0),(-5,21,0))
    path((-21,-19,0),(-17,-19,0),blocked=True)
    path((-21,-19,0),(-14.6,-19,0),half=34)
    path((-14.5,-19,0),(-14.5,-19,1.46),(-10.5,-19,1.46),
         (-10.5,-19,2.87),(-6.6,-19,2.87),(-4.3,-19,4.4),(-2,-19,2.87),(3.4,-19,2.87))
    # 48 cm to the wall, inside the two-capsule-radii wall search.
    # The hoist ends 90 cm away, outside the 60 cm auto-grab radius.
    path((3.5,-21.5,2.87),(5,-21.5,4.1),(10,-21.5,4.1),(12,-21.5,2.87),(16,-21.5,2.87))
    for i in range(23):
        x = 3.5+i*.4
        assert ue.SystemLibrary.line_trace_single(world,V(x,-21.5,4.9)*100,V(x,-22.18,4.9)*100,
            ue.TraceTypeQuery.ECC_VISIBILITY,False,[],ue.DrawDebugTrace.NONE,True),x
    path((4.2,-19,3.4),(5.4,-19,3.75),(7.2,-19,7.9),(12,-19,2.87))
    # Ballistic clearance at normal run speed with the current fast fall.
    gravity = 9.8*1.15
    peak_time = 6/gravity
    flight = peak_time*(1+1/math.sqrt(1.25))
    arc = []
    for j in range(31):
        t = flight*j/30
        h = 3*peak_time-.5*gravity*(t-peak_time)**2*(1 if t<peak_time else 1.25)
        arc.append((-6.78+5.2*t,-19,2.84+h))
    path(*arc)
    assert arc[-1][0]>-2.26
    for x in (-9,1,14):
        # The last half metre should be the anchor itself.
        start = V(x-3,-19,4.48)*100
        end = V(x,-18.93,8.04)*100
        assert not ue.SystemLibrary.line_trace_single(world,start,start+(end-start)*.82,
            ue.TraceTypeQuery.ECC_VISIBILITY,False,[],ue.DrawDebugTrace.NONE,True)
        assert ue.SystemLibrary.line_trace_single(world,start,end,ue.TraceTypeQuery.ECC_VISIBILITY,
            False,[],ue.DrawDebugTrace.NONE,True)
    path((25,-19,0),(25,-14,0),(-25,-14,0))
    for x in (-4.3,8):
        path((x,-21,0),(x,-14,0))
    path((10.09,-16,0),(10.09,-18,0),(10.09,-18,2.94),(12,-18,2.94))
    for x,z in [(-24,0),(-17,0),(-12,1.42),(-8,2.84),(-4,0),(1,2.84),(8,0),(13,2.84),(25,0)]:
        floor(x,-19,z)
    for i in range(16):
        floor(17.23+.46*i,-19,(16-i)*2.84/17)
    for x in range(-25,26):
        floor(x,-14,0)
    ue.log("TIDEWAKE VERIFIED spawn, altar, range, slide, ledges, hoist, wall lane, stairs and recovery")


def views(world):
    out = SRC.parent/"TidewakeReview"/"07-Vesper"
    out.mkdir(exist_ok=True,parents=True)
    actor = place(ue.SceneCapture2D,"Preview/Lens",(-17,0,1.7))
    c = actor.get_component_by_class(ue.SceneCaptureComponent2D)
    c.set_editor_property("capture_every_frame",False)
    c.set_editor_property("capture_on_movement",False)
    c.set_editor_property("capture_source",ue.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
    target = ue.RenderingLibrary.create_render_target2d(world,1920,1080,ue.TextureRenderTargetFormat.RTF_RGBA8)
    c.set_editor_property("texture_target",target)
    for label,p,yaw,pitch,fov in [
            ("Moonrise",(29,0,1.69),24,4,63),
            ("Promenade",(29,-8.1,1.66),37,5,79),
            ("Arrival",(-16.5,0,1.72),0,7,86),
            ("Chancel",(9,-6,2.3),151,13,82),
            ("Aqueduct",(-26,-16,1.54),-17,9,92),
            ("Courtyard",(25,1,12),-178,-18,81),
            ("Waterfront",(26,1,1.72),12,2,85),
            ("Gallery",(-8,18,1.64),13,3,79),
            ("Landing",(-25.8,0,1.64),0,7,92),
            ("Cloister",(-7,-3.24,1.83),26,8,87),
            ("Walk",(10,-12,5.85),-135,-12,92),
            ("Traverse",(-8,-18.4,4.5),-2,2,95)]:
        actor.set_actor_location_and_rotation(V(*p)*100,ue.Rotator(yaw=yaw,pitch=pitch),False,True)
        c.set_editor_property("fov_angle",float(fov))
        c.capture_scene()
        ue.RenderingLibrary.export_render_target(world,target,str(out),label+".png")
        ue.log("TIDEWAKE view "+label)
    actors.destroy_actor(actor)


def main():
    imports()
    mats = materials()
    mood = (3.8,2.04,(.28,.21,.35),(.83,.69,1.),.74)
    mel.set_material_instance_vector_parameter_value(mats["Heaven"],"Tint",ue.LinearColor(1.54,1.23,1.71,1))
    mel.update_material_instance(mats["Heaven"])
    assets.save_loaded_asset(mats["Heaven"])
    world = maps.new_blank_map(False)
    settings = world.get_world_settings() if hasattr(world,"get_world_settings") else world.k2_get_world_settings()
    settings.set_editor_property("default_game_mode",ue.PressureShipGameMode)
    assemble(mats)
    wayfinding(mats)
    interact()
    lights(mood)
    ue.get_editor_subsystem(ue.UnrealEditorSubsystem).set_level_viewport_camera_info(
        V(-2580,0,164),ue.Rotator(pitch=7,yaw=0))
    actors.select_nothing()
    verify(world)
    assert maps.save_map(world,MAP)
    maps.new_blank_map(False)
    saved = maps.load_map(MAP)
    verify(saved)
    views(saved)


main()
