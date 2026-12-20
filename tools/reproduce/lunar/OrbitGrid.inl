// Included in lunar::terrain::detail after Source.
// GPU-TWIN: exempt — optional presentation asset import, no simulation.
// Sample the original LOLA and SLDEM rasters in their native coordinates.
// A tensor grid shares every edge, including across changes of stride.
// The grid is anchored to the site, never rebuilt as the camera zooms.
struct OrbitGrid {
    fs::path data;
    double latitude=lat,longitude=lon;
    bool enabled=false,relocate=false;

    static r::Material surface() {
        r::Material m;
        m.name="Lunar regolith";
        m.baseTex=0; m.normalTex=1; m.roughness=.95f;
        return m;
    }
    static std::vector<int> axis(int end,int focus,bool global,bool wrap) {
        std::vector<int> out;
        for (int i=0;i<=end;++i) {
            int d=std::abs(i-focus);
            if (wrap) d=std::min(d,end-d);
            const int stride=global ? (d<=64 ? 1 : d<=192 ? 4 : 12)
                                    : (d<=128 ? 1 : d<=320 ? 2 : 8);
            if (i==end || i%stride==0) out.push_back(i);
        }
        return out;
    }
    // detail_maps.py packs a 2048-square inset in a 6144 x 4096 atlas.
    // Outside it the horizontal and vertical strips have a 6:1 texel
    // aspect ratio. Isotropic mip selection blurs the short axis. Compact
    // each dense strip in place and preserve the original centre separately.
    static constexpr int span=384,w=4096+span,hgt=2048+span;
    static float coord(float u,int origin,int source,int target) {
        const double x=double(u)*source-origin;
        return float((origin+(x<0 ? x : x<=2048 ? x*span/2048 : x-2048+span))/target);
    }
    static void repack(r::Image& image,r::Image& centre,bool normalMap) {
        centre.name="central "+image.name;
        centre.repeat=false;
        centre.width=centre.height=2048;
        centre.rgba.resize(4*2048*2048);
        for (int j=0;j<2048;++j) {
            auto* dst=centre.rgba.data()+4*j*2048;
            std::copy_n(image.rgba.data()+4*((896+j)*6144+1792),4*2048,dst);
            if (!normalMap) for (int i=0;i<2048;++i) {
                const int edge=std::min({i,j,2047-i,2047-j});
                // Both overlays share depth. Keep the opaque part of
                // basinMap visible regardless of transparent sorting ties.
                const double x=((i+.5)*27/2048-33.75-lon/degree)*degree*radius*std::cos(lat);
                const double z=((j+.5)*27/2048-23.0625+lat/degree)*degree*radius;
                const double outer=smooth(110000,127000,std::hypot(x,z));
                dst[4*i+3]=uint8_t(std::lround(255*smooth(2,50,edge)*outer));
            }
        }
        // Every source rectangle begins at or after its output pixel.
        auto from=[](int x,int start) {
            const int d=x-start;
            return d<0 ? x : d<=span ? start+d*2048/span : x+2048-span;
        };
        auto* bytes=image.rgba.data();
        for (int j=0;j<hgt;++j) for (int i=0;i<w;++i) {
            const int x=from(i,1792),x1=from(i+1,1792),y=from(j,896),y1=from(j+1,896);
            const int n=(x1-x)*(y1-y);
            auto* dst=bytes+4*(j*w+i);
            if (n==1) {
                auto* src=bytes+4*(y*6144+x);
                if (src!=dst) std::copy_n(src,4,dst);
                continue;
            }
            int sums[4]={};
            for (int row=y;row<y1;++row) for (int col=x;col<x1;++col)
                for (int k=0;k<4;++k) sums[k]+=bytes[4*(row*6144+col)+k];
            for (int k=0;k<4;++k) dst[k]=uint8_t((sums[k]+n/2)/n);
        }
        image.rgba.resize(4*w*hgt);
        image.width=w;
        image.height=hgt;
    }
    // Compute normals at the original baseline, independent of grid stride.
    static void normal(r::ModelVertex& v,r::float3 du,r::float3 dv,r::float3 up) {
        auto n=r::normalize(r::cross(dv,du));
        if (r::dot(n,up)<0) n=-n;
        r::float3 t{v.tangent.x,v.tangent.y,v.tangent.z};
        t=r::normalize(t-n*r::dot(t,n));
        v.nrm=n;
        v.tangent={t.x,t.y,t.z,v.tangent.w};
    }
    bool build(r::Model& m,const Grid& land,bool global) const {
        constexpr int cols=5760,rows=2880,side=2048;
        std::vector<int16_t> h(global ? cols*rows : (side+1)*(side+1));
        std::ifstream input(data/(global ? "v5/globe.i16":"v4/region.i16"),std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(h.data()),h.size()*2) || input.peek()!=EOF) return false;
        double north=0,south=0;
        if (global) {
            for (int i=0;i<cols;++i) { north+=h[i]; south+=h[(rows-1)*cols+i]; }
            north*=.5/cols; south*=.5/cols;
        }
        const auto xs=global ? axis(cols,int((longitude/degree+180)*16),true,true)
                             : axis(side,side/2,false,false);
        const auto ys=global ? axis(rows+1,int((90-latitude/degree)*16),true,false)
                             : axis(side,side/2,false,false);
        const auto moon=[&](int i,int j) {
            const double lambda=(-180+(i+.5)/16.)*degree;
            const double phi=j==0 ? 90*degree : j==rows+1 ? -90*degree : (90-(j-.5)/16.)*degree;
            const double rr=radius+(j==0 ? north : j==rows+1 ? south : .5*h[(j-1)*cols+i%cols]);
            return r::float3{float(rr*std::cos(lambda)*std::cos(phi)),float(rr*std::sin(phi)),
                             float(-rr*std::sin(lambda)*std::cos(phi))};
        };
        const auto crater=[&](int i,int j) {
            i=std::clamp(i,0,side); j=std::clamp(j,0,side);
            r::ModelVertex v{};
            land.place(v,2.*i/side-1,2.*j/side-1,.5*h[j*(side+1)+i]);
            return v;
        };
        m.vertices.reserve(xs.size()*ys.size());
        m.indices.reserve(6*(xs.size()-1)*(ys.size()-1));
        const auto width=uint32_t(xs.size());
        for (int j:ys) for (int i:xs) {
            const auto k=uint32_t(m.vertices.size());
            auto& v=m.vertices.emplace_back();
            if (global) {
                v.pos=moon(i,j);
                v.nrm=r::normalize(v.pos);
                const double a=(-180+(i+.5)/16.)*degree;
                v.tangent={float(-std::sin(a)),0,float(-std::cos(a)),1};
                v.uv={float((i+.5)/cols),float(j==0 ? 0. : j==rows+1 ? 1. : (j-.5)/rows)};
                v.color=0xffffffffu;
                if (j>0 && j<=rows)
                    normal(v,moon((i+3)%cols,j)-moon((i+cols-3)%cols,j),
                           moon(i,std::min(j+3,rows+1))-moon(i,std::max(j-3,0)),v.nrm);
                land.globe(v);
                v.uv={coord(v.uv.x,1792,6144,w),coord(v.uv.y,896,4096,hgt)};
            } else {
                v=crater(i,j);
                normal(v,crater(i+1,j).pos-crater(i-1,j).pos,
                       crater(i,j+1).pos-crater(i,j-1).pos,{0,1,0});
            }
            if (!i || !j) continue;
            if (!global || j!=ys[1]) m.indices.insert(m.indices.end(),{k-width-1,k-1,k-width});
            if (!global || j!=rows+1) m.indices.insert(m.indices.end(),{k-width,k-1,k});
        }
        r::Primitive p;
        p.vertexCount=uint32_t(m.vertices.size()); p.indexCount=uint32_t(m.indices.size());
        p.material=0;
        m.meshes.emplace_back().primitives.push_back(p);
        m.nodes.emplace_back().mesh=0;
        m.batching.autoLod=false;
        m.materials.push_back(surface());
        m.finalize();
        return true;
    }
    bool ensure(gfx::Device& dev,Source& src,const Grid& land,bool global) {
        if (src.model) return true;
        src.model=std::make_unique<r::Model>();
        auto& m=*src.model;
        m.path=global ? "genesis/lunar/orbit" : "genesis/lunar/crater";
        if (!build(m,land,global)) return false;
        if (global) {
            // Upload one sheet at a time. Never hold both decoded images.
            m.images.resize(4);
            for (int k=0;k<2;++k) {
                auto& image=m.images[k];
                auto& centre=m.images[k+2];
                if (!loadMap(data,k ? "disk-normal.jpg" : "disk-color.jpg",6144,4096,image)) return false;
                repack(image,centre,k!=0);
                if (!uploadChart(dev,image,k!=0) || !uploadChart(dev,centre,k!=0,k==0)) return false;
            }
            src.own=m.images.size();
            src.centre=m.materials;
            auto& crop=src.centre.front();
            crop.baseTex=2; crop.normalTex=3;
            crop.uvScale={float(w)/span,float(hgt)/span};
            crop.uvOffset={-1792.f/span,-896.f/span};
            crop.alpha=r::AlphaMode::Blend; crop.castShadow=false;
            src.inset=m.materials;
            auto& inset=src.inset.front();
            const double u=(1792+(lon/degree+33.75)*span/27)/w;
            const double v=(896+(23.0625-lat/degree)*span/27)/hgt;
            const double a=double(w)/span*27*degree*radius*std::cos(lat)/393216.;
            const double b=double(hgt)/span*27*degree*radius/393216.;
            inset.baseTex=4; inset.normalTex=5;
            inset.uvScale={float(a),float(b)};
            inset.uvOffset={float(.5-u*a),float(.5-v*b)};
            inset.alpha=r::AlphaMode::Blend; inset.castShadow=false;
        } else {
            src.toned=m.materials;
            m.images.resize(2*levels);
        }
        std::printf("Lunar adaptive grid %s: %zu vertices, %zu triangles\n",
                    global?"globe":"Copernicus",m.vertices.size(),m.indices.size()/3);
        auto key=m.path;
        if (global) key+="-"+std::to_string(latitude)+"-"+std::to_string(longitude);
        return src.bounded(dev,m,key,global ? 8u<<20 : 5u<<20);
    }
};
