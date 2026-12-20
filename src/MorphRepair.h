// Fold repair for export: the UV stage rejects a face whose corner normal faces away
// from it, and float32 rounding can collapse a sliver. Relax, and as a last resort cut out
// the few faces that stay folded (moved here from the scene bake; used by `morph export`).
#pragma once
#include "MorphSurface.h"
#include "MorphLabel.h"

namespace aiverse::genesis::morph {

// Vertices of faces whose angle-weighted corner normal points away from the face (or nearly so).
inline std::vector<char> folded(const Surface& s,double margin) {
    std::vector<char> bad(s.positions.size(),0);
    for (std::size_t i=0;i<s.indices.size();i+=3) {
        const int a=s.indices[i], b=s.indices[i+1], c=s.indices[i+2];
        const auto n=cross(sub(s.positions[b],s.positions[a]),sub(s.positions[c],s.positions[a]));
        const double len=std::sqrt(dot(n,n));
        bool fold=!(len>0);
        if (!fold) for (int v:{a,b,c}) fold|=dot(s.normals[v],n)/len<=margin;
        if (fold) bad[a]=bad[b]=bad[c]=1;
    }
    return bad;
}

// Move the vertices of folded faces (and their ring) to the mean of their neighbours until no corner
// normal faces backward. Returns the number of passes, or -1 when the folds do not go away.
inline int unfold(Surface& s,int passes=40) {
    std::vector<std::vector<int>> ring(s.positions.size());
    for (std::size_t i=0;i<s.indices.size();i+=3)
        for (int k=0;k<3;++k) {
            const int a=s.indices[i+k], b=s.indices[i+(k+1)%3];
            ring[a].push_back(b); ring[b].push_back(a);
        }
    double step=.5;   // fraction of the way to the ring mean
    for (int pass=0;pass<passes;++pass) {
        auto bad=folded(s,.02);
        bool any=false;
        for (char x:bad) any|=x!=0;
        if (!any) return pass;
        // Grow the region by one ring so the fold is smoothed out, not pushed next door.
        auto grow=bad;
        for (std::size_t v=0;v<bad.size();++v) if (bad[v]) for (int w:ring[v]) grow[std::size_t(w)]=1;
        auto next=s.positions;
        for (std::size_t v=0;v<grow.size();++v) {
            if (!grow[v] || ring[v].empty()) continue;
            Vec3 m{0,0,0};
            for (int w:ring[v]) m=add(m,s.positions[std::size_t(w)]);
            const double k=1./double(ring[v].size());
            const auto& p=s.positions[v];
            next[v]=f32(Vec3{p[0]+(m[0]*k-p[0])*step,p[1]+(m[1]*k-p[1])*step,p[2]+(m[2]*k-p[2])*step});
        }
        // A step that flattens a thin fan into a zero-area face is taken back and halved.
        try {
            auto normals=angleNormals(next,s.indices);
            s.positions=std::move(next);
            s.normals=std::move(normals);
        } catch (const std::exception&) {
            step*=.5;
            if (step<.02) return -1;
        }
    }
    for (char x:folded(s,0)) if (x) return -1;
    return passes;
}

// Faces that collapse to zero area once positions are rounded to float32 (the export precision):
// angleNormals rejects them. Relax their vertices toward the ring mean until every face has area.
inline int undegenerate(PartMesh& pm,int passes=12) {
    std::vector<std::vector<int>> ring(pm.positions.size());
    for (const auto& f:pm.faces) for (int k=0;k<3;++k) { ring[std::size_t(f[k])].push_back(f[(k+1)%3]); ring[std::size_t(f[(k+1)%3])].push_back(f[k]); }
    for (int pass=0;pass<passes;++pass) {
        std::vector<char> bad(pm.positions.size(),0);
        bool any=false;
        for (const auto& f:pm.faces) {
            const auto a=f32(pm.positions[std::size_t(f[0])]), b=f32(pm.positions[std::size_t(f[1])]), c=f32(pm.positions[std::size_t(f[2])]);
            const auto n=cross(sub(b,a),sub(c,a));
            if (dot(n,n)>0) continue;
            for (int v:f) bad[std::size_t(v)]=1;
            any=true;
        }
        if (!any) return pass;
        auto next=pm.positions;
        for (std::size_t v=0;v<bad.size();++v) {
            if (!bad[v] || ring[v].empty()) continue;
            Vec3 m{0,0,0};
            for (int w:ring[v]) m=add(m,pm.positions[std::size_t(w)]);
            const double k=1./double(ring[v].size());
            next[v]=Vec3{m[0]*k,m[1]*k,m[2]*k};
        }
        pm.positions=std::move(next);
    }
    return -1;
}

// Remove the marked faces and the vertices no face uses any more.
inline void dropFaces(PartMesh& pm,const std::vector<char>& drop) {
    std::vector<int> remap(pm.positions.size(),-1);
    PartMesh out;
    for (std::size_t f=0;f<pm.faces.size();++f) {
        if (drop[f]) continue;
        std::array<int,3> t{};
        for (int k=0;k<3;++k) {
            int& m=remap[std::size_t(pm.faces[f][std::size_t(k)])];
            if (m<0) { m=int(out.positions.size()); out.positions.push_back(pm.positions[std::size_t(pm.faces[f][std::size_t(k)])]); }
            t[std::size_t(k)]=m;
        }
        out.faces.push_back(t);
        out.faceParts.push_back(pm.faceParts[f]);
    }
    pm.positions=std::move(out.positions);
    pm.faces=std::move(out.faces);
    pm.faceParts=std::move(out.faceParts);
}

// Remove the faces that are still folded on `s` (built from pm in the same vertex order) and the
// vertices no face uses any more. Returns the number of faces removed.
inline int strip(PartMesh& pm,const Surface& s) {
    std::vector<char> drop(pm.faces.size(),0);
    int n=0;
    for (std::size_t f=0;f<pm.faces.size();++f) {
        const auto& t=pm.faces[f];
        const auto nrm=cross(sub(s.positions[std::size_t(t[1])],s.positions[std::size_t(t[0])]),
                                 sub(s.positions[std::size_t(t[2])],s.positions[std::size_t(t[0])]));
        const double len=std::sqrt(dot(nrm,nrm));
        bool fold=!(len>0);
        if (!fold) for (int v:t) fold|=dot(s.normals[std::size_t(v)],nrm)/len<=0;
        if (fold) { drop[f]=1; ++n; }
    }
    dropFaces(pm,drop);
    return n;
}

// Hard edges where relaxing cannot help (a coarse mesh over a toe or feather thinner than
// its edges: a knife ridge, not a fold). A corner whose smooth normal faces away from its
// face gets its own vertex (same position and colour) with the normal of the faces it
// serves, so the export splits the normal there instead of failing. Returns the corners split.
inline int harden(Surface& s,double margin=.02) {
    const std::size_t nv=s.positions.size(), nf=s.indices.size()/3;
    std::vector<Vec3> fn(nf);
    std::vector<std::vector<int>> incident(nv);
    for (std::size_t f=0;f<nf;++f) {
        const int a=s.indices[3*f], b=s.indices[3*f+1], c=s.indices[3*f+2];
        fn[f]=cross(sub(s.positions[std::size_t(b)],s.positions[std::size_t(a)]),sub(s.positions[std::size_t(c)],s.positions[std::size_t(a)]));
        for (int v:{a,b,c}) incident[std::size_t(v)].push_back(int(f));
    }
    auto unit=[](const Vec3& v) { const double l=std::sqrt(dot(v,v)); return Vec3{v[0]/l,v[1]/l,v[2]/l}; };
    auto agrees=[&](const Vec3& n,int f) { const double l=std::sqrt(dot(fn[std::size_t(f)],fn[std::size_t(f)])); return l>0 && dot(n,fn[std::size_t(f)])/l>margin; };
    int split=0;
    for (std::size_t v=0;v<nv;++v) {
        std::vector<int> bad;
        for (int f:incident[v]) if (!agrees(s.normals[v],f)) bad.push_back(f);
        if (bad.empty()) continue;
        Vec3 sum{0,0,0};
        for (int f:bad) sum=add(sum,unit(fn[std::size_t(f)]));
        bool shared=dot(sum,sum)>0;
        if (shared) for (int f:bad) shared&=agrees(unit(sum),f);
        // Every face of v folded: v itself takes the first group's normal.
        const bool all=bad.size()==incident[v].size();
        for (std::size_t i=0;i<bad.size();++i) {
            if (all && i==0) { s.normals[v]=shared?unit(sum):unit(fn[std::size_t(bad[0])]); if (shared) break; continue; }
            if (shared && i>0) {
                // Same copy as the first bad face.
                for (int k=0;k<3;++k) if (s.indices[3*std::size_t(bad[i])+std::size_t(k)]==int(v)) s.indices[3*std::size_t(bad[i])+std::size_t(k)]=int(s.positions.size())-1;
                continue;
            }
            const int copy=int(s.positions.size());
            s.positions.push_back(s.positions[v]);
            s.colors.push_back(s.colors[v]);
            s.normals.push_back(shared?unit(sum):unit(fn[std::size_t(bad[i])]));
            for (int k=0;k<3;++k) if (s.indices[3*std::size_t(bad[i])+std::size_t(k)]==int(v)) s.indices[3*std::size_t(bad[i])+std::size_t(k)]=copy;
            ++split;
        }
    }
    return split;
}

struct Repair {
    Surface surface;
    int repaired = 0;  // unfold passes
    int hardened = 0;  // corners given their own normal (harden)
    int dropped = 0;   // zero-area faces removed
};
// undegenerate, unfold, then hard edges at the corners that stay folded.
inline Repair repairForExport(const Plan& plan, PartMesh& pm) {
    int r0dropped = 0;
    if (undegenerate(pm) < 0) {
        // Coarse game cells can pinch a sub-cell part flat: drop the few faces that
        // stay zero-area at float32 (at most 0.1 %), with the vertices left unused.
        std::vector<char> drop(pm.faces.size(), 0);
        std::size_t n = 0;
        for (std::size_t f = 0; f < pm.faces.size(); ++f) {
            const auto a = f32(pm.positions[std::size_t(pm.faces[f][0])]), b = f32(pm.positions[std::size_t(pm.faces[f][1])]),
                       c = f32(pm.positions[std::size_t(pm.faces[f][2])]);
            const auto nrm = cross(sub(b, a), sub(c, a));
            if (!(dot(nrm, nrm) > 0)) drop[f] = 1, ++n;
        }
        if (n*1000 > pm.faces.size()) fail("zero-area faces remain after relaxing");
        dropFaces(pm, drop);
        r0dropped = int(n);
    }
    // tolerant: a vertex whose faces cancel (a plate pressed flat onto its own back) takes
    // its first face's normal; harden() splits the rest.
    Repair r{makeSurface(plan, pm.positions, pm.faces, pm.faceParts, true)};
    r.dropped = r0dropped;
    // Averaging a long, narrow leaf with its socket moves the whole
    // station and creates new folds downstream. Preserve the measured
    // sections and split only corners whose normals face backwards.
    if (!pm.preserveSections) r.repaired = unfold(r.surface);
    if (pm.preserveSections || r.repaired < 0) r.hardened = harden(r.surface);
    for (char x : folded(r.surface, 0)) if (x) fail("folded faces remain after relaxing");
    return r;
}

} // namespace aiverse::genesis::morph
