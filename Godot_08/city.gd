extends Node3D
var p=CharacterBody3D.new()
var arm=SpringArm3D.new()
var cam=Camera3D.new()
var hud=Label.new()
var sun=DirectionalLight3D.new()
var loot=[]
var heat=[]
var foes=[]
var bag={"Дрова":3,"Зажигалка":1,"Патроны":24,"Вакцина":1,"Консервы":2,"Сигареты":0}
var hp=100.0
var warm=100.0
var food=100.0
var virus=0.0

var clock=0.0
var delay=0.0
var note=""
var timer=0.0
var inv=false
var legs=[]
func shape(n,s,pos):
 var c=CollisionShape3D.new()
 c.shape=BoxShape3D.new()
 c.shape.size=s
 n.add_child(c)
 c.position=pos
func box(n,pos,s,col,solid=false,ball=false):
 var m=MeshInstance3D.new()
 if ball:
  m.mesh=SphereMesh.new()
  m.mesh.radial_segments=32
  m.mesh.rings=16
  m.scale=s
 else:
  m.mesh=curved(s)
 var mat=StandardMaterial3D.new()
 mat.albedo_color=Color(col)
 if s.length()>.24: grain(mat,col)
 m.material_override=mat
 n.add_child(m)
 m.position=pos
 if solid:
  var b=StaticBody3D.new()
  n.add_child(b)
  shape(b,s,pos)
 return m
func label3(n,txt):
 var a=Label3D.new()
 n.add_child(a)
 a.position.y=1.3
 a.billboard=BaseMaterial3D.BILLBOARD_ENABLED
 a.text=txt
 a.font_size=42
 a.visibility_range_end=10
 return a
func human(n,hero):
 shape(n,Vector3(.66,1.9,.66),Vector3.UP*.95)
 box(n,Vector3.UP*1.1,Vector3(.71,.93,.49),"c45b29" if hero else "654640",false,true)
 if not hero:
  box(n,Vector3(0,1.42,0),Vector3(.6,.25,.53),"3b524e",false,true)
  box(n,Vector3(0,1.86,0),Vector3(.52,.27,.54),"343940",false,true)
  for side in [-1,1]:
   box(n,Vector3(.16*side,.12,-.06),Vector3(.27,.2,.4),"29242a",false,true)
   box(n,Vector3(.37*side,1.28,-.77),Vector3(.19,.18,.22),"809777",false,true)
 box(n,Vector3.UP*1.69,Vector3(.49,.49,.48),"263649" if hero else "77936b",false,true)
 for i in [-1,1]:
  var l=box(n,Vector3(i*.17,.36,0),Vector3(.27,.72,.32),"233142")
  if hero: legs.append(l)
  box(n,Vector3(i*.39,1.28,-.35),Vector3(.19,.21,.8),"383f46")
 if hero:
  box(n,Vector3(0,1.14,.28),Vector3(.55,.65,.25),"374e4c")
  box(n,Vector3(.36,1.36,-.87),Vector3(.15,.16,1.23),"121924")
  box(n,Vector3(0,1.51,0),Vector3(.55,.14,.53),"f7ab44")
 else:
  box(n,Vector3(0,1.72,-.25),Vector3(.18,.044,.035),"541928",false,true)
  for side in [-1,1]: box(n,Vector3(side*.096,1.76,-.22),Vector3(.055,.041,.046),"ffb331",false,true)
func enemy(pos,k):
 var n=CharacterBody3D.new()
 add_child(n)
 n.position=pos
 if k==0: walker(n)
 else:
  shape(n,Vector3(1,2,1),Vector3.UP)
  for j in 3: box(n,Vector3.UP*(.61+j*.63),Vector3.ONE*(1.26-j*.27),"e8faff",false,true)
  for i in [-1,1]: box(n,Vector3(i*.14,1.93,-.33),Vector3.ONE*.1,"ba1717")
  box(n,Vector3(0,1.82,-.44),Vector3(.09,.09,.38),"ff7722")
  box(n,Vector3.UP*2.26,Vector3(.71,.2,.71),"222633",false,true)
  box(n,Vector3.UP*1.53,Vector3(.83,.19,.83),"a53930",false,true)
  if k==2:
   box(n,Vector3(.38,1.52,-.65),Vector3(.16,.18,1.9),"191b23")
   label3(n,"СНАЙПЕР").position.y=2.8
 foes.append([n,k,100,1.5])
func hearth(pos,stove):
 var n=Node3D.new()
 add_child(n)
 n.position=pos
 if stove:
  box(n,Vector3.UP*.5,Vector3(1,1,.9),"333942",true)
  box(n,Vector3.UP*1.7,Vector3(.25,1.6,.25),"414756")
 else:
  for i in 5: box(n,Vector3.UP*.12,Vector3(.16,.2,1.1),"653729").rotation.y=i*.65
 var flame=box(n,Vector3(0,.52,.46 if stove else 0),Vector3(.56,.71,.45),"ff8215",false,true)
 flame.material_override.emission_enabled=true
 flame.material_override.emission=Color("ff750e")
 var light=OmniLight3D.new()
 n.add_child(light)
 light.position=Vector3(0,1,1)
 light.light_color=Color("ff8a36")
 light.omni_range=7
 light.light_energy=5
 heat.append([n,50.0,flame,light,label3(n,""),"Печь" if stove else "Костёр"])
func _ready():
 prepare_walker()
 randomize()
 Input.mouse_mode=Input.MOUSE_MODE_CAPTURED
 add_child(p)
 human(p,true)
 p.add_child(arm)
 for part in p.get_children():
  if part is MeshInstance3D: part.hide()
 arm.position=Vector3(0,1.7,0)
 arm.rotation.x=-.05
 arm.spring_length=0
 arm.add_excluded_object(p.get_rid())
 arm.add_child(cam)
 setup_gun()
 manual_setup()
 cam.current=true
 var env=Environment.new()
 env.background_mode=Environment.BG_COLOR
 env.background_color=Color("80c6e5")
 env.ambient_light_source=Environment.AMBIENT_SOURCE_COLOR
 env.ambient_light_color=Color("cadff8")
 sun.light_color=Color("ffebc9")
 sun.shadow_blur=2.2
 env.ambient_light_energy=.55
 env.fog_enabled=true
 env.fog_density=.013
 env.fog_light_color=Color("add2dd")
 cam.environment=env
 add_child(sun)
 sun.rotation=Vector3(-.56,-.72,0)
 sun.shadow_enabled=true
 box(self,Vector3(0,-.2,0),Vector3(124,.4,124),"dae7ef",true)
 for i in [-1,1]:
  box(self,Vector3(61*i,2,0),Vector3(1,4,123),"576777",true)
  box(self,Vector3(0,2,61*i),Vector3(123,4,1),"576777",true)
 for i in range(-2,3):
  box(self,Vector3(i*24,.005,0),Vector3(9,.01,122),"8595a3")
  box(self,Vector3(0,.012,i*24),Vector3(122,.01,9),"8595a3")
  for j in range(-2,3):
   for k in [-8,-4,4,8]: box(self,Vector3(i*24,.03,j*24+k),Vector3(.15,.01,2),"edf0dc")
   if i!=0 or j!=0:
    enemy(Vector3(i*24,0,j*24),2 if i==0 and j==-2 else (1 if (i+j)%3==0 else 0))
   if i==2 or j==2: continue
   var base=Vector3(i*24+12,0,j*24+12)
   var h=randi_range(2,5)*3
   shop(base,h,posmod(i+j,4))
   var car=base+Vector3(-9,.55,2)
   box(self,car,Vector3(1.9,1,4),"804639",true)
   box(self,car+Vector3.UP*.53,Vector3(1.9,1.36,3.2),"324d59",true,true)
   for side in [-1,1]:
    for z in [-1.22,1.22]:
     box(self,car+Vector3(side*.93,-.21,z),Vector3(.36,.76,.76),"18222d",false,true)
    box(self,car+Vector3(side*.64,.21,2.02),Vector3(.44,.19,.08),"a3332d")
   box(self,car+Vector3.UP*1.1,Vector3(1.8,.12,2.5),"effaff")
 for i in 110:
  var k=bag.keys()[i%5]
  var pos=Vector3(randi_range(-2,2)*24+randf_range(-3,3),.28,randf_range(-56,56))
  if i<5: pos=Vector3(i-2,.28,-3)
  var obj=box(self,pos,Vector3(.49,.5,.5),["996442","ffe14a","395137","38bfc2","cf4434"][i%5])
  if i%5==0:
   obj.scale=Vector3(1,.38,.38)
   for j in [-1,1]: rod(obj,Vector3(.12*j,.3,0),.11,.68,"895930").rotation.x=0
  elif i%5==1: obj.scale=Vector3(.32,.68,.22)
  elif i%5==2:
   obj.scale=Vector3(1,.53,.74)
   box(obj,Vector3.UP*.1,Vector3(.506,.042,.506),"c39258")
  else:
   var cyl=CylinderMesh.new()
   cyl.top_radius=.105 if i%5==3 else .18
   cyl.bottom_radius=cyl.top_radius
   cyl.height=.42
   obj.mesh=cyl
   box(obj,Vector3.UP*.21,Vector3(cyl.top_radius*2,.055,cyl.top_radius*2),"b6c6c7",false,true)
  label3(obj,k).position.y=.56
  loot.append([obj,k])
 atmosphere()
 district()
 winter_detail()
 config.load("user://minus37.cfg")
 if randf()<.008: spawn_snowball()
 enemy(Vector3(1,0,-13),0)
 noise_at(Vector3.ZERO,14)
 arms()
 pause_setup()
 add_child(hud)
 hud.position=Vector2(22,18)
 hud.add_theme_font_size_override("font_size",19)
 hud.add_theme_constant_override("outline_size",6)
 var cross=Label.new()
 add_child(cross)
 cross.text="+"
 cross.set_anchors_preset(Control.PRESET_CENTER)
 cross.position-=Vector2(5,12)
 cross.add_theme_constant_override("outline_size",4)
