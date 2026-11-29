#include "Vehicle.h"
#include "EngineAudio.h"
#include "CarModel.h"
#include "TrackWorld.h"
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_opengl.h>
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>
#include <algorithm>

static const float PI = 3.1415926535f;
static float clampf(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }
static Vehicle car;
static bool running = true;
static bool garageMode = true;
static int garageSelection = 0;
static VehicleTuning setup;

static bool lightsOn = false;
static float cameraX = 0.0f;
static float cameraZ = 0.0f;
static float cameraYaw = 0.0f;
static float cameraRoll = 0.0f;
static bool cameraInitialized = false;
static float wheelSpinDegrees = 0.0f;
static EngineAudio engineAudio;
static CarModel s15Model;
static TrackWorld trackWorld;
struct Mark { float x1,z1,x2,z2,life; };
struct Smoke { float x,z,y,life,size; };
static std::vector<Mark> tireMarks;
static std::vector<Smoke> smokePuffs;
static unsigned int effectSeed = 1234567u;
static float random01() { effectSeed = effectSeed * 1664525u + 1013904223u; return float((effectSeed >> 8) & 0xFFFFFF) / 16777215.0f; }

static void updateEffects(const VehicleState& s, float dt) {
    const float h=s.heading, rightX=std::cos(h), rightZ=-std::sin(h);
    const float rearX=s.x-std::sin(h)*1.25f, rearZ=s.z-std::cos(h)*1.25f;
    if (s.drifting && s.speedKmh>24.0f) {
        Mark m{};
        m.x1=rearX-rightX*.70f; m.z1=rearZ-rightZ*.70f;
        m.x2=rearX+rightX*.70f; m.z2=rearZ+rightZ*.70f; m.life=1.0f;
        tireMarks.push_back(m);
        if (tireMarks.size()>2600) tireMarks.erase(tireMarks.begin(),tireMarks.begin()+300);
        if (random01()<0.72f) {
            for(int side=-1;side<=1;side+=2) {
                Smoke p{}; p.x=rearX+rightX*(.7f*side); p.z=rearZ+rightZ*(.7f*side);
                p.y=trackWorld.roadHeight(p.z)+.16f; p.life=.65f+random01()*.45f; p.size=.12f+random01()*.20f;
                smokePuffs.push_back(p);
            }
        }
    }
    for(auto& m:tireMarks) m.life=std::max(0.0f,m.life-dt*.012f);
    for(auto& p:smokePuffs) { p.life-=dt; p.y+=dt*.75f; p.size+=dt*.30f; }
    smokePuffs.erase(std::remove_if(smokePuffs.begin(),smokePuffs.end(),[](const Smoke& p){return p.life<=0;}),smokePuffs.end());
    if(tireMarks.size()>0 && tireMarks.front().life<=0) {
        tireMarks.erase(std::remove_if(tireMarks.begin(),tireMarks.end(),[](const Mark& m){return m.life<=0;}),tireMarks.end());
    }
}

static void drawEffects() {
    glDisable(GL_LIGHTING);
    glLineWidth(3.0f);
    glBegin(GL_LINES);
    for(const auto& m:tireMarks) {
        float alpha=std::max(.08f,m.life);
        glColor4f(.025f,.025f,.025f,alpha);
        glVertex3f(m.x1,trackWorld.roadHeight(m.z1)+.055f,m.z1); glVertex3f(m.x2,trackWorld.roadHeight(m.z2)+.055f,m.z2);
    }
    glEnd();
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glPointSize(10.0f);
    glBegin(GL_POINTS);
    for(const auto& p:smokePuffs) {
        float a=std::max(0.0f,std::min(0.5f,p.life*.55f));
        glColor4f(.72f,.74f,.76f,a);
        glVertex3f(p.x,p.y,p.z);
    }
    glEnd();
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}


