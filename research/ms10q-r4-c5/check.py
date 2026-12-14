"""Analytic bicone fixture only. No reference or candidate reads."""
from copy import deepcopy
from hashlib import sha256
from pathlib import Path
import sys
from morphospace import covers, glb, materials as original, mesh, q1, textures, traits
from morphospace.r4 import materials, uv, attribution, rig
from morphospace_materials import expectations, validate


def fixture(shared=False):
    points = [(1,0,0),(0,1,0),(-1,0,0),(0,-1,0),(0,0,1),(0,0,-1)]
    body = dict(parts=[dict(id='r',parent=None,role='body',cover='scales'),
                       dict(id='s',parent='r',role='head' if shared else 'fin',cover='scales')])
    faces = []
    for a in range(4):
        b = (a+1)%4
        faces.extend([a,b,4,b,a,5])
    for i,part in enumerate(body['parts']):
        part.update(points=[(0,0,i-1),(0,0,i)],radii=[(.5,.5)]*2,color=[.5,.75,1,1])
    def sample(p):
        return sum(map(abs,p))-1, 's' if p[2]>0 else 'r'
    welded = attribution.assign(body,dict(positions=points,indices=faces),sample)
    assert welded['face_parts']==['s','r']*4
    surface = uv.build(body,mesh.finish(body,welded))
    vector = dict(traits.defaults(),cover='scales')
    return body,surface,covers.resolve(vector,body)


def encode(body,surface,fields,seed,skin):
    inputs = deepcopy((body,surface,fields))
    pbr = materials.build(body,surface,fields,seed)
    assert inputs==(body,surface,fields)
    assert pbr==original.build(body,surface,fields,seed)
    assert uv.check_skin(surface,skin)>0
    data = glb.export(surface,skin,pbr)
    audit = q1.bind(data,body,surface,pbr)
    assert audit['faceParts']==[surface['faceParts'][i] for i in glb.face_order(pbr)]
    result = validate(data,body,audit,expected=expectations(body,seed,textures.build))
    assert result['assignment']=='checked' and result['faces']==8
    return data,result


def failures():
    body,s,fields = fixture()
    swap = ['r','s']*4
    src = list(s['source_indices'])
    assert len(src)>6
    src[-1] = (src[-1]+1)%6
    colors = [list(c) for c in s['colors']]
    colors[-1][0] = 0
    bad = [dict(s,faceParts=swap,face_parts=swap),
           dict(s,faceParts=swap),dict(s,faceParts=['s']*8),
           dict(s,faceParts=['x']*8),dict(s,joins=[]),
           dict(s,joins=[dict(s['joins'][0],loop=[3,2,1,0])]),
           dict(s,source_indices=src),dict(s,colors=colors),
           dict(s,indices=[-1]+s['indices'][1:]),
           dict(s,indices=s['indices'][:-3])]
    cases = [(v,fields) for v in bad]
    cases += [(s,dict(fields,s=dict(fields['s'],role='head'))),
              (s,dict(fields,s=dict(fields['s'],cover='fur'))),(s,{})]
    for i,(surface,f) in enumerate(cases):
        try:
            materials.build(body,surface,f,42)
        except ValueError:
            continue
        raise AssertionError('unsafe primitive %d'%i)
    return len(cases)


def main():
    count = failures()
    digest = sha256()
    for seed in (42,43):
        body,s,fields = fixture()
        skin = rig.build(body,s)
        data,result = encode(body,s,fields,seed,skin)
        assert result['materials']==2
        renamed = deepcopy((body,s))
        names = {'r':'z','s':'a'}
        plan,other = renamed
        for part in plan['parts']:
            part['id'] = names[part['id']]
            part['parent'] = names.get(part['parent'])
        plan['parts'].reverse()
        for field in ('faceParts','face_parts'):
            other[field] = [names[x] for x in s[field]]
        for j in other['joins']+other['attachments']:
            for field in ('child','parent'):
                j[field] = names[j[field]]
        bindings = {names[k]:fields[k] for k in reversed(fields)}
        assert encode(plan,other,bindings,seed,skin)[0]==data
        shared,one = encode(*fixture(True),seed,skin)
        assert one['materials']==1 and shared!=data
        digest.update(data)
        digest.update(shared)
    Path(sys.argv[1]).write_bytes(digest.digest())
    print('Synthetic GLBs 6, negative controls',count)


def field_probe():
    # Same synthetic axes and roles, here extracted by the R4 field itself.
    from morphospace.r4 import export_active
    body,_,_ = fixture()
    stats = {}
    try:
        raw,audit = export_active(dict(traits.defaults(),cover='scales'),42,body,stats=stats)
    except ValueError:
        print('R4 synthetic refusal at',stats.get('stage'))
        raise
    result = validate(raw,body,audit,expected=expectations(body,42,textures.build))
    assert result['assignment']=='checked' and result['materials']==2
    print('R4 synthetic triangles',result['faces'],'seam copies',result['seamCopies'])


if __name__=='__main__':
    if sys.argv[1]=='field':
        field_probe()
    else:
        main()