func say(s):
 note=s
 timer=2
func near(list):
 var d=2.6
 var best=[]
 for a in list:
  var r=p.position.distance_to(a[0].position)
  if r<d:
   d=r
   best=a
 return best
func ray(a,b,exclude):
 return get_world_3d().direct_space_state.intersect_ray(PhysicsRayQueryParameters3D.create(a,b,1,[exclude.get_rid()]))
var gun=Node3D.new()
var hinge=Node3D.new()
var shells=[]
var hammers=[]
var rounds=[1,1]
var cocked=[true,true]
var selected=0
var opened=false
var busy=false
var kick=0.0
var aim=0.0
var noises=[]
func rod(parent,pos,r,length,col):
 var m=MeshInstance3D.new()
 m.mesh=CylinderMesh.new()
 m.mesh.top_radius=r
 m.mesh.bottom_radius=r
 m.mesh.height=length
 var mat=StandardMaterial3D.new()
 mat.albedo_color=Color(col)
 mat.metallic=.55
 mat.roughness=.32
 m.material_override=mat
 parent.add_child(m)
 m.position=pos
 m.rotation.x=PI/2
 return m
func setup_gun():
 rounds=[1,1]
 cocked=[true,true]
 selected=0
 opened=false
 gun.name="DoubleBarrel1881"
 cam.add_child(gun)
 gun.show()
 cam.near=.018
 gun.position=Vector3(.173,-.158,-.305)
 gun.add_child(hinge)
 hinge.position=Vector3(0,0,-.05)
 box(gun,Vector3(0,-.032,.137),Vector3(.073,.092,.32),"70391d",false,true)
 box(gun,Vector3(0,-.013,.018),Vector3(.108,.061,.126),"96764c")
 box(gun,Vector3(0,.019,.018),Vector3(.017,.009,.13),"2a3036")
 box(hinge,Vector3(0,-.01,-.245),Vector3(.102,.075,.41),"864422",false,true)
 for i in 2:
  var x=(i*2-1)*.027
  rod(hinge,Vector3(x,.022,-.313),.024,.71,"526375")
  rod(hinge,Vector3(x,.022,.042),.017,.003,"090d12")
  rod(hinge,Vector3(x,.022,-.652),.025,.022,"222831")
  rod(hinge,Vector3(x,.022,-.058),.025,.011,"cb9953")
  var shell=rod(hinge,Vector3(x,.022,.012),.015,.064,"ab281f")
  rod(shell,Vector3(0,.029,0),.016,.009,"edb555").rotation.x=0
  shells.append(shell)
  var hammer=box(gun,Vector3(x*1.6,.026,.057),Vector3(.012,.049,.016),"463f36")
  hammer.rotation.x=.72
  hammers.append(hammer)
 box(hinge,Vector3(0,.04,-.31),Vector3(.01,.008,.7),"232933")
 box(hinge,Vector3(0,.048,-.65),Vector3.ONE*.009,"ffcf69",false,true)
 box(hinge,Vector3(-.018,-.044,-.235),Vector3(.115,.1,.152),"352f2d",false,true)
 for mode in 3:
  var wav=AudioStreamWAV.new()
  wav.format=AudioStreamWAV.FORMAT_16_BITS
  wav.mix_rate=22050
  var bytes=PackedByteArray()
  var count=[11600,1800,3900][mode]
  bytes.resize(count*2)
  var low=0.0
  for i in count:
   var sec=i/22050.0
   low=lerp(low,randf_range(-1,1),.26)
   var v=(low*1.6+sin(sec*370)*.35)*exp(-10*sec) if mode==0 else (low+sin(sec*5100)*.24)*exp(-48*sec)
   if mode==2 and sec>.09: v+=low*exp(-42*(sec-.09))
   bytes.encode_s16(i*2,int(clamp(v,-1,1)*23000))
  wav.data=bytes
  noises.append(wav)
func sound(i):
 var a=AudioStreamPlayer.new()
 add_child(a)
 a.stream=noises[i]
 a.finished.connect(a.queue_free)
 a.play()
var hand=0
var held=false
var pressed={}
var indicator=Label.new()
var glove=Node3D.new()
func manual_setup():
 add_child(indicator)
 indicator.set_anchors_preset(Control.PRESET_CENTER_BOTTOM)
 indicator.position=Vector2(280,608)
 indicator.size=Vector2(720,100)
 indicator.horizontal_alignment=HORIZONTAL_ALIGNMENT_CENTER
 indicator.add_theme_font_size_override("font_size",19)
 indicator.add_theme_constant_override("outline_size",6)
 cam.add_child(glove)
 box(glove,Vector3.ZERO,Vector3(.09,.08,.14),"433528",false,true)
 rod(glove,Vector3(0,.044,-.035),.015,.065,"c23c25")
 rod(glove,Vector3(0,.044,-.004),.016,.009,"e1ac58")
 glove.hide()
func ready_barrel(i):
 return not opened and not busy and rounds[i]==1 and cocked[i]
func choose():
 if not ready_barrel(selected) and ready_barrel(1-selected): selected=1-selected
func manual_ui():
 glove.visible=held and hp>0
 glove.position=Vector3(-.16 if hand==0 else .26,-.145,-.31)
 var tip="F нажать — открыть     •     F удерживать — взвести"
 if opened:
  tip="Удерживать Z / R — вставить слева / справа"
 if inv: tip="ПАТРОНЫ     Пробел — "+("убрать патрон" if held else "взять один")+"    Tab — закрыть"
 if busy: tip="Подождите завершения движения"
 var progress=""
 for key in pressed:
  progress="   %d%%"%int(min(100,(clock-pressed[key])*100/.36))
 indicator.text="%s     %s\n%s%s\n%s рука • %s    X сменить руку    Tab карманы"%["━━━" if ready_barrel(0) else "┄┄┄","━━━" if ready_barrel(1) else "┄┄┄",tip,progress,"Левая" if hand==0 else "Правая","патрон" if held else "свободна"]
 if opened and not inv: indicator.text+="    F закрыть"