static void box(float x,float y,float z,float sx,float sy,float sz) {
    glPushMatrix(); glTranslatef(x,y,z); glScalef(sx,sy,sz);
    glBegin(GL_QUADS);
    glNormal3f(0,0,1); glVertex3f(-.5f,-.5f,.5f); glVertex3f(.5f,-.5f,.5f); glVertex3f(.5f,.5f,.5f); glVertex3f(-.5f,.5f,.5f);
    glNormal3f(0,0,-1); glVertex3f(.5f,-.5f,-.5f); glVertex3f(-.5f,-.5f,-.5f); glVertex3f(-.5f,.5f,-.5f); glVertex3f(.5f,.5f,-.5f);
    glNormal3f(0,1,0); glVertex3f(-.5f,.5f,.5f); glVertex3f(.5f,.5f,.5f); glVertex3f(.5f,.5f,-.5f); glVertex3f(-.5f,.5f,-.5f);
    glNormal3f(0,-1,0); glVertex3f(-.5f,-.5f,-.5f); glVertex3f(.5f,-.5f,-.5f); glVertex3f(.5f,-.5f,.5f); glVertex3f(-.5f,-.5f,.5f);
    glNormal3f(1,0,0); glVertex3f(.5f,-.5f,.5f); glVertex3f(.5f,-.5f,-.5f); glVertex3f(.5f,.5f,-.5f); glVertex3f(.5f,.5f,.5f);
    glNormal3f(-1,0,0); glVertex3f(-.5f,-.5f,-.5f); glVertex3f(-.5f,-.5f,.5f); glVertex3f(-.5f,.5f,.5f); glVertex3f(-.5f,.5f,-.5f);
    glEnd(); glPopMatrix();
}

static void cylinderWheel(float x,float y,float z,float steer) {
    glPushMatrix();
    glTranslatef(x,y,z);
    glRotatef(steer,0,1,0);
    glRotatef(90,0,0,1); // cylinder axis along car width
    const int n=16; const float r=.36f, half=.12f;
    glColor3f(.035f,.04f,.045f);
    glBegin(GL_QUAD_STRIP);
    for(int i=0;i<=n;i++){float a=2*PI*i/n; float yy=std::cos(a)*r, zz=std::sin(a)*r;
        glNormal3f(0,std::cos(a),std::sin(a)); glVertex3f(-half,yy,zz); glVertex3f(half,yy,zz);}
    glEnd();
    glColor3f(.45f,.47f,.49f);
    glBegin(GL_TRIANGLE_FAN); glVertex3f(half,0,0);
    for(int i=0;i<=n;i++){float a=2*PI*i/n;glVertex3f(half,std::cos(a)*.19f,std::sin(a)*.19f);} glEnd();
    glBegin(GL_TRIANGLE_FAN); glVertex3f(-half,0,0);
    for(int i=0;i<=n;i++){float a=2*PI*i/n;glVertex3f(-half,std::cos(a)*.19f,std::sin(a)*.19f);} glEnd();
    glPopMatrix();
}

static void drawHeadlightBeams(const VehicleState& s) {
    if (!lightsOn) return;
    glPushMatrix();
    glTranslatef(s.x, trackWorld.roadHeight(s.z) + 0.025f, s.z);
    glRotatef(s.heading*180.0f/PI, 0, 1, 0);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // Soft, low-poly beams projected forward from the front of the S15.
    glBegin(GL_TRIANGLES);
    glColor4f(1.0f, 0.94f, 0.70f, 0.20f);
    glVertex3f(-0.48f, 0.10f, 1.65f);
    glVertex3f(-2.10f, 0.012f, 13.0f);
    glVertex3f(0.10f, 0.012f, 13.0f);
    glVertex3f(0.48f, 0.10f, 1.65f);
    glVertex3f(-0.10f, 0.012f, 13.0f);
    glVertex3f(2.10f, 0.012f, 13.0f);
    glEnd();
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glPopMatrix();
}

