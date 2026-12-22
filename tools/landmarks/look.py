"""A quick picture of a model without its stuffs: look.py NAME OUT.png DETAIL AZIMUTH DISTANCE EYE AIM [WIDTH]."""
import importlib,math,sys,time
import bpy,numpy as np
sys.path.insert(0,__file__.rsplit('/',1)[0])
from kit import Build,STUFFS
n,out,d,az,dist,eye,aim=sys.argv[1],sys.argv[2],int(sys.argv[3]),*map(float,sys.argv[4:8]); W=int(sys.argv[8]) if len(sys.argv)>8 else 900
t=time.time(); B=Build(d); importlib.import_module(n).build(B); p,nn,uv,c,m,f=B.arrays(); print('detail',d,'points',len(p),'triangles',len(f),'%.1f s'%(time.time()-t),'nan',int(np.isnan(p).sum()),flush=True)
bpy.ops.wm.read_factory_settings(use_empty=True); S=bpy.context.scene; me=bpy.data.meshes.new('m'); me.vertices.add(len(p)); me.vertices.foreach_set('co',p.ravel()); me.loops.add(f.size); me.loops.foreach_set('vertex_index',f.ravel()); me.polygons.add(len(f)); me.polygons.foreach_set('loop_start',np.arange(0,f.size,3)); me.update(calc_edges=True)
a=me.color_attributes.new('c','FLOAT_COLOR','POINT'); a.data.foreach_set('color',np.column_stack([c[:,:3],np.ones(len(c))]).ravel().astype('f')); me.normals_split_custom_set_from_vertices(nn)
o=bpy.data.objects.new('o',me); S.collection.objects.link(o); mt=bpy.data.materials.new('x'); mt.use_nodes=True; N=mt.node_tree; v=N.nodes.new('ShaderNodeVertexColor'); v.layer_name='c'; b=N.nodes['Principled BSDF']; N.links.new(v.outputs[0],b.inputs['Base Color']); b.inputs['Roughness'].default_value=.7
g=N.nodes.new('ShaderNodeNewGeometry'); x=N.nodes.new('ShaderNodeMixShader'); e=N.nodes.new('ShaderNodeEmission'); e.inputs[0].default_value=(1,0,1,1); N.links.new(g.outputs['Backfacing'],x.inputs[0]); N.links.new(b.outputs[0],x.inputs[1]); N.links.new(e.outputs[0],x.inputs[2]); N.links.new(x.outputs[0],N.nodes['Material Output'].inputs[0]); me.materials.append(mt)
bpy.ops.mesh.primitive_plane_add(size=600); gm=bpy.data.materials.new('g'); gm.diffuse_color=(.3,.3,.3,1); bpy.context.object.data.materials.append(gm)
sun=bpy.data.objects.new('s',bpy.data.lights.new('s','SUN')); sun.data.energy=4; sun.data.angle=.01; sun.rotation_euler=(math.radians(50),0,math.radians(az+215)); S.collection.objects.link(sun); S.world=bpy.data.worlds.new('w'); S.world.use_nodes=True; S.world.node_tree.nodes['Background'].inputs[0].default_value=(.45,.6,.9,1); S.world.node_tree.nodes['Background'].inputs[1].default_value=.7
r=math.radians(az); at=np.array([dist*math.sin(r),dist*math.cos(r),eye]); cam=bpy.data.objects.new('k',bpy.data.cameras.new('k')); S.collection.objects.link(cam); cam.location=at; from mathutils import Vector
X=float(sys.argv[9]) if len(sys.argv)>9 else 0; Y=float(sys.argv[10]) if len(sys.argv)>10 else 0; cam.location=(at[0]+X,at[1]+Y,eye); cam.rotation_euler=(Vector((X,Y,aim))-cam.location).to_track_quat('-Z','Y').to_euler(); cam.data.lens=35; cam.data.clip_end=3000; S.camera=cam
S.render.engine='CYCLES'; S.cycles.samples=12; S.cycles.use_denoising=True; S.cycles.max_bounces=2; S.render.resolution_x=W; S.render.resolution_y=int(W*.8); S.view_settings.view_transform='Standard'; S.render.filepath=out; bpy.ops.render.render(write_still=True); print('%.1f s'%(time.time()-t))