func pocket():
 if held:
  held=false
  bag["Патроны"]+=1
 elif bag["Патроны"]>0:
  held=true
  bag["Патроны"]-=1
 else: say("Нет патронов")
func toggle():
 if delay>0: return
 busy=true
 opened=not opened
 sound(2)
 var tw=hinge.create_tween()
 tw.tween_property(hinge,"rotation:x",-.72 if opened else 0.0,.29)
 await tw.finished
 for i in 2:
  shells[i].visible=opened and rounds[i]!=0
  if opened and rounds[i]==2: eject_spent(i)
 busy=false
 choose()
func operate(key,long_press):
 if busy or inv or hp<=0: return
 if key==KEY_F:
  if not long_press: toggle()
  elif not opened: cock()
  else: say("Коротко F — закрыть")
  return
 if not opened:
  say("Коротко F — открыть")
  return
 var i=0 if key==KEY_Z else 1
 if hand!=i:
  say("X — сменить рабочую руку")
  return
 if rounds[i]==2: return
 elif rounds[i]==1: say("Патрон уже внутри")
 elif not held: say("Tab → Пробел → Tab — взять патрон")
 elif not long_press: say("Удерживайте клавишу 0,36 с")
 else:
  busy=true
  held=false
  rounds[i]=1
  shells[i].visible=true
  shells[i].position.z=.154
  var tw=shells[i].create_tween()
  tw.tween_property(shells[i],"position:z",.012,.32)
  await tw.finished
  sound(1)
  busy=false
func cock():
 if held:
  say("Уберите патрон в карман")
  return
 busy=true
 for i in 2:
  if not cocked[i] and rounds[i]==1:
   sound(1)
   var tw=hammers[i].create_tween()
   tw.tween_property(hammers[i],"rotation:x",.72,.19)
   await tw.finished
   cocked[i]=true
 busy=false
 choose()
func status(i):
 if rounds[i]==0: return "пусто"
 if rounds[i]==2: return "гильза"
 return "готов" if cocked[i] else "держать F"
func pose(dt,moving):
 var ads=Input.is_mouse_button_pressed(MOUSE_BUTTON_RIGHT) and not opened and not busy
 aim=move_toward(aim,float(ads),dt*6)
 cam.rotation.x=kick*.056
 cam.rotation.z=kick*.009+sin(clock*6)*craving*.00008
 cam.fov=75-20*aim
 kick=move_toward(kick,0,dt*4.5)
 gun.position=Vector3(.173,-.158,-.305).lerp(Vector3(0,-.054,-.32),aim)
 gun.position.y+=sin(clock*10)*moving*.008*(1-aim)
 gun.position.z+=kick*.071
 gun.rotation.x=kick*.18+.045*(1-aim)
 gun.rotation.y= .235*(1-aim)
func shoot():
 if delay>0 or busy or opened or inv or held: return
 choose()
 var i=selected
 if rounds[i]!=1 or not cocked[i]:
  sound(1)
  say("F открыть • удерживать F для взведения")
  return
 rounds[i]=2
 cocked[i]=false
 hammers[i].rotation.x=-.44
 selected=1-i
 delay=.28
 kick=1
 sound(0)
 var origin=cam.global_position
 var muzzle=hinge.to_global(Vector3((i*2-1)*.027,.022,-.67))
 var wall=ray(origin,muzzle,p)
 if wall: muzzle=origin.lerp(wall.position,.8)
 noise_at(p.position,52)
 blast(muzzle)
 var damage={}
 var points={}
 for j in 9:
  var angle=j*2.4
  var spread=sqrt(j/8.0)*.052
  var dir=cam.global_basis*Vector3(cos(angle)*spread,sin(angle)*spread,-1).normalized()
  var hit=ray(origin,origin+dir*65,p)
  var target=hit.get("position",origin+dir*65)
  if j<3: tracer(muzzle,target,false)
  if hit:
   var obj=hit.collider
   points[obj]=hit.position
   damage[obj]=damage.get(obj,0)+int(24*clamp(1-origin.distance_to(target)/55,.34,1))
 for a in foes.duplicate():
  if damage.has(a[0]):
   if a[1]<3: injury(a[0],points[a[0]])
   else: snow_burst(points[a[0]])
   a[2]-=damage[a[0]]
   say("Попадание")
   if a[2]<=0:
    foes.erase(a)
    if a[1]>=3:
     a[0].queue_free()
     if a[1]==4: unlock_boss()
    else:
     fall(a[0])
     say("Цель уничтожена")
func _input(e):
 if hp>0 and e is InputEventMouseMotion and Input.mouse_mode==Input.MOUSE_MODE_CAPTURED:
  p.rotate_y(-e.relative.x*sensitivity)
  arm.rotation.x=clamp(arm.rotation.x-e.relative.y*sensitivity,-1.1,.65)
 if e is InputEventMouseButton and e.pressed:
  if Input.mouse_mode!=Input.MOUSE_MODE_CAPTURED: Input.mouse_mode=Input.MOUSE_MODE_CAPTURED
  elif e.button_index==MOUSE_BUTTON_LEFT and hp>0: shoot()
 if hp>0 and e is InputEventKey and not e.echo and e.physical_keycode in [KEY_F,KEY_R,KEY_Z]:
  var key=e.physical_keycode
  if e.pressed:
   if not inv and not busy: pressed[key]=clock
  elif pressed.has(key):
   var long_press=clock-pressed[key]>=.36
   pressed.erase(key)
   operate(key,long_press)
  return
 if not (e is InputEventKey and e.pressed and not e.echo): return
 if hp<=0:
  if e.physical_keycode==KEY_R: get_tree().reload_current_scene()
  return
 if busy: return
 if inv and e.physical_keycode==KEY_SPACE:
  pocket()
  return
 match e.physical_keycode:
  KEY_ESCAPE: pass
  KEY_TAB:
   pressed.clear()
   inv=not inv
  KEY_E:
   var a=near(loot)
   if a:
    var count=5 if a[1]=="Сигареты" else 8 if a[1]=="Патроны" else (3 if a[1]=="Дрова" else 1)
    bag[a[1]]+=count
    say("+%d %s"%[count,a[1]])
    loot.erase(a)
    grab(a[0])
  KEY_G:
   var a=near(heat)
   var cost=1 if a else 3
   if bag["Дрова"]<cost or bag["Зажигалка"]<1:
    say("Нужны дрова и зажигалка")
    return
   if a: a[1]+=40
   else:
    var pos=p.position-p.basis.z*1.6
    if not ray(p.position+Vector3.UP,pos+Vector3.UP,p).is_empty(): return
    hearth(pos,false)
   bag["Дрова"]-=cost
  KEY_X: hand=1-hand
  KEY_V:
   if bag["Вакцина"]>0 and virus>0:
    bag["Вакцина"]-=1
    virus=0
  KEY_C: smoke()
  KEY_Q:
   if bag["Консервы"]>0 and food<100:
    bag["Консервы"]-=1
    food=min(100,food+45)
    hp=min(100,hp+20)
