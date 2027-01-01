import struct,json
d=json.load(open('/tmp/m0'))
b=open('/tmp/m1','rb').read()
def data(i,fmt):
 a=d['accessors'][i]
 v=d['bufferViews'][a['bufferView']]
 return list(struct.iter_unpack('<'+fmt,b[v.get('byteOffset',0):][:v['byteLength']]))
with open('/tmp/crate.h','w') as f:
 for n in d['nodes'][:5]:
  for p in d['meshes'][n['mesh']]['primitives']:
   pos=data(p['attributes']['POSITION'],'fff')
   for i, in data(p['indices'],'H'):
    print('{'+','.join('%.5f'%(x+y) for x,y in zip(pos[i],n['translation']))+'},',file=f)
