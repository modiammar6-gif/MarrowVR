"""Bake cyclic animation samples and palette colors for indexed mobile rendering."""
import bpy, glob, struct, os
import numpy as np
out=open('/tmp/models.bin','wb')
for name in ['blaster-f','blaster-b','Minion','Rogue','Warrior']:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    gun=name.startswith('blaster')
    path='/tmp/guns/'+name+'.glb' if gun else glob.glob('/tmp/Kay*/addons/*/Characters/gltf/Skeleton_'+name+'.glb')[0]
    bpy.ops.import_scene.gltf(filepath=path)
    if not gun:
        rig=bpy.data.objects['Rig']
        rig.animation_data.use_nla=False
        rig.animation_data.action=act=bpy.data.actions['Running_A_Rig']
        start,end=act.frame_range
    image=max(bpy.data.images,key=lambda i:i.size[0])
    w,h=image.size
    pixels=np.empty(w*h*4,dtype=np.float32)
    image.pixels.foreach_get(pixels)
    pixels=pixels.reshape(h,w,4)
    meshes=[o for o in bpy.context.scene.objects if o.type=='MESH' and (gun or o.name.startswith('Skeleton'))]
    frames=1 if gun else 16
    for frame in range(frames):
        if not gun:
            t=start+(end-start)*frame/frames
            bpy.context.scene.frame_set(int(t),subframe=t%1)
        graph=bpy.context.evaluated_depsgraph_get()
        vertices=[];indices=[]
        for obj in meshes:
            o=obj.evaluated_get(graph)
            m=o.data
            coords=[o.matrix_world@v.co for v in m.vertices]
            if not frame:
                print('PART',obj.name, np.round(np.min(coords,0),2),np.round(np.max(coords,0),2))
            arm=1 if 'ArmLeft' in obj.name else 2 if 'ArmRight' in obj.name else 0
            uv=m.uv_layers.active.data
            remap={}
            for tri in m.loop_triangles:
                for idx in tri.loops:
                    i=m.loops[idx].vertex_index
                    u,v=uv[idx].uv
                    key=(i,int(u*w)%w,int(v*h)%h)
                    if key not in remap:
                        remap[key]=len(vertices)
                        x,z,y=coords[i]
                        col=pixels[key[2],key[1],:3]**.53
                        if 'Eyes' in obj.name: col=np.array([1,.22,.025])
                        vertices.append(struct.pack('<hhhBBBB',round(x*5000),round(y*5000),round(-z*5000),*np.round(col*255).astype(int),arm))
                    indices.append(remap[key])
        if not frame:
            base=indices
            out.write(struct.pack('<III',len(vertices),len(indices),frames))
            out.write(struct.pack('<%dH'%len(indices),*indices))
        assert base==indices
        out.write(b''.join(vertices))
out.close()