func _physics_process(dt):
 if hp<=0:
  if not dead:
   dead=true
   indicator.hide()
   glove.hide()
   gun.hide()
   arm.spring_length=4
   for part in p.get_children():
    if part is MeshInstance3D: part.show()
   fall(p)
  hud.text="Вы погибли   /   R — начать заново"
  return
 clock+=dt
 weather.visible=not indoors(p.position)
 habit_tick()
 for key in pressed.keys():
  if clock-pressed[key]>=.36:
   pressed.erase(key)
   operate(key,true)
 manual_ui()
 timer-=dt
 delay-=dt
 var day=.5+.5*cos(clock*.035)
 sun.light_energy=.08+day*1.45
 sun.light_color=Color("97beff").lerp(Color("ffd8ad"),day)
 cam.environment.fog_light_color=Color("334363").lerp(Color("c3d6e0"),day)
 cam.environment.ambient_light_energy=.18+.4*day
 cam.environment.fog_light_energy=.19+.81*day
 cam.environment.background_energy_multiplier=.19+.81*day
 var move=Vector3(int(Input.is_physical_key_pressed(KEY_D))-int(Input.is_physical_key_pressed(KEY_A)),0,int(Input.is_physical_key_pressed(KEY_S))-int(Input.is_physical_key_pressed(KEY_W)))
 var crouch=Input.is_physical_key_pressed(KEY_CTRL)
 arm.position.y=lerpf(arm.position.y,1.05 if crouch else 1.7,minf(dt*10,1))
 var collider=p.get_child(0) as CollisionShape3D
 collider.shape.size.y=1.2 if crouch else 1.9
 collider.position.y=collider.shape.size.y*.5
 p.velocity=p.basis*move.normalized()*(2.2 if crouch else (7 if Input.is_physical_key_pressed(KEY_SHIFT) else 4.5))*(1.0-frost*.005)
 p.move_and_slide()
 if move.length()>0 and clock>=step_time:
  var sprint=p.velocity.length()>5
  noise_at(p.position,2.5 if crouch else (27 if sprint else 8))
  step_time=clock+(.31 if sprint else .51)
 pose(dt,move.normalized().length())
 legs[0].rotation.x=sin(clock*11)*.45*move.normalized().length()
 legs[1].rotation.x=-legs[0].rotation.x
 var hot=false
 for a in heat:
  a[1]=max(0,a[1]-dt)
  a[2].visible=a[1]>0
  a[3].visible=a[1]>0
  a[4].text="%s • %d с"%[a[5],ceil(a[1])]
  if a[1]>0 and p.position.distance_to(a[0].position)<4: hot=true
 frost=maxf(0,frost-dt*(13 if hot else .3))
 frost_overlay.color=Color(.55,.78,1.0,frost*.002)
 warm=clamp(warm+dt*(9 if hot else -1.1+.65*day),0,100)
 food=max(0,food-dt*.32)
 if virus>0: virus=min(100,virus+dt*.65)
 if warm<=0 or food<=0 or virus>=100: hp-=dt*5
 for a in foes:
  var n=a[0]
  var d=n.position.distance_to(p.position)
  a[3]-=dt
  if a[1]>=3:
   boss_tick(a,dt,d)
   continue
  if d<.01: continue
  if a[1]==0:
   if not zombie(n,d,dt): continue
  else:
   if d>(38 if a[1]==2 else 20): continue
   n.look_at(p.position)
  if d>1.65 and a[1]!=2:
   n.velocity=-n.basis.z*(1.55 if a[1]==0 else 2.1)
   n.move_and_slide()
  elif a[3]<=0:
   var hit=ray(n.position+Vector3.UP*1.5,p.position+Vector3.UP,n)
   if hit.get("collider")==p:
    hp-=12
    hurt(a[1]==0)
    if a[1]==0:
     bite(n)
     virus=min(100,virus+12)
    elif a[1]==2:
     tracer(n.to_global(Vector3(.38,1.52,-1.6)),hit.position,true)
    say(["Укус! V — вакцина","Атака снеговика","Снайпер! Укройтесь"][a[1]])
    a[3]=5 if a[1]==2 else 1.5
 var item=near(loot)
 var hint="E • "+item[1] if item else ""
 if near(heat): hint+="   G • подбросить дрова"
 hud.text="MINUS 37  /  0.8   •   Esc меню    /    %s    •    Двустволка 1881   %s   •   запас %d\nЗдоровье %d   Тепло %d   Сытость %d   Вирус %d%%\n%s\n%s"%["День" if day>.4 else "Ночь",("Открыто" if opened else "Закрыто"),bag["Патроны"],hp,warm,food,virus,hint,note if timer>0 else ""]
 hud.text+="\n%s Л %s     %s П %s"%[">" if selected==0 else "",status(0),">" if selected==1 else "",status(1)]
 hud.text+="\nОбморожение %d%%"%frost
 if config.get_value("achievements","snow_giant",false): hud.text+="   •   Ачивка: Белая смерть"
 if dependent: hud.text+="\nТяга  %d%%"%craving
 if inv:
  hud.text+="\nC — курить с закрытым рюкзаком"
  for k in bag: hud.text+="\n%s   %d"%[k,bag[k]]
 if clock<22 or inv: hud.text+="\nWASD • ходьба    Shift • бег    Ctrl • присесть    Tab • рюкзак\nЛКМ • огонь    ПКМ • прицел    E • взять\nG • костёр (3 дрова) / печь    Q • еда    V • вакцина"

var shade=ColorRect.new()
var dead=false
func body(n):
 var rig=Node3D.new()
 n.add_child(rig)
 for child in n.get_children():
  if child is MeshInstance3D or child.name=="Walker": child.reparent(rig)
 return rig

func fall(n):
 if n.has_meta("motion"): n.get_meta("motion").pause()
 var rig=body(n)
 n.collision_layer=0
 n.collision_mask=0
 var tw=rig.create_tween().set_parallel()
 tw.tween_property(rig,"rotation:x",1.56,.62).set_trans(Tween.TRANS_QUAD).set_ease(Tween.EASE_IN)
 tw.tween_property(rig,"position:y",.33,.62)
 if n!=p:
  tw.chain().tween_callback(n.queue_free).set_delay(4)
 else:
  tw.tween_property(arm,"rotation:x",-.34,.55)

func bite(n):
 if n.has_node("Walker"):
  var body_mesh=n.get_node("Walker")
  var strike=body_mesh.create_tween()
  strike.tween_property(body_mesh,"position:z",-.63,.15)
  strike.tween_property(body_mesh,"position:z",0,.43)
 for m in n.get_children():
  if m is MeshInstance3D and m.position.y>1.2:
   var home=m.position
   var tw=m.create_tween()
   tw.tween_property(m,"position",home+Vector3(0,-.17,-.65),.14)
   tw.tween_property(m,"position",home,.32)
 shade.color=Color(.85,.055,.025,.42)
 var pulse=shade.create_tween()
 pulse.tween_property(shade,"color",Color(.42,.82,.16,.22),.19)
 pulse.tween_property(shade,"color",Color.TRANSPARENT,.65)

func tracer(start,end,sniper):
 var col="ff4b32" if sniper else "ffcf66"
 var flash=OmniLight3D.new()
 add_child(flash)
 flash.position=start
 flash.light_color=Color(col)
 flash.light_energy=6
 flash.omni_range=4
 var tw=flash.create_tween()
 tw.tween_property(flash,"light_energy",0,.12)
 tw.tween_callback(flash.queue_free)
 var length=start.distance_to(end)
 if length<.05: return
 var dir=(end-start).normalized()
 var size=min(length*.35,1.8 if sniper else .86)
 var beam=box(self,start+dir*size*.5,Vector3(.033,.033,size) if sniper else Vector3(.016,.016,size),col)
 beam.material_override.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
 beam.look_at(end,Vector3.RIGHT if abs(dir.y)>.99 else Vector3.UP)
 var fly=beam.create_tween()
 fly.tween_property(beam,"position",end-dir*size*.5,clamp(length/205,.064,.24))
 fly.tween_callback(beam.queue_free)