static void drawCar(const VehicleState& s) {
    glPushMatrix();
    const float frontOffset = (setup.frontRideHeightMm - 90.0f) * 0.0015f - s.frontSuspension;
    const float rearOffset = (setup.rearRideHeightMm - 90.0f) * 0.0015f - s.rearSuspension;
    const float averageOffset = (frontOffset + rearOffset) * 0.5f;
    const float rakePitch = (rearOffset - frontOffset) * 5.0f;
    glTranslatef(s.x, trackWorld.roadHeight(s.z) + .015f + averageOffset, s.z);
    glRotatef(s.heading*180.0f/PI,0,1,0);
    glRotatef(rakePitch + s.bodyPitchDeg - std::atan(trackWorld.roadGrade(s.z))*180.0f/PI,1,0,0);
    glRotatef(s.bodyRollDeg,0,0,1);
    if (s15Model.isLoaded()) {
        // The imported S15 model is already scaled to approximately real dimensions.
        s15Model.draw();
        const float frontYOffset=frontOffset-averageOffset;
        const float rearYOffset=rearOffset-averageOffset;
        s15Model.drawWheels(s.steerAngle*180.0f/PI, setup.frontCamberDeg, setup.rearCamberDeg,
                            frontYOffset, rearYOffset, wheelSpinDegrees);
    } else {
        // Visible fallback if the model files are missing.
        glColor3f(.72f,.08f,.055f); box(0,.58f,0,1.82f,.48f,4.35f);
        glColor3f(.12f,.18f,.22f); box(0,.95f,-.20f,1.38f,.58f,1.75f);
        cylinderWheel(-.98f,.22f,1.35f,s.steerAngle*180.0f/PI);
        cylinderWheel(.98f,.22f,1.35f,s.steerAngle*180.0f/PI);
        cylinderWheel(-.98f,.22f,-1.35f,0); cylinderWheel(.98f,.22f,-1.35f,0);
    }
    glPopMatrix();
}


