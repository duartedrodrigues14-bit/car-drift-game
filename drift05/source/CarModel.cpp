#include "CarModel.h"
#include <SDL_opengl.h>
#include <fstream>
#include <sstream>
#include <map>
#include <vector>
#include <string>
#include <cstdlib>
#include <algorithm>

struct ObjVertex { float x,y,z; };
struct ObjNormal { float x,y,z; };
struct ObjFaceIndex { int v,n; };
struct ObjMaterial { float r,g,b; ObjMaterial():r(.65f),g(.65f),b(.65f){} };
struct MeshBatch { std::string object, material; std::vector<ObjFaceIndex> indices; };
static int objIndex(int i, int size) { return i > 0 ? i-1 : size+i; }

static int wheelIndex(const std::string& name) {
    if (name.find("Wheel1A_LF_") != std::string::npos) return 0; // front left
    if (name.find("Wheel1A_RF_") != std::string::npos) return 1; // front right
    if (name.find("Wheel1A_LR_") != std::string::npos) return 2; // rear left
    if (name.find("Wheel1A_RR_") != std::string::npos) return 3; // rear right
    return -1;
}

CarModel::CarModel() : wheelPartCount(0), loaded(false) {}
CarModel::~CarModel() {} // OpenGL releases display lists when the SDL context is destroyed.

bool CarModel::loadOBJ(const std::string& objPath, const std::string& mtlPath) {
    std::ifstream mtl(mtlPath.c_str());
    std::map<std::string,ObjMaterial> materials;
    std::string line, currentMaterial;
    while (std::getline(mtl,line)) {
        std::istringstream ss(line); std::string key; ss>>key;
        if (key=="newmtl") { ss>>currentMaterial; materials[currentMaterial]=ObjMaterial(); }
        else if (key=="Kd" && !currentMaterial.empty()) ss>>materials[currentMaterial].r>>materials[currentMaterial].g>>materials[currentMaterial].b;
    }

    std::ifstream file(objPath.c_str());
    if (!file) return false;
    std::vector<ObjVertex> vertices;
    std::vector<ObjNormal> normals;
    std::vector<MeshBatch> batches;
    std::string currentObject, currentMat;
    MeshBatch batch;
    batch.object=""; batch.material="";
    auto flushBatch = [&]() {
        if (!batch.indices.empty()) batches.push_back(batch);
        batch=MeshBatch(); batch.object=currentObject; batch.material=currentMat;
    };

    while (std::getline(file,line)) {
        std::istringstream ss(line); std::string key; ss>>key;
        if (key=="v") { ObjVertex v{}; ss>>v.x>>v.y>>v.z; vertices.push_back(v); }
        else if (key=="vn") { ObjNormal n{}; ss>>n.x>>n.y>>n.z; normals.push_back(n); }
        else if (key=="o" || key=="g") {
            flushBatch(); std::getline(ss,currentObject);
            if (!currentObject.empty() && currentObject[0]==' ') currentObject.erase(0,1);
            batch.object=currentObject; batch.material=currentMat;
        }
        else if (key=="usemtl") {
            flushBatch(); ss>>currentMat; batch.object=currentObject; batch.material=currentMat;
        }
        else if (key=="f") {
            std::vector<ObjFaceIndex> face; std::string token;
            while (ss>>token) {
                ObjFaceIndex idx{};
                const size_t a=token.find('/'), b=token.find('/',a==std::string::npos?0:a+1);
                idx.v=std::atoi(token.substr(0,a).c_str());
                if (b!=std::string::npos && b+1<token.size()) idx.n=std::atoi(token.substr(b+1).c_str());
                face.push_back(idx);
            }
            for (size_t i=1;i+1<face.size();++i) {
                batch.indices.push_back(face[0]); batch.indices.push_back(face[i]); batch.indices.push_back(face[i+1]);
            }
        }
    }
    flushBatch();
    if (vertices.empty()) return false;

    for (const MeshBatch& b : batches) {
        if (b.indices.empty()) continue;
        ObjMaterial mat; std::map<std::string,ObjMaterial>::const_iterator found=materials.find(b.material);
        if (found!=materials.end()) mat=found->second;
        const int wi=wheelIndex(b.object);
        const unsigned int list=glGenLists(1);
        glNewList(list,GL_COMPILE);
        glColor3f(mat.r,mat.g,mat.b); glBegin(GL_TRIANGLES);
        for (const ObjFaceIndex& idx : b.indices) {
            const int vi=objIndex(idx.v,(int)vertices.size());
            if (vi<0 || vi>=(int)vertices.size()) continue;
            if (idx.n!=0) { const int ni=objIndex(idx.n,(int)normals.size()); if (ni>=0 && ni<(int)normals.size()) glNormal3f(normals[ni].x,normals[ni].y,normals[ni].z); }
            const ObjVertex& v=vertices[vi]; glVertex3f(v.x,v.y,v.z);
        }
        glEnd(); glEndList();
        if (wi>=0) {
            WheelPart p{}; p.displayList=list; p.color[0]=mat.r; p.color[1]=mat.g; p.color[2]=mat.b; p.wheel=wi;
            wheelParts.push_back(p); ++wheelPartCount;
        } else {
            Part p{}; p.displayList=list; p.color[0]=mat.r; p.color[1]=mat.g; p.color[2]=mat.b;
            parts.push_back(p);
        }
    }
    loaded=!parts.empty();
    return loaded;
}

void CarModel::draw() const {
    if (!loaded) return;
    for (const Part& p : parts) { glColor3f(p.color[0],p.color[1],p.color[2]); glCallList(p.displayList); }
}

void CarModel::drawWheels(float steeringDegrees, float frontCamberDegrees,
                          float rearCamberDegrees, float frontYOffset,
                          float rearYOffset, float spinDegrees) const {
    if (wheelPartCount==0) return;
    // Pivots measured from the supplied S15 mesh; X is lateral, Y vertical, Z longitudinal.
    const float centers[4][3] = {
        { .735f,.312f, 1.258f}, {-.735f,.312f, 1.258f},
        { .735f,.313f,-1.269f}, {-.735f,.313f,-1.269f}
    };
    for (int wheel=0; wheel<4; ++wheel) {
        const bool front=wheel<2;
        glPushMatrix();
        glTranslatef(centers[wheel][0], centers[wheel][1]+(front?frontYOffset:rearYOffset), centers[wheel][2]);
        if (front) glRotatef(steeringDegrees,0,1,0);
        glRotatef(front?frontCamberDegrees:rearCamberDegrees,0,0,1);
        glRotatef(spinDegrees,1,0,0);
        glTranslatef(-centers[wheel][0],-centers[wheel][1],-centers[wheel][2]);
        for (const WheelPart& p : wheelParts) if (p.wheel==wheel) {
            glColor3f(p.color[0],p.color[1],p.color[2]); glCallList(p.displayList);
        }
        glPopMatrix();
    }
}