func atmosphere():
 get_viewport().msaa_3d=Viewport.MSAA_4X
 cam.environment.tonemap_mode=Environment.TONE_MAPPER_FILMIC
 cam.environment.tonemap_white=4
 weather=CPUParticles3D.new()
 weather.amount=1250
 weather.lifetime=6
 weather.emission_shape=CPUParticles3D.EMISSION_SHAPE_BOX
 weather.emission_box_extents=Vector3(13,2,13)
 weather.direction=Vector3(.32,-1,.12)
 weather.spread=12
 weather.initial_velocity_min=1.6
 weather.initial_velocity_max=2.3
 weather.gravity=Vector3(0,-.15,0)
 weather.mesh=SphereMesh.new()
 weather.mesh.radius=.015
 weather.mesh.height=.03
 weather.mesh.radial_segments=6
 weather.mesh.rings=3
 weather.preprocess=5
 p.add_child(weather)
 weather.position.y=9
 add_child(shade)
 shade.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
 shade.mouse_filter=Control.MOUSE_FILTER_IGNORE
 shade.color=Color.TRANSPARENT
 for i in range(-2,3):
  for j in range(-2,3):
   var at=Vector3(i*24+3.9,0,j*24-4)
   box(self,at+Vector3.UP*2.7,Vector3(.14,5.4,.14),"354252",true)
   box(self,at+Vector3(-.72,5.36,0),Vector3(1.55,.14,.18),"364756")
   var bulb=box(self,at+Vector3(-1.35,5.2,0),Vector3(.64,.16,.36),"ffe1a3")
   bulb.material_override.emission_enabled=true
   bulb.material_override.emission=Color("ffcc80")
   var lamp=OmniLight3D.new()
   add_child(lamp)
   lamp.position=bulb.position-Vector3.UP*.38
   lamp.light_color=Color("ffbd72")
   lamp.omni_range=8
   lamp.light_energy=3
   lamp.distance_fade_enabled=true
   lamp.distance_fade_begin=27
   for side in [-1,1]:
    box(self,at+Vector3(-3.9+side*4.65,.09,-8),Vector3(.36,.2,15),"bbcbd4")
    for k in 4:
     box(self,at+Vector3(-3.9+side*4,.08,-k*4),Vector3(1.3,.52,3.8),"d3e2ef",false,true)

func blast(pos):
 var fire=box(self,pos,Vector3(.126,.12,.19),"ffde88",false,true)
 fire.material_override.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
 var fade=fire.create_tween()
 fade.tween_property(fire,"scale",Vector3.ONE*.002,.07)
 fade.tween_callback(fire.queue_free)
 for j in 5:
  var puff=box(self,pos,Vector3.ONE*.042,"dfdfd4",false,true)
  puff.material_override.transparency=BaseMaterial3D.TRANSPARENCY_ALPHA
  puff.transparency=.57
  var tw=puff.create_tween().set_parallel()
  tw.tween_property(puff,"position",pos+cam.global_basis*Vector3(randf_range(-.24,.24),randf_range(.15,.55),-randf_range(.35,.91)),.58)
  tw.tween_property(puff,"scale",Vector3.ONE*.23,.57)
  tw.tween_property(puff,"transparency",1.0,.58)
  tw.chain().tween_callback(puff.queue_free)

func eject_spent(i):
  rounds[i]=0
  sound(1)
  var hull=shells[i].duplicate()
  add_child(hull)
  hull.global_transform=shells[i].global_transform
  shells[i].hide()
  hull.create_tween().tween_property(hull,"rotation:x",7.5,.57)
  var eject=hull.create_tween()
  eject.tween_property(hull,"position",hull.position+p.basis*Vector3(-.26 if i==0 else .22,.19,-.13),.17)
  eject.tween_property(hull,"position:y",.05,.42)
  eject.tween_callback(hull.queue_free)

class PauseOverlay extends CanvasLayer:
 func _input(e):
  if e is InputEventKey and e.pressed and not e.echo and e.physical_keycode==KEY_ESCAPE:
   get_viewport().set_input_as_handled()
   get_parent().pause_game(not visible)

var overlay=PauseOverlay.new()
var sensitivity=.003
var config=ConfigFile.new()
var volume_slider
func pause_game(flag):
 pressed.clear()
 overlay.visible=flag
 get_tree().paused=flag
 Input.mouse_mode=Input.MOUSE_MODE_VISIBLE if flag else Input.MOUSE_MODE_CAPTURED
func option(panel,title,key,initial,low,high):
 var caption=Label.new()
 panel.add_child(caption)
 var slide=HSlider.new()
 panel.add_child(slide)
 slide.min_value=low
 slide.max_value=high
 slide.custom_minimum_size=Vector2(350,26)
 var update=func(v):
  caption.text=title+"     "+str(int(v))+" %"
  if key=="volume":
   AudioServer.set_bus_mute(0,v==0)
   AudioServer.set_bus_volume_db(0,linear_to_db(max(.001,v*.01)))
  else: sensitivity=.00003*v
  config.set_value("options",key,v)
  config.save("user://minus37.cfg")
 slide.value=config.get_value("options",key,initial)
 update.call(slide.value)
 slide.value_changed.connect(update)
 return slide
func pause_setup():
 config.load("user://minus37.cfg")
 overlay.process_mode=Node.PROCESS_MODE_ALWAYS
 overlay.layer=30
 add_child(overlay)
 var bg=ColorRect.new()
 overlay.add_child(bg)
 bg.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
 bg.color=Color("081723e8")
 var center=CenterContainer.new()
 bg.add_child(center)
 center.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
 var panel=VBoxContainer.new()
 center.add_child(panel)
 panel.add_theme_constant_override("separation",16)
 var title=Label.new()
 panel.add_child(title)
 title.text="MINUS 37  /  0.8   •   Esc меню    /    ПАУЗА"
 title.add_theme_font_size_override("font_size",30)
 title.modulate=Color("ffcc83")
 volume_slider=option(panel,"Общая громкость","volume",65,0,100)
 option(panel,"Чувствительность мыши","mouse",100,15,200)
 for txt in ["Продолжить    Esc","Выйти из игры"]:
  var btn=Button.new()
  panel.add_child(btn)
  btn.text=txt
  btn.custom_minimum_size.y=46
  if txt.begins_with("П"): btn.pressed.connect(pause_game.bind(false))
  else: btn.pressed.connect(get_tree().quit)
 overlay.hide()

var meshes={}
var textures={}
func curved(s):
 if meshes.has(s): return meshes[s]
 var st=SurfaceTool.new()
 st.begin(Mesh.PRIMITIVE_TRIANGLES)
 var h=s*.5
 var r=min(.56,min(h.x,min(h.y,h.z))*.68)
 var core=h-Vector3.ONE*r
 for axis in 3:
  var u=(axis+1)%3
  var v=(axis+2)%3
  var xx=[-h[u],-core[u],core[u],h[u]]
  var yy=[-h[v],-core[v],core[v],h[v]]
  for signum in [-1,1]:
   for i in 3:
    for j in 3:
     for b in ([0,2,1,1,2,3] if signum==1 else [0,1,2,1,3,2]):
      var pos=Vector3.ZERO
      pos[axis]=signum*h[axis]
      pos[u]=xx[i+b%2]
      pos[v]=yy[j+(b>>1)]
      var base=pos.clamp(-core,core)
      var norm=(pos-base).normalized()
      st.set_normal(norm)
      st.set_uv(Vector2(pos[u],pos[v]))
      st.add_vertex(base+norm*r)
 st.index()
 meshes[s]=st.commit()
 return meshes[s]
func grain(mat,col):
 var wood=col in ["864422","70391d","996442","653729"]
 var snow=col in ["effaff","dae7ef","e8faff","d3e2ef","f2fcff"]
 var kind=2 if wood else (1 if snow else 0)
 if not textures.has(kind):
  var gen=FastNoiseLite.new()
  gen.frequency=[.046,.075,.025][kind]
  gen.fractal_octaves=5
  var img=gen.get_seamless_image(512,512)
  img.convert(Image.FORMAT_RGBA8)
  for y in 512:
   for x in 512:
    var tone=lerp([.65,.84,.42][kind],1.0,img.get_pixel(x,y).r)
    img.set_pixel(x,y,Color(tone,tone,tone))
  img.generate_mipmaps()
  textures[kind]=ImageTexture.create_from_image(img)
 mat.albedo_texture=textures[kind]
 mat.normal_enabled=true
 if not normal_textures.has(kind):
  var bump=textures[kind].get_image()
  bump.bump_map_to_normal_map(2.0 if snow else 4.0)
  bump.generate_mipmaps()
  normal_textures[kind]=ImageTexture.create_from_image(bump)
 mat.normal_texture=normal_textures[kind]
 mat.normal_scale=.45 if snow else .75
 mat.uv1_triplanar=true
 mat.uv1_scale=Vector3(3,5,.65) if wood else Vector3.ONE*(.45 if snow else .7)
 mat.roughness=.92 if not wood else .53