static unsigned int sceneryHash(unsigned int v) {
    v ^= v >> 16; v *= 0x7feb352du; v ^= v >> 15; v *= 0x846ca68bu; v ^= v >> 16;
    return v;
}
static float sceneryRand(unsigned int seed) {
    return float(sceneryHash(seed) & 0x00ffffffu) / 16777215.0f;
}
static void drawTree(float x, float y, float z, float scale, unsigned int seed) {
    const float trunkH=2.0f*scale;
    glColor3f(.22f,.13f,.065f);
    glBegin(GL_QUADS);
    glVertex3f(x-.13f*scale,y,z); glVertex3f(x+.13f*scale,y,z);
    glVertex3f(x+.09f*scale,y+trunkH,z); glVertex3f(x-.09f*scale,y+trunkH,z);
    glVertex3f(x,y,z-.13f*scale); glVertex3f(x,y,z+.13f*scale);
    glVertex3f(x,y+trunkH,z+.09f*scale); glVertex3f(x,y+trunkH,z-.09f*scale);
    glEnd();
    const float crownY=y+trunkH;
    for(int tier=0;tier<3;++tier) {
        const float radius=(1.05f-.19f*tier)*scale;
        const float base=crownY+(tier*.62f)*scale;
        const float tip=base+1.65f*scale;
        const float shade=.17f+.035f*float((seed+tier)%4);
        glColor3f(.045f,shade,.065f);
        glBegin(GL_TRIANGLES);
        for(int i=0;i<7;++i) {
            const float a=2.0f*PI*float(i)/7.0f;
            const float b=2.0f*PI*float(i+1)/7.0f;
            glVertex3f(x+std::cos(a)*radius,base,z+std::sin(a)*radius);
            glVertex3f(x+std::cos(b)*radius,base,z+std::sin(b)*radius);
            glVertex3f(x,tip,z);
        }
        glEnd();
    }
}
static void drawRock(float x,float y,float z,float scale) {
    glColor3f(.27f,.28f,.27f);
    glBegin(GL_TRIANGLES);
    const float r=scale;
    glVertex3f(x-r,y,z-r); glVertex3f(x+r,y,z-r); glVertex3f(x,y+r*.85f,z);
    glVertex3f(x+r,y,z-r); glVertex3f(x+r,y,z+r); glVertex3f(x,y+r*.85f,z);
    glVertex3f(x+r,y,z+r); glVertex3f(x-r,y,z+r); glVertex3f(x,y+r*.85f,z);
    glVertex3f(x-r,y,z+r); glVertex3f(x-r,y,z-r); glVertex3f(x,y+r*.85f,z);
    glEnd();
}
static void drawScenery(const std::vector<TrackChunk>& chunks) {
    // Deterministic roadside vegetation: the same chunk always produces the same trees.
    for(const TrackChunk& chunk:chunks) {
        const float zBase=chunk.z*TrackWorld::CHUNK_SIZE;
        for(int i=0;i<5;++i) {
            const float z=zBase+10.0f+i*20.0f;
            const float roadX=trackWorld.roadCenterX(z);
            for(int side=-1;side<=1;side+=2) {
                const unsigned int key=chunk.seed ^ unsigned(i*97+side*131);
                const float offset=10.5f+sceneryRand(key)*12.0f;
                const float x=roadX+side*offset;
                const float ground=trackWorld.roadHeight(z)-.10f;
                if(sceneryRand(key+17u)>.22f) drawTree(x,ground,z,.72f+sceneryRand(key+31u)*.65f,key);
                else drawRock(x,ground,z,.7f+sceneryRand(key+41u)*1.4f);
            }
        }
        // Low-poly mountain ridges beyond the tree line frame the road.
        for(int side=-1;side<=1;side+=2) {
            const float z=zBase+50.0f;
            const float x=trackWorld.roadCenterX(z)+side*(48.0f+sceneryRand(chunk.seed+unsigned(side*19))*18.0f);
            const float y=trackWorld.roadHeight(z)-1.0f;
            const float radius=22.0f+sceneryRand(chunk.seed+unsigned(side*37))*16.0f;
            const float peak=12.0f+sceneryRand(chunk.seed+unsigned(side*53))*18.0f;
            glColor3f(.19f,.25f,.20f);
            glBegin(GL_TRIANGLES);
            for(int i=0;i<10;++i) {
                const float a=2.0f*PI*float(i)/10.0f;
                const float b=2.0f*PI*float(i+1)/10.0f;
                glVertex3f(x+std::cos(a)*radius,y,z+std::sin(a)*radius);
                glVertex3f(x+std::cos(b)*radius,y,z+std::sin(b)*radius);
                glVertex3f(x,y+peak,z);
            }
            glEnd();
        }
    }
}
static void drawGuardrails(float zMin,float zMax) {
    // Guardrails are deliberately placed outside the asphalt edge.
    glLineWidth(4.0f);
    glColor3f(.55f,.57f,.58f);
    glBegin(GL_LINES);
    for(float z=zMin;z<zMax;z+=4.0f) {
        const float z2=std::min(z+4.0f,zMax);
        for(int side=-1;side<=1;side+=2) {
            const float x1=trackWorld.roadCenterX(z)+side*5.45f;
            const float x2=trackWorld.roadCenterX(z2)+side*5.45f;
            const float y1=trackWorld.roadHeight(z)+.78f;
            const float y2=trackWorld.roadHeight(z2)+.78f;
            glVertex3f(x1,y1,z); glVertex3f(x2,y2,z2);
        }
    }
    glEnd();
    glLineWidth(2.0f);
    glColor3f(.28f,.30f,.31f);
    glBegin(GL_LINES);
    for(float z=zMin;z<=zMax;z+=4.0f) for(int side=-1;side<=1;side+=2) {
        const float x=trackWorld.roadCenterX(z)+side*5.45f;
        glVertex3f(x,trackWorld.roadHeight(z)+.05f,z);
        glVertex3f(x,trackWorld.roadHeight(z)+.82f,z);
    }
    glEnd();
}

