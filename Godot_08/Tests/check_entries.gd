extends SceneTree
func _initialize():
 run.call_deferred()
func run():
 var city=load("res://City.tscn").instantiate()
 root.add_child(city)
 city.set_physics_process(false)
 await physics_frame
 await physics_frame
 var p=city.p
 var count=0
 for i in range(-2,2):
  for j in range(-2,2):
   var base=Vector3(i*24+12,0,j*24+12)
   for side in [-1,1]:
    p.position=base+Vector3(0,0,side*8.6)
    for k in 86:
     var hit=p.move_and_collide(Vector3(0,0,-side*.2))
     if hit:
      print("BLOCKED ",p.position,hit.get_normal())
      quit(1)
      return
    if absf(p.position.z-base.z+side*8.6)>.1:
     print("SHORT ",p.position)
     quit(1)
     return
    p.position=base+Vector3(3,0,side*8.6)
    if not p.test_move(p.global_transform,Vector3(0,0,-side*3)):
     print("WALL ERROR")
     quit(1)
     return
    count+=1
 print("PASS ",count," routes and wall checks, loot ",city.loot.size())
 quit()