var step_time=0.0
func noise_at(pos,radius):
 for a in foes:
  if a[1]!=0: continue
  var n=a[0]
  if n.position.distance_to(pos)>radius: continue
  n.set_meta("heard",pos)
  n.set_meta("until",clock+clamp(radius*.58,4,36))
func zombie(n,d,dt):
 if n.has_meta("motion"): n.get_meta("motion").speed_scale=0.0
 var seen=false
 if d<12:
  seen=ray(n.position+Vector3.UP*1.52,p.position+Vector3.UP,n).get("collider")==p
 if seen:
  n.set_meta("heard",p.position)
  n.set_meta("until",clock+6)
 if n.get_meta("until",0.0)<=clock: return false
 var goal=n.get_meta("heard",n.position)
 var dist=n.position.distance_to(goal)
 if dist>.03: n.look_at(goal)
 if seen and d<=1.65: return true
 if dist<.52: return false
 var dir=-n.basis.z
 if n.get_meta("struck",0.0)>clock: return false
 if n.has_meta("motion"): n.get_meta("motion").speed_scale=1.17 if seen else 1.0
 n.velocity=dir*(1.38 if seen else 1.16)
 n.move_and_slide()
 if n.get_slide_collision_count()>0 and abs(n.get_slide_collision(0).get_normal().y)<.7:
  var normal=n.get_slide_collision(0).get_normal()
  var tangent=normal.cross(Vector3.UP)
  if tangent.dot(dir)<-.1: tangent=-tangent
  n.velocity=tangent*1.16
  n.move_and_slide()
 for m in n.get_children():
  if m is MeshInstance3D and m.position.y<.55:
   m.rotation.x=sin(clock*6)*.43*sign(m.position.x)
 return false
func injury(n,point):
 n.set_meta("struck",clock+.18)
 if n.has_node("Walker"):
  impact(n,point)
  return
 var q=n.to_local(point)
 var best=null
 var score=INF
 for m in n.get_children():
  if not m is MeshInstance3D or m.has_meta("mark"): continue
  var value=m.position.distance_to(q)
  if value<score:
   best=m
   score=value
 if best==null: return
 var radius=best.mesh.get_aabb().size*best.scale*.5
 var dir=(q-best.position).normalized()
 if dir.length()<.1: dir=Vector3.FORWARD
 var at=best.position+dir/max(.01,(dir/radius).length())
 for j in 4:
  var spot=box(n,at+Vector3(randf_range(-.035,.035),randf_range(-.065,.035),0),Vector3(.1,.14,.097)*randf_range(.6,1.15),"841d24",false,true)
  spot.set_meta("mark",true)
 var tint=best.material_override.albedo_color
 best.material_override.albedo_color=Color("ec6251")
 best.create_tween().tween_property(best.material_override,"albedo_color",tint,.24)
var sleeve
var reach
func arms():
 sleeve=box(gun,Vector3(-.102,-.112,-.099),Vector3(.108,.116,.43),"5f8178",false,true)
 sleeve.rotation=Vector3(.39,-.43,0)
 reach=Node3D.new()
 cam.add_child(reach)
 box(reach,Vector3(0,0,.1),Vector3(.115,.12,.33),"486860",false,true)
 box(reach,Vector3.ZERO,Vector3(.105,.077,.14),"553e31",false,true)
 for j in 4:
  box(reach,Vector3(-.035+.023*j,0,-.066),Vector3(.024,.036,.08),"654737",false,true)
 reach.hide()
func hurt(bitten):
 if not bitten:
  shade.color=Color(.73,.01,.01,.32)
  shade.create_tween().tween_property(shade,"color",Color.TRANSPARENT,.45)
 var x=randf_range(-.014,.014)
 for j in (6 if bitten else 2):
  var angle=j*PI/3
  var mark=box(gun,Vector3(-.093+x+.021*cos(angle),-.059,-.111+.032*sin(angle)),Vector3(.017,.014,.026) if bitten else Vector3(.052,.026,.067),"971c25",false,true)
  mark.rotation.x=.39
  var tw=mark.create_tween()
  tw.tween_interval(25)
  tw.tween_property(mark,"scale",Vector3.ONE*.001,2)
  tw.tween_callback(mark.queue_free)
func grab(obj):
 busy=true
 reach.show()
 reach.position=Vector3(-.23,-.33,-.25)
 for m in obj.get_children():
  if m is Label3D: m.hide()
 var tw=create_tween()
 tw.tween_property(reach,"position",Vector3(-.13,-.11,-.48),.17)
 tw.parallel().tween_property(obj,"global_position",cam.to_global(Vector3(-.13,-.1,-.54)),.2)
 tw.parallel().tween_property(obj,"scale",obj.scale*.21,.19)
 tw.tween_callback(obj.queue_free)
 tw.tween_property(reach,"position",Vector3(-.23,-.38,-.24),.2)
 tw.tween_callback(reach.hide)
 tw.tween_callback(func(): busy=false)

var prefab=PackedScene.new()
func prepare_walker():
 var doc=GLTFDocument.new()
 var state=GLTFState.new()
 var err=doc.append_from_buffer(FileAccess.get_file_as_bytes("res://winter.bin"),"res://",state)
 if err!=OK: return
 var model=doc.generate_scene(state)
 if model:
  prefab.pack(model)
  model.free()

func walker(n):
 if not prefab.can_instantiate():
  human(n,false)
  return
 shape(n,Vector3(.58,1.96,.46),Vector3.UP*.98)
 var model=prefab.instantiate()
 n.add_child(model)
 model.name="Walker"
 model.rotation.y=PI
 model.position.y=.045
 var player=model.find_children("*","AnimationPlayer",true,false)[0]
 player.get_animation("Walk").loop_mode=Animation.LOOP_LINEAR
 player.play("Walk")
 player.seek(randf()*1.3,true)
 player.speed_scale=0
 n.set_meta("motion",player)

func impact(n,point):
 var model=n.get_node("Walker")
 var q=n.to_local(point)
 var at=Vector3(clamp(q.x,-.14,.14),clamp(q.y,.27,1.82),clamp(q.z,-.14,.14))
 var bone=model.find_child("Spine",true,false)
 if q.y>1.54: bone=model.find_child("Skull",true,false)
 if q.y<.92: bone=model.find_child("Pelvis",true,false)
 var stain=bone.to_local(n.to_global(at))
 for i in 7:
  var r=randf_range(.032,.086)
  var m=box(bone,stain+Vector3(randf_range(-.034,.034),randf_range(-.063,.043),0),Vector3(r,r*1.6,r),"641326",false,true)
  m.material_override.roughness=.38
 var dir=(point-cam.global_position).normalized()
 for i in 17:
  var v=dir*randf_range(-1.3,2.1)+Vector3(randf_range(-1.2,1.2),randf_range(.1,2.2),randf_range(-1.1,1.1))
  var r=randf_range(.009,.036)
  var drop=box(self,point,Vector3(r,r*1.8,r),"99162a" if i%2 else "601423",false,true)
  var duration=(v.y+sqrt(v.y*v.y+19.6*max(.001,point.y-.038)))/9.8
  var tw=drop.create_tween()
  tw.tween_method(fly_drop.bind(drop,point,v),0.0,duration,duration)
  tw.tween_property(drop,"scale",Vector3(r*4,.006,r*2),.045)
  tw.tween_interval(18)
  tw.tween_property(drop,"scale",Vector3.ONE*.001,2)
  tw.tween_callback(drop.queue_free)