static void drawWorld(const VehicleState& s) {
    glDisable(GL_LIGHTING);
    // Streamed terrain: 25 active chunks, each containing a 5 x 5 grid of cells.
    const std::vector<TrackChunk>& chunks = trackWorld.chunks();
    const float cell = TrackWorld::CHUNK_SIZE / TrackWorld::CELLS_PER_CHUNK;
    glBegin(GL_QUADS);
    for (const TrackChunk& chunk : chunks) {
        const float baseX = chunk.x * TrackWorld::CHUNK_SIZE;
        const float baseZ = chunk.z * TrackWorld::CHUNK_SIZE;
        for (int iz=0; iz<TrackWorld::CELLS_PER_CHUNK; ++iz) {
            for (int ix=0; ix<TrackWorld::CELLS_PER_CHUNK; ++ix) {
                const float x0=baseX+ix*cell, x1=x0+cell;
                const float z0=baseZ+iz*cell, z1=z0+cell;
                const float y0=trackWorld.roadHeight(z0)-.12f;
                const float y1=trackWorld.roadHeight(z1)-.12f;
                const bool alternate=((chunk.x*5+ix+chunk.z*7+iz)&1)!=0;
                if (alternate) glColor3f(.13f,.23f,.14f); else glColor3f(.16f,.27f,.16f);
                glVertex3f(x0,y0,z0); glVertex3f(x1,y0,z0);
                glVertex3f(x1,y1,z1); glVertex3f(x0,y1,z1);
            }
        }
    }
    glEnd();

    drawScenery(chunks);

    // Continuous asphalt ribbon. Its centreline and elevation are deterministic
    // functions of world Z, so the road joins perfectly across chunk borders.
    float zMin=1.0e9f, zMax=-1.0e9f;
    for (const TrackChunk& c : chunks) {
        zMin=std::min(zMin,c.z*TrackWorld::CHUNK_SIZE);
        zMax=std::max(zMax,(c.z+1)*TrackWorld::CHUNK_SIZE);
    }
    const float halfRoad=4.8f;
    glColor3f(.105f,.112f,.12f);
    glBegin(GL_QUAD_STRIP);
    for(float z=zMin; z<=zMax+0.01f; z+=3.0f) {
        const float x=trackWorld.roadCenterX(z);
        const float dx=(trackWorld.roadCenterX(z+1.0f)-trackWorld.roadCenterX(z-1.0f))*.5f;
        const float inv=1.0f/std::sqrt(1.0f+dx*dx);
        const float nx=inv, nz=-dx*inv;
        const float y=trackWorld.roadHeight(z)+.025f;
        glVertex3f(x-nx*halfRoad,y,z-nz*halfRoad);
        glVertex3f(x+nx*halfRoad,y,z+nz*halfRoad);
    }
    glEnd();

    // Edge lines follow the local road normal; centre dashes are spaced evenly.
    glLineWidth(2.0f);
    glColor3f(.82f,.80f,.68f);
    glBegin(GL_LINES);
    for(float z=zMin; z<zMax; z+=3.0f) {
        const float z2=std::min(z+3.0f,zMax);
        for(int side=-1;side<=1;side+=2) {
            const float x1=trackWorld.roadCenterX(z), x2=trackWorld.roadCenterX(z2);
            const float d1=(trackWorld.roadCenterX(z+1.0f)-trackWorld.roadCenterX(z-1.0f))*.5f;
            const float d2=(trackWorld.roadCenterX(z2+1.0f)-trackWorld.roadCenterX(z2-1.0f))*.5f;
            const float n1=1.0f/std::sqrt(1.0f+d1*d1), n2=1.0f/std::sqrt(1.0f+d2*d2);
            glVertex3f(x1+n1*halfRoad*.91f*side,trackWorld.roadHeight(z)+.048f,z-d1*n1*halfRoad*.91f*side);
            glVertex3f(x2+n2*halfRoad*.91f*side,trackWorld.roadHeight(z2)+.048f,z2-d2*n2*halfRoad*.91f*side);
        }
    }
    glEnd();
    glColor3f(.95f,.72f,.24f);
    glBegin(GL_LINES);
    for(float z=zMin; z<zMax; z+=18.0f) {
        const float z2=std::min(z+8.0f,zMax);
        glVertex3f(trackWorld.roadCenterX(z),trackWorld.roadHeight(z)+.052f,z);
        glVertex3f(trackWorld.roadCenterX(z2),trackWorld.roadHeight(z2)+.052f,z2);
    }
    glEnd();
    drawGuardrails(zMin,zMax);
    glEnable(GL_LIGHTING);
}

static void drawGarageScreen() {
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); glOrtho(-1,1,-1,1,-1,1);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    // Simple clean garage floor and setup panel, using immediate-mode geometry only.
    glColor3f(.075f,.085f,.10f);
    glBegin(GL_QUADS); glVertex2f(-1,-1); glVertex2f(1,-1); glVertex2f(1,1); glVertex2f(-1,1); glEnd();
    glColor3f(.13f,.15f,.17f);
    glBegin(GL_QUADS); glVertex2f(-.94f,-.82f); glVertex2f(.94f,-.82f); glVertex2f(.94f,.82f); glVertex2f(-.94f,.82f); glEnd();
    const float values[4] = {setup.frontRideHeightMm, setup.rearRideHeightMm, setup.frontCamberDeg, setup.rearCamberDeg};
    const float mins[4] = {50,50,-8,-8}, maxs[4] = {140,140,0,0};
    for (int i=0;i<4;i++) {
        const float y=.48f-i*.27f;
        glColor3f(i==garageSelection?.95f:.42f, i==garageSelection?.62f:.48f, i==garageSelection?.16f:.56f);
        glBegin(GL_QUADS); glVertex2f(-.72f,y-.035f); glVertex2f(.72f,y-.035f); glVertex2f(.72f,y+.035f); glVertex2f(-.72f,y+.035f); glEnd();
        const float t=(values[i]-mins[i])/(maxs[i]-mins[i]);
        glColor3f(.95f,.65f,.18f);
        glBegin(GL_QUADS); glVertex2f(-.68f,y-.012f); glVertex2f(-.68f+1.36f*std::max(0.0f,std::min(1.0f,t)),y-.012f); glVertex2f(-.68f+1.36f*std::max(0.0f,std::min(1.0f,t)),y+.012f); glVertex2f(-.68f,y+.012f); glEnd();
    }
    // Highlight the selected row with a bright marker.
    const float sy=.48f-garageSelection*.27f;
    glColor3f(1.0f,.72f,.22f);
    glBegin(GL_QUADS); glVertex2f(-.80f,sy-.045f); glVertex2f(-.76f,sy-.045f); glVertex2f(-.76f,sy+.045f); glVertex2f(-.80f,sy+.045f); glEnd();
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glMatrixMode(GL_MODELVIEW); glPopMatrix();
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

static void updateGarageTitle(SDL_Window* window) {
    const char* names[] = {"Altura dianteira", "Altura traseira", "Camber dianteiro", "Camber traseiro"};
    char title[256];
    std::snprintf(title,sizeof(title),"Garagem inicial | %s: %.1f | Cima/Baixo selecionar, Esquerda/Direita ajustar, ENTER conduzir",
        names[garageSelection], garageSelection<2 ? (garageSelection==0?setup.frontRideHeightMm:setup.rearRideHeightMm) : (garageSelection==2?setup.frontCamberDeg:setup.rearCamberDeg));
    SDL_SetWindowTitle(window,title);
}

static void drawHud(const VehicleState& s) {
    char title[256];
    std::snprintf(title,sizeof(title),"Drift Realista 0.5.2 | %.0f km/h | GEAR %d | RPM %.0f | DRIFT %.1f deg | PONTOS %.0f | CHUNKS %d",
        s.speedKmh,s.gear,s.rpm,s.driftAngle,s.score,trackWorld.loadedChunkCount());
    SDL_SetWindowTitle(SDL_GL_GetCurrentWindow(),title);
}