func fly_drop(t,drop,origin,v):
 drop.position=origin+v*t+Vector3.DOWN*4.9*t*t

var last_smoke=-1000.0
var habits=[]
var dependent=false
var craving=0.0
func smoke():
 if inv or opened or held or busy or clock-last_smoke<10: return
 if bag["Сигареты"]<1 or bag["Зажигалка"]<1:
  say("Нужны сигареты и зажигалка")
  return
 bag["Сигареты"]-=1
 last_smoke=clock
 habits.append(clock)
 while habits.size()>0 and clock-habits[0]>180: habits.pop_front()
 if habits.size()>=4: dependent=true
 craving=0
 say("Сформировалась привычка" if dependent else "Дым выдаёт ваше положение")
 noise_at(p.position,12)
 var cig=rod(cam,Vector3(.053,-.052,-.15),.004,.095,"ede2ce")
 var tip=box(cig,Vector3(0,-.047,0),Vector3.ONE*.009,"ff682c",false,true)
 tip.material_override.emission_enabled=true
 tip.material_override.emission=Color("f36727")
 var mist=CPUParticles3D.new()
 cam.add_child(mist)
 mist.position=Vector3(.053,-.05,-.2)
 mist.amount=42
 mist.lifetime=1.5
 mist.one_shot=true
 mist.direction=Vector3(-.25,1,-1)
 mist.gravity=Vector3(0,.1,0)
 mist.initial_velocity_min=.08
 mist.initial_velocity_max=.21
 mist.mesh=SphereMesh.new()
 mist.mesh.radius=.014
 mist.mesh.height=.028
 var mat=StandardMaterial3D.new()
 mat.transparency=BaseMaterial3D.TRANSPARENCY_ALPHA
 mat.albedo_color=Color(1,1,1,.08)
 mist.mesh.material=mat
 var tw=cig.create_tween()
 tw.tween_property(cig,"position:y",-.12,2.4)
 tw.tween_callback(mist.queue_free)
 tw.tween_callback(cig.queue_free)
func habit_tick():
 var elapsed=clock-last_smoke
 if elapsed>=300:
  dependent=false
  habits.clear()
 craving=clamp(min((elapsed-40)*1.6,(300-elapsed)*.7),0.0,100.0) if dependent else 0.0
func spruce(pos,h):
 var trunk=rod(self,pos+Vector3.UP*h*.36,.14,h*.72,"553731")
 trunk.rotation.x=0
 for layer in 6:
  var length=h*(.26-.034*layer)
  for k in 5:
   var angle=k*TAU/5+layer*.47
   var axis=Vector3(cos(angle),0,sin(angle))
   var mid=pos+axis*length*.46+Vector3.UP*h*(.25+.13*layer+randf_range(-.023,.023))
   for cap in 2:
    var twig=box(self,mid+Vector3.UP*length*.105*cap,Vector3(length*1.27,length*(.21 if cap else .36),length*.71),"effaff" if cap else "1b4541",false,true)
    twig.rotation=Vector3(0,-angle,-.31)
    twig.visibility_range_end=48
func district():
 var sky=Sky.new()
 var sky_mat=ProceduralSkyMaterial.new()
 sky_mat.sky_top_color=Color("29517b")
 sky_mat.sky_horizon_color=Color("f3d9bb")
 sky_mat.sun_angle_max=8
 sky.sky_material=sky_mat
 cam.environment.sky=sky
 cam.environment.background_mode=Environment.BG_SKY
 cam.environment.fog_sun_scatter=.42
 sun.directional_shadow_max_distance=58
 for i in range(-2,2):
  for j in range(-2,2):
   var base=Vector3(i*24+12,0,j*24+12)
   for side in [-1,1]:
    spruce(base+Vector3(7.85*side,0,6.6*side),randf_range(3.2,5.7))
    var awning=box(self,base+Vector3(0,2.62,7.63*side),Vector3(3.7,.24,1.4),"764438")
    awning.rotation.x=side*.19
    var plate=label3(self,["АПТЕКА","ПОЧТА","МАРКЕТ","КАФЕ"][posmod(i+j,4)])
    plate.position=base+Vector3(0,3.54,7.19*side)
    plate.billboard=BaseMaterial3D.BILLBOARD_DISABLED
    plate.rotation.y=0 if side>0 else PI
    plate.visibility_range_end=38
    plate.modulate=Color("ffdca0")
    plate.font_size=68
 for j in 35:
  var a=TAU*j/35
  var h=randf_range(13,42)
  var peak=MeshInstance3D.new()
  peak.mesh=CylinderMesh.new()
  peak.mesh.top_radius=1
  peak.mesh.bottom_radius=23
  peak.mesh.height=h
  peak.mesh.radial_segments=9
  add_child(peak)
  peak.position=Vector3(cos(a)*104,h*.42,sin(a)*104)
  peak.rotation.z=randf_range(-.35,.35)
  var mat=StandardMaterial3D.new()
  mat.albedo_color=Color("bbd1dd")
  peak.material_override=mat
 for i in 14:
  var pos=Vector3(randi_range(-2,2)*24+2,.2,randf_range(-50,50))
  if i==0: pos=Vector3(-1,.17,-1.7)
  var pack=box(self,pos,Vector3(.27,.32,.13),"ece3ca")
  box(pack,Vector3.UP*.07,Vector3(.28,.11,.14),"a0332b")
  label3(pack,"Сигареты").position.y=.4
  loot.append([pack,"Сигареты"])

var normal_textures={}
var frost=0.0
var frost_overlay=ColorRect.new()
func spawn_snowball():
 var n=CharacterBody3D.new()
 add_child(n)
 n.position=Vector3(0,0,-24)
 shape(n,Vector3(.55,.55,.55),Vector3.UP*.275)
 var ball=box(n,Vector3.UP*.275,Vector3.ONE*.55,"e8faff",false,true)
 n.set_meta("ball",ball)
 n.set_meta("age",0.0)
 foes.append([n,3,35,0.0])
func boss_tick(a,dt,d):
 var n=a[0]
 if a[1]==3:
  var age=float(n.get_meta("age"))+dt
  n.set_meta("age",age)
  var size=lerpf(.55,2.0,minf(age/45.0,1))
  var ball=n.get_meta("ball")
  ball.scale=Vector3.ONE*size
  ball.position.y=size*.5
  ball.rotate_x(dt*3)
  var c=n.get_child(0)
  c.shape.size=Vector3.ONE*size
  c.position.y=size*.5
  n.velocity=Vector3(sin(age*.15),0,cos(age*.15))*1.1
  n.move_and_slide()
  if age>=45:
   ball.queue_free()
   c.shape.size=Vector3(2.2,3.8,2.2)
   c.position.y=1.9
   for j in 3:
    box(n,Vector3.UP*(.95+j*1.1),Vector3.ONE*(2.1-j*.4),"e8faff",false,true)
   for side in [-1,1]:
    box(n,Vector3(side*.24,3.25,-.61),Vector3.ONE*.16,"283744",false,true)
    var branch=rod(n,Vector3(side*1.3,2.0,0),.12,1.6,"653729")
    branch.rotation.z=side*.9
   box(n,Vector3(0,3.06,-.73),Vector3(.18,.18,.55),"ff7722",false,true)
   a[1]=4
   a[2]=480
   a[3]=1.5
   say("Снежный гигант пробудился")
  return
 if d>35 or d<.01: return
 n.look_at(Vector3(p.position.x,n.position.y,p.position.z))
 if d>2.5:
  n.velocity=-n.basis.z*2.3
  n.move_and_slide()
 elif a[3]<=0:
  var hit=ray(n.position+Vector3.UP*1.4,p.position+Vector3.UP*.8,n)
  if hit.get("collider")==p:
   hp-=24
   frost=minf(100,frost+35)
   warm=maxf(0,warm-18)
   hurt(false)
   say("Обморожение! Найдите тепло")
   a[3]=2.3