int main(int argc,char** argv) {
    SDL_SetMainReady();
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER|SDL_INIT_AUDIO)!=0) return 1;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    SDL_Window* window=SDL_CreateWindow("Drift Realista 0.5.2 - Mundo Infinito",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1280,720,SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE);
    if(!window){SDL_Quit();return 2;}
    updateGarageTitle(window);
    SDL_GLContext context=SDL_GL_CreateContext(window);
    SDL_GL_SetSwapInterval(1);
    SDL_GameController* pad=nullptr;
    for(int i=0;i<SDL_NumJoysticks();++i) if(SDL_IsGameController(i)){pad=SDL_GameControllerOpen(i);if(pad)break;}
    glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glEnable(GL_COLOR_MATERIAL);
    GLfloat lightPos[]={-4,10,5,1}; glLightfv(GL_LIGHT0,GL_POSITION,lightPos);
    bool lightKeyLatch=false;
    const bool modelOK=s15Model.loadOBJ("assets/cars/nissan_silvia_s15/silvia_s15.obj", "assets/cars/nissan_silvia_s15/material.mtl");
    (void)modelOK;
    glEnable(GL_NORMALIZE);
    car.setTuning(setup);
    engineAudio.start();
    cameraX=car.state().x; cameraZ=car.state().z; cameraInitialized=true;
    trackWorld.update(car.state().x,car.state().z);
    Uint64 last=SDL_GetPerformanceCounter();
    while(running){
        SDL_Event e; while(SDL_PollEvent(&e)){
            if(e.type==SDL_QUIT) running=false;
            if(e.type==SDL_KEYDOWN && e.key.keysym.sym==SDLK_ESCAPE) running=false;
            if(e.type==SDL_KEYDOWN && e.key.keysym.sym==SDLK_r) car.reset();
            if(garageMode && e.type==SDL_KEYDOWN && !e.key.repeat) {
                const SDL_Keycode key=e.key.keysym.sym;
                if(key==SDLK_UP) garageSelection=(garageSelection+3)%4;
                else if(key==SDLK_DOWN) garageSelection=(garageSelection+1)%4;
                else if(key==SDLK_LEFT || key==SDLK_RIGHT) {
                    const float direction=(key==SDLK_RIGHT)?1.0f:-1.0f;
                    if(garageSelection==0) setup.frontRideHeightMm=std::max(50.0f,std::min(140.0f,setup.frontRideHeightMm+direction*2.0f));
                    if(garageSelection==1) setup.rearRideHeightMm=std::max(50.0f,std::min(140.0f,setup.rearRideHeightMm+direction*2.0f));
                    if(garageSelection==2) setup.frontCamberDeg=std::max(-8.0f,std::min(0.0f,setup.frontCamberDeg+direction*.25f));
                    if(garageSelection==3) setup.rearCamberDeg=std::max(-8.0f,std::min(0.0f,setup.rearCamberDeg+direction*.25f));
                    car.setTuning(setup);
                } else if(key==SDLK_RETURN || key==SDLK_KP_ENTER) garageMode=false;
                else if(key==SDLK_BACKSPACE) { setup=VehicleTuning{}; car.setTuning(setup); }
                updateGarageTitle(window);
            }
        }
        const Uint8* k=SDL_GetKeyboardState(nullptr);
        VehicleInput in;
        if(garageMode) { in=VehicleInput{}; } else {
        in.throttle=(k[SDL_SCANCODE_W]||k[SDL_SCANCODE_UP])?1.0f:0.0f;
        in.brake=(k[SDL_SCANCODE_S]||k[SDL_SCANCODE_DOWN])?1.0f:0.0f;
        in.steer=-((k[SDL_SCANCODE_A]||k[SDL_SCANCODE_LEFT]?-1.0f:0.0f)+(k[SDL_SCANCODE_D]||k[SDL_SCANCODE_RIGHT]?1.0f:0.0f));
        in.handbrake=k[SDL_SCANCODE_SPACE]!=0;
        in.shiftUp=k[SDL_SCANCODE_E]!=0;
        in.shiftDown=k[SDL_SCANCODE_Q]!=0;
        if(pad){
            const Sint16 lx=SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_LEFTX);
            in.steer=std::fabs(lx)>5000?-lx/32767.0f:0.0f;
            in.throttle=std::max(in.throttle,SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_TRIGGERRIGHT)/32767.0f);
            in.brake=std::max(in.brake,SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_TRIGGERLEFT)/32767.0f);
            in.handbrake=in.handbrake||SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_X);
            in.shiftUp=in.shiftUp||SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_Y);
            in.shiftDown=in.shiftDown||SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_B);
            if(SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_DPAD_UP) && !lightKeyLatch) lightsOn=!lightsOn;
        }
        }
        const bool lk=k[SDL_SCANCODE_1]!=0;
        if(lk&&!lightKeyLatch) lightsOn=!lightsOn;
        lightKeyLatch=lk || (pad && SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_DPAD_UP));
        const Uint64 now=SDL_GetPerformanceCounter();
        float dt=float(now-last)/float(SDL_GetPerformanceFrequency()); last=now;
        if(!garageMode) car.update(in,dt,trackWorld.roadGrade(car.state().z),trackWorld.roadOffset(car.state().x,car.state().z));
        const VehicleState& liveState=car.state();
        trackWorld.update(liveState.x,liveState.z);
        wheelSpinDegrees += (liveState.speedKmh / 3.6f) / 0.33f * dt * 180.0f / PI;
        if(wheelSpinDegrees>36000.0f || wheelSpinDegrees< -36000.0f) wheelSpinDegrees=std::fmod(wheelSpinDegrees,360.0f);
        engineAudio.setRPM(liveState.rpm);
        engineAudio.setLoad(in.throttle);
        if(!garageMode) updateEffects(liveState,dt);
        int w,h; SDL_GetWindowSize(window,&w,&h); glViewport(0,0,w,h);
        glClearColor(.34f,.48f,.61f,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION); glLoadIdentity();
        const float aspect=float(w)/float(h?h:1);
        glFrustum(-.08*aspect,.08*aspect,-.08,.08,.1,250.0);
        const VehicleState& s=car.state();
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        // Smooth follow camera: damped position avoids abrupt jumps while drifting.
        if (!cameraInitialized) { cameraX=s.x; cameraZ=s.z; cameraInitialized=true; }
        const float cameraBlend=1.0f-std::exp(-4.5f*dt);
        cameraX += (s.x-cameraX)*cameraBlend;
        cameraZ += (s.z-cameraZ)*cameraBlend;
        // Camera gently anticipates the drift instead of rigidly matching the chassis.
        const float desiredCameraYaw = 180.0f - s.heading*180.0f/PI + s.driftAngle*0.12f;
        float yawDelta = desiredCameraYaw - cameraYaw;
        while(yawDelta > 180.0f) yawDelta -= 360.0f;
        while(yawDelta < -180.0f) yawDelta += 360.0f;
        cameraYaw += yawDelta * (1.0f-std::exp(-3.2f*dt));
        const float desiredCameraRoll = clampf(s.driftAngle * 0.10f, -4.0f, 4.0f);
        cameraRoll += (desiredCameraRoll-cameraRoll) * (1.0f-std::exp(-2.8f*dt));
        // OpenGL 2.1 camera transform; avoids a dependency on GLU.
        glRotatef(cameraRoll,0,0,1);
        glRotatef(14.0f - std::atan(trackWorld.roadGrade(cameraZ))*25.0f,1,0,0);
        glRotatef(cameraYaw,0,1,0);
        {
            const float camHeading = (180.0f - cameraYaw)*PI/180.0f; // direction the camera looks along (x=sin, z=cos)
            const float camDist = 8.5f;
            const float camPosX = cameraX - std::sin(camHeading)*camDist;
            const float camPosZ = cameraZ - std::cos(camHeading)*camDist;
            glTranslatef(-camPosX,-(trackWorld.roadHeight(cameraZ)+3.6f),-camPosZ);
        }
        drawWorld(s); drawHeadlightBeams(s); drawEffects(); drawCar(s);
        if(garageMode) drawGarageScreen(); else drawHud(s);
        SDL_GL_SwapWindow(window);
    }
    engineAudio.stop();
    if(pad) SDL_GameControllerClose(pad);
    SDL_GL_DeleteContext(context); SDL_DestroyWindow(window); SDL_Quit();
    return 0;
}