func unlock_boss():
 if not config.get_value("achievements","snow_giant",false):
  config.set_value("achievements","snow_giant",true)
  config.save("user://minus37.cfg")
  say("Достижение: Белая смерть")
 else: say("Снежный гигант уничтожен")
func snow_burst(pos):
 for i in 12:
  var flake=box(self,pos,Vector3.ONE*randf_range(.035,.1),"e8faff",false,true)
  var tw=flake.create_tween().set_parallel()
  tw.tween_property(flake,"position",pos+Vector3(randf_range(-1,1),randf_range(-.6,1),randf_range(-1,1)),.35)
  tw.tween_property(flake,"scale",Vector3.ZERO,.4)
  tw.chain().tween_callback(flake.queue_free)
func winter_detail():
 add_child(frost_overlay)
 frost_overlay.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
 frost_overlay.mouse_filter=Control.MOUSE_FILTER_IGNORE
 frost_overlay.color=Color.TRANSPARENT
 for i in 120:
  var x=randf_range(-57,57)
  var z=randf_range(-57,57)
  if indoors(Vector3(x,0,z)): continue
  if absf(x-roundf(x/24)*24)<4.2 or absf(z-roundf(z/24)*24)<4.2: continue
  box(self,Vector3(x,.08,z),Vector3(randf_range(.7,2.8),randf_range(.2,.65),randf_range(.7,2.8)),"effaff",false,true)
 for i in range(-2,3):
  for j in range(-2,3):
   for side in [-1,1]:
    var at=Vector3(i*24+side*4.9,.04,j*24+6)
    for k in 3:
     box(self,at+Vector3(0,0,k*1.4),Vector3(randf_range(.8,1.6),randf_range(.12,.36),randf_range(1.2,2.2)),"f2fcff",false,true)

var weather
func indoors(at):
 return absf(at.x)<48 and absf(at.z)<48 and absf(fposmod(at.x,24)-12)<7 and absf(fposmod(at.z,24)-12)<7

func column(at,r,h,col):
 var m=rod(self,at,r,h,col)
 m.rotation.x=0
 m.material_override.metallic=.04
 m.material_override.roughness=.74
 grain(m.material_override,col)
 return m

func shop(b,h,t):
 var paint=["618b82","9c5943","647c95","c08d57"][t]
 var trim=["234b47","503b42","23394a","624135"][t]
 box(self,b+Vector3.UP*.012,Vector3(13.45,.024,13.45),"996442")
 box(self,b+Vector3.UP*3.1,Vector3(13.65,.2,13.65),"d1c6af",true)
 for side in [-1,1]:
  box(self,b+Vector3(side*6.79,1.55,0),Vector3(.42,3.1,10.8),paint,true)
  box(self,b+Vector3(0,2.82,side*6.79),Vector3(10.8,.56,.42),trim,true)
  for x in [-1,1]:
   var corner=b+Vector3(5.3*x,1.55,5.3*side)
   column(corner,1.7,3.1,paint)
   var wall=StaticBody3D.new()
   add_child(wall)
   wall.position=corner
   var cs=CollisionShape3D.new()
   cs.shape=CylinderShape3D.new()
   cs.shape.radius=1.7
   cs.shape.height=3.1
   wall.add_child(cs)
   var face=b+Vector3(x*3.3,0,side*6.79)
   box(self,face+Vector3.UP*.38,Vector3(4.2,.76,.42),trim,true)
   var glass=box(self,face+Vector3.UP*1.65,Vector3(4.2,1.8,.07),"9fcdda",true)
   var mat=glass.material_override
   mat.transparency=BaseMaterial3D.TRANSPARENCY_ALPHA
   mat.albedo_color=Color(.47,.72,.81,.28)
   mat.roughness=.16
   for dx in [-2,0,2]:
    box(self,face+Vector3(dx,1.65,0),Vector3(.13,1.86,.23),trim)
   box(self,face+Vector3(0,.79,side*.26),Vector3(4.2,.12,.43),"effaff")
   column(b+Vector3(x*1.19,1.31,side*6.82),.12,2.62,"996442")
  box(self,b+Vector3(0,2.79,side*7.61),Vector3(4.1,.37,1.86),"effaff",false,true).rotation.x=.19*side
  var bulb=box(self,b+Vector3(0,2.43,side*7.51),Vector3(1.44,.09,.16),"ffdd99",false,true)
  bulb.material_override.emission_enabled=true
  bulb.material_override.emission=Color("ffd299")
 for y in range(3,h,3):
  var w=6.55-.24*(y/3.0-1)
  box(self,b+Vector3.UP*(y+1.5),Vector3(w*2,3,w*2),paint,true)
  box(self,b+Vector3.UP*y,Vector3(w*2+.44,.23,w*2+.44),trim)
  for side in [-1,1]:
   for k in [-4,-1.45,1.45,4]:
    for axis in 2:
     var loc=Vector3(k,y+1.55,side*(w+.025)) if axis==0 else Vector3(side*(w+.025),y+1.55,k)
     var pane=box(self,b+loc,Vector3(1.65,1.69,.13) if axis==0 else Vector3(.13,1.69,1.65),"253a4a")
     pane.material_override.roughness=.18
     if randf()<.17:
      pane.material_override.emission_enabled=true
      pane.material_override.emission=Color("ffb861")
     box(self,b+loc-Vector3.UP*.86,Vector3(2,.2,.52) if axis==0 else Vector3(.52,.2,2),"effaff",false,true)
 var roof=column(b+Vector3.UP*(h+1.32),9.38,2.65,"effaff")
 roof.mesh.top_radius=1.35
 roof.mesh.radial_segments=40
 column(b+Vector3.UP*(h+2.9),.43,1.3,trim)
 for side in [-1,1]:
  box(self,b+Vector3(side*4.05,1.49,0),Vector3(5.1,2.98,.2),"c4b598",true)
  var light=OmniLight3D.new()
  add_child(light)
  light.position=b+Vector3(0,2.32,side*3.4)
  light.omni_range=6.6
  light.light_color=Color("ffbc7b")
  light.light_energy=2.3
  light.distance_fade_enabled=true
  light.distance_fade_begin=22
  column(light.position+Vector3.UP*.42,.29,.26,trim).mesh.top_radius=.12
  var desk=b+Vector3(3.4,0,side*3.3)
  if t==3:
   column(desk+Vector3.UP*.45,.15,.9,trim)
   column(desk+Vector3.UP*.91,.92,.11,"996442")
   var obstacle=StaticBody3D.new()
   add_child(obstacle)
   shape(obstacle,Vector3(1.4,.94,1.4),desk+Vector3.UP*.47)
   for z in [-1.4,1.4]:
    column(desk+Vector3(0,.28,z),.31,.56,"804639")
  else:
   box(self,desk+Vector3.UP*.48,Vector3(1.48,.96,3.28),trim,true)
   box(self,desk+Vector3.UP,Vector3(1.65,.12,3.42),"996442")
  for level in 4:
   var shelf=b+Vector3(-5.94,.39+level*.58,side*2.7)
   box(self,shelf,Vector3(.82,.09,3.6),"70391d",true)
   for j in 4:
    var loc=shelf+Vector3(0,.2,j*.83-1.25)
    if t==1: box(self,loc,Vector3(.56,.31,.66),"bf905e")
    else: column(loc,.13,.31,["a2dcc3","bd8054","bd4e39","f1d8ae"][t])
  var kind=["Вакцина","Патроны","Консервы","Консервы"][t]
  var item=column(desk+Vector3.UP*(1.12 if t==3 else 1.22),.135,.3,["44babc","657a48","cf4634","cf4634"][t])
  label3(item,kind).position.y=.35
  loot.append([item,kind])
 hearth(b+Vector3(-3.2,0,-1.1),true)
