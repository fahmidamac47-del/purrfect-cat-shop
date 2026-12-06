

#ifdef _WIN32 
  #include <windows.h> 
  #include <GL/freeglut.h> 
#else 
  #include <GL/freeglut.h> 
#endif 

#include <cmath> 
#include <cstring> 
#include <cstdio> 
#include <cstdlib> 
#include <ctime> 
#include <string> 
#include <vector> 
#include <deque> 
#include <algorithm>
#include <sstream>
#include <map>


// ───────────────────────────────────────────────────────────────────────────── 
//  Constants 
// ───────────────────────────────────────────────────────────────────────────── 
const int WIN_W  = 1200; 
const int WIN_H  = 750; 
const float PI   = 3.14159265f; 

// World is wider than the window – camera pans over it 
const float WORLD_W = 3200.0f; 
const float WORLD_H = 750.0f; 

const int MAX_CATS = 10;

// ───────────────────────────────────────────────────────────────────────────── 
//  Math helpers 
// ───────────────────────────────────────────────────────────────────────────── 
float clamp(float v, float lo, float hi){ return v<lo?lo:(v>hi?hi:v); } 
float lerp(float a, float b, float t)   { return a + (b-a)*t; } 
float dist2(float ax,float ay,float bx,float by){ 
    return sqrtf((ax-bx)*(ax-bx)+(ay-by)*(ay-by)); 
} 

// ───────────────────────────────────────────────────────────────────────────── 
//  Draw helpers 
// ───────────────────────────────────────────────────────────────────────────── 
void setColor (float r,float g,float b)        { glColor3f(r,g,b); } 
void setColor4(float r,float g,float b,float a){ glColor4f(r,g,b,a); } 

void drawRect(float x,float y,float w,float h){ 
    glBegin(GL_QUADS); 
    glVertex2f(x,y);   glVertex2f(x+w,y); 
    glVertex2f(x+w,y+h); glVertex2f(x,y+h); 
    glEnd(); 
} 
void drawCircle(float cx,float cy,float r,int seg,bool fill);
void drawRoundedRect(float x,float y,float w,float h,float r,bool fill=true){
    r=clamp(r,0.0f,std::min(w,h)*0.5f);
    if(fill){
        drawRect(x+r,y,w-2*r,h); drawRect(x,y+r,r,h-2*r); drawRect(x+w-r,y+r,r,h-2*r);
        drawCircle(x+r,y+r,r,18,true); drawCircle(x+w-r,y+r,r,18,true);
        drawCircle(x+r,y+h-r,r,18,true); drawCircle(x+w-r,y+h-r,r,18,true);
    }else{
        glBegin(GL_LINE_LOOP);
        for(int i=0;i<=18;i++){float a=PI+PI*0.5f*i/18; glVertex2f(x+r+cosf(a)*r,y+r+sinf(a)*r);}
        for(int i=0;i<=18;i++){float a=1.5f*PI+PI*0.5f*i/18; glVertex2f(x+w-r+cosf(a)*r,y+r+sinf(a)*r);}
        for(int i=0;i<=18;i++){float a=PI*0.5f*i/18; glVertex2f(x+w-r+cosf(a)*r,y+h-r+sinf(a)*r);}
        for(int i=0;i<=18;i++){float a=PI*0.5f+PI*0.5f*i/18; glVertex2f(x+r+cosf(a)*r,y+h-r+sinf(a)*r);}
        glEnd();
    }
}
void drawPanel(float x,float y,float w,float h,float alpha=0.82f){
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    setColor4(0.055f,0.075f,0.11f,alpha); drawRoundedRect(x,y,w,h,14,true);
    setColor4(0.25f,0.55f,0.72f,0.45f); glLineWidth(1.4f); drawRoundedRect(x,y,w,h,14,false); glLineWidth(1);
    glDisable(GL_BLEND);
}

void drawRectGrad(float x,float y,float w,float h, 
                  float r0,float g0,float b0,float r1,float g1,float b1){ 
    glBegin(GL_QUADS); 
    glColor3f(r0,g0,b0); glVertex2f(x,y);   glVertex2f(x+w,y); 
    glColor3f(r1,g1,b1); glVertex2f(x+w,y+h); glVertex2f(x,y+h); 
    glEnd(); 
} 
void drawRectOutline(float x,float y,float w,float h,float lw=1.5f){ 
    glLineWidth(lw); 
    glBegin(GL_LINE_LOOP); 
    glVertex2f(x,y);   glVertex2f(x+w,y); 
    glVertex2f(x+w,y+h); glVertex2f(x,y+h); 
    glEnd(); 
    glLineWidth(1); 
} 
void drawCircle(float cx,float cy,float r,int seg=48,bool fill=true){ 
    glBegin(fill?GL_TRIANGLE_FAN:GL_LINE_LOOP); 
    if(fill) glVertex2f(cx,cy); 
    for(int i=0;i<=seg;i++){ 
        float a=2*PI*i/seg; 
        glVertex2f(cx+cosf(a)*r, cy+sinf(a)*r); 
    } 
    glEnd(); 
} 
void drawEllipse(float cx,float cy,float rx,float ry,int seg=48,bool fill=true){ 
    glBegin(fill?GL_TRIANGLE_FAN:GL_LINE_LOOP); 
    if(fill) glVertex2f(cx,cy); 
    for(int i=0;i<=seg;i++){ 
        float a=2*PI*i/seg; 
        glVertex2f(cx+cosf(a)*rx, cy+sinf(a)*ry); 
    } 
    glEnd(); 
} 
void drawTriangle(float x1,float y1,float x2,float y2,float x3,float y3){ 
    glBegin(GL_TRIANGLES); 
    glVertex2f(x1,y1); glVertex2f(x2,y2); glVertex2f(x3,y3); 
    glEnd(); 
} 
void drawArc(float cx,float cy,float r,float a0,float a1,float lw=1.5f,int seg=32){ 
    glLineWidth(lw); 
    glBegin(GL_LINE_STRIP); 
    for(int i=0;i<=seg;i++){ 
        float a=a0+(a1-a0)*i/seg; 
        glVertex2f(cx+cosf(a)*r, cy+sinf(a)*r); 
    } 
    glEnd(); 
    glLineWidth(1); 
} 

// ── Crisp bitmap text ───────────────────────────────────────────────────────── 
void* pickFont(float scale){ 
    if(scale<0.60f) return GLUT_BITMAP_HELVETICA_10; 
    if(scale<0.95f) return GLUT_BITMAP_HELVETICA_12; 
    if(scale<1.25f) return GLUT_BITMAP_HELVETICA_18; 
    return GLUT_BITMAP_TIMES_ROMAN_24; 
} 
void drawText(float x,float y,const char* s,float scale=1.0f){ 
    void* f=pickFont(scale); 
    glRasterPos2f(x,y); 
    for(const char* c=s;*c;c++) glutBitmapCharacter(f,*c); 
} 
void drawTextBold(float x,float y,const char* s,float scale=1.0f){ 
    drawText(x,    y,s,scale); 
    drawText(x+1.0f,y,s,scale); 
} 
int textWidth(const char* s, float scale=1.0f){ 
    void* f=pickFont(scale); 
    int w=0; 
    for(const char* c=s;*c;c++) w+=glutBitmapWidth(f,*c); 
    return w; 
} 

// ───────────────────────────────────────────────────────────────────────────── 
//  Particle system 
// ───────────────────────────────────────────────────────────────────────────── 
struct Particle{ 
    float x,y,vx,vy,life,maxLife,r,g,b,a,size; 
    bool isStar;
}; 
std::vector<Particle> particles; 

void spawnParticles(float x,float y,float r,float g,float b,int n=12, 
                    float speed=80,bool stars=false){ 
    for(int i=0;i<n;i++){ 
        Particle p; 
        p.x=x; p.y=y; 
        float a=2*PI*(float)rand()/RAND_MAX; 
        float s=speed*(0.5f+0.8f*(float)rand()/RAND_MAX); 
        p.vx=cosf(a)*s; p.vy=sinf(a)*s; 
        p.life=p.maxLife=0.8f+0.6f*(float)rand()/RAND_MAX; 
        p.r=r; p.g=g; p.b=b; p.a=1; 
        p.size=3+4*(float)rand()/RAND_MAX; 
        p.isStar=stars; 
        particles.push_back(p); 
    } 
} 
void spawnHearts(float x,float y,int n=6){ 
    for(int i=0;i<n;i++){ 
        Particle p; 
        p.x=x+(rand()%40-20); p.y=y; 
        p.vx=(rand()%30-15); p.vy=40+rand()%50; 
        p.life=p.maxLife=1.5f; 
        p.r=0.95f; p.g=0.2f; p.b=0.4f; p.a=1; 
        p.size=5+3*(float)rand()/RAND_MAX; 
        p.isStar=true; 
        particles.push_back(p); 
    } 
} 
void spawnSmoke(float x,float y){ 
    for(int i=0;i<8;i++){ 
        Particle p; 
        p.x=x+(rand()%20-10); p.y=y; 
        p.vx=(rand()%20-10); p.vy=15+rand()%20; 
        p.life=p.maxLife=1.2f; 
        p.r=p.g=p.b=0.6f; p.a=0.5f; 
        p.size=8+rand()%8; 
        p.isStar=false; 
        particles.push_back(p); 
    } 
} 

// ───────────────────────────────────────────────────────────────────────────── 
//  Trick definitions 
// ───────────────────────────────────────────────────────────────────────────── 
enum TrickType { TRICK_NONE=0, TRICK_SIT, TRICK_WAVE, TRICK_JUMP, TRICK_SPIN, 
                 TRICK_HIGHFIVE, TRICK_ROLL, TRICK_BEG, TRICK_FETCH };
const char* trickNames[]={ "None","Sit","Wave","Jump","Spin","High-Five","Roll Over","Beg","Fetch" };
const int TRICK_COUNT = 9;

// ───────────────────────────────────────────────────────────────────────────── 
//  Cat definitions 
// ───────────────────────────────────────────────────────────────────────────── 
enum CatType { TABBY=0, PERSIAN, SIAMESE, BLACK_CAT, RAGDOLL, CALICO, 
               TIGER_CAT, SNOWBALL_CAT, SPHINX_CAT, GINGER_CAT };
enum CatMood { MOOD_HAPPY, MOOD_CONTENT, MOOD_SAD, MOOD_ANGRY, MOOD_SICK, 
               MOOD_SLEEPING, MOOD_PLAYING, MOOD_EATING, MOOD_GROOMING }; 

struct Cat { 
    CatType type; 
    const char* name; 
    const char* breed; 

    // Core stats [0..1] 
    float hunger;
    float dirty;
    float happy;
    float health;
    float energy;
    float social;
    float xp;
    int   level; 

    // Personality traits [0..1] 
    float curiosity, playfulness, affection, independence; 

    // Current mood 
    CatMood mood; 
    float   moodTimer; 

    // Animation state 
    float tailAngle, tailDir, tailWobble; 
    float blinkTimer; 
    bool  blinking; 
    float pawAnim; 
    float breathe;
    float walkX;
    float walkDir; 
    float walkTimer; 
    float stretchTimer; 
    bool  stretching; 

    // Activity flags 
    bool eating, grooming, playing, sleeping, sick, teaching; 
    float actTimer; 

    // Trick system
    TrickType knownTricks[8];
    int       trickCount;
    TrickType currentTrick;  // trick being performed right now
    float     trickTimer;    // how long to show trick
    bool      performingTrick;

    // World position (in world coords) 
    float wx, wy; 
    float targetX, targetY; 
    bool  moving; 
    float moveSpeed; 

    // Visuals 
    float br,bg,bb;
    float sr,sg,sb;
    float er,eg,eb;
    bool  hasSpots;
    float spotSeeds[6]; 

    // Stats history (for chart) 
    std::deque<float> happyHistory; 

    // Achievement flags 
    bool fed10, played10, healed5, levelMax; 

    // Progression / autonomous behavior
    int unlockLevel;
    int careRequirement;
    int careScore;
    int friendship[MAX_CATS];
    int aiAction;
    float aiTimer;
    int interactionTarget;
};

Cat cats[MAX_CATS]; 

void initCats(){ 
    // Tabby – Whiskers
    cats[0].type=TABBY; cats[0].name="Whiskers"; cats[0].breed="Tabby";
    cats[0].hunger=0.3f; cats[0].dirty=0.2f; cats[0].happy=0.8f; cats[0].health=0.9f;
    cats[0].energy=0.9f; cats[0].social=0.6f; cats[0].xp=0; cats[0].level=1;
    cats[0].curiosity=0.8f; cats[0].playfulness=0.9f; cats[0].affection=0.5f; cats[0].independence=0.3f;
    cats[0].mood=MOOD_HAPPY; cats[0].moodTimer=3;
    cats[0].tailAngle=0; cats[0].tailDir=1; cats[0].tailWobble=0;
    cats[0].blinkTimer=0; cats[0].blinking=false; cats[0].pawAnim=0; cats[0].breathe=0;
    cats[0].walkX=0; cats[0].walkDir=1; cats[0].walkTimer=0; cats[0].stretchTimer=0; cats[0].stretching=false;
    cats[0].eating=false; cats[0].grooming=false; cats[0].playing=false; cats[0].sleeping=false;
    cats[0].sick=false; cats[0].teaching=false; cats[0].actTimer=0;
    cats[0].trickCount=0; cats[0].currentTrick=TRICK_NONE; cats[0].trickTimer=0; cats[0].performingTrick=false;
    for(int t=0;t<8;t++) cats[0].knownTricks[t]=TRICK_NONE;
    cats[0].wx=200; cats[0].wy=300; cats[0].targetX=200; cats[0].targetY=300; cats[0].moving=false; cats[0].moveSpeed=60;
    cats[0].br=0.78f; cats[0].bg=0.55f; cats[0].bb=0.30f;
    cats[0].sr=0.42f; cats[0].sg=0.28f; cats[0].sb=0.10f;
    cats[0].er=0.20f; cats[0].eg=0.70f; cats[0].eb=0.20f;
    cats[0].hasSpots=false; for(int s=0;s<6;s++) cats[0].spotSeeds[s]=0;
    cats[0].fed10=false; cats[0].played10=false; cats[0].healed5=false; cats[0].levelMax=false;

    // Persian – Fluffy
    cats[1].type=PERSIAN; cats[1].name="Fluffy"; cats[1].breed="Persian";
    cats[1].hunger=0.5f; cats[1].dirty=0.35f; cats[1].happy=0.65f; cats[1].health=0.85f;
    cats[1].energy=0.7f; cats[1].social=0.4f; cats[1].xp=0; cats[1].level=1;
    cats[1].curiosity=0.4f; cats[1].playfulness=0.6f; cats[1].affection=0.9f; cats[1].independence=0.5f;
    cats[1].mood=MOOD_CONTENT; cats[1].moodTimer=2;
    cats[1].tailAngle=0; cats[1].tailDir=1; cats[1].tailWobble=0;
    cats[1].blinkTimer=0; cats[1].blinking=false; cats[1].pawAnim=0; cats[1].breathe=0;
    cats[1].walkX=0; cats[1].walkDir=1; cats[1].walkTimer=0; cats[1].stretchTimer=0; cats[1].stretching=false;
    cats[1].eating=false; cats[1].grooming=false; cats[1].playing=false; cats[1].sleeping=false;
    cats[1].sick=false; cats[1].teaching=false; cats[1].actTimer=0;
    cats[1].trickCount=0; cats[1].currentTrick=TRICK_NONE; cats[1].trickTimer=0; cats[1].performingTrick=false;
    for(int t=0;t<8;t++) cats[1].knownTricks[t]=TRICK_NONE;
    cats[1].wx=460; cats[1].wy=300; cats[1].targetX=460; cats[1].targetY=300; cats[1].moving=false; cats[1].moveSpeed=40;
    cats[1].br=0.95f; cats[1].bg=0.88f; cats[1].bb=0.82f;
    cats[1].sr=0.80f; cats[1].sg=0.68f; cats[1].sb=0.60f;
    cats[1].er=0.10f; cats[1].eg=0.30f; cats[1].eb=0.90f;
    cats[1].hasSpots=false; for(int s=0;s<6;s++) cats[1].spotSeeds[s]=0;
    cats[1].fed10=false; cats[1].played10=false; cats[1].healed5=false; cats[1].levelMax=false;

    // Siamese – Luna
    cats[2].type=SIAMESE; cats[2].name="Luna"; cats[2].breed="Siamese";
    cats[2].hunger=0.2f; cats[2].dirty=0.1f; cats[2].happy=0.9f; cats[2].health=1.0f;
    cats[2].energy=1.0f; cats[2].social=0.8f; cats[2].xp=0; cats[2].level=1;
    cats[2].curiosity=0.9f; cats[2].playfulness=0.95f; cats[2].affection=0.7f; cats[2].independence=0.2f;
    cats[2].mood=MOOD_PLAYING; cats[2].moodTimer=1;
    cats[2].tailAngle=0; cats[2].tailDir=1; cats[2].tailWobble=0;
    cats[2].blinkTimer=0; cats[2].blinking=false; cats[2].pawAnim=0; cats[2].breathe=0;
    cats[2].walkX=0; cats[2].walkDir=1; cats[2].walkTimer=0; cats[2].stretchTimer=0; cats[2].stretching=false;
    cats[2].eating=false; cats[2].grooming=false; cats[2].playing=false; cats[2].sleeping=false;
    cats[2].sick=false; cats[2].teaching=false; cats[2].actTimer=0;
    cats[2].trickCount=0; cats[2].currentTrick=TRICK_NONE; cats[2].trickTimer=0; cats[2].performingTrick=false;
    for(int t=0;t<8;t++) cats[2].knownTricks[t]=TRICK_NONE;
    cats[2].wx=720; cats[2].wy=300; cats[2].targetX=720; cats[2].targetY=300; cats[2].moving=false; cats[2].moveSpeed=70;
    cats[2].br=0.90f; cats[2].bg=0.85f; cats[2].bb=0.78f;
    cats[2].sr=0.35f; cats[2].sg=0.22f; cats[2].sb=0.18f;
    cats[2].er=0.05f; cats[2].eg=0.65f; cats[2].eb=0.75f;
    cats[2].hasSpots=false; for(int s=0;s<6;s++) cats[2].spotSeeds[s]=0;
    cats[2].fed10=false; cats[2].played10=false; cats[2].healed5=false; cats[2].levelMax=false;

    // Black – Shadow
    cats[3].type=BLACK_CAT; cats[3].name="Shadow"; cats[3].breed="Black";
    cats[3].hunger=0.6f; cats[3].dirty=0.5f; cats[3].happy=0.45f; cats[3].health=0.65f;
    cats[3].energy=0.5f; cats[3].social=0.3f; cats[3].xp=0; cats[3].level=1;
    cats[3].curiosity=0.6f; cats[3].playfulness=0.4f; cats[3].affection=0.3f; cats[3].independence=0.8f;
    cats[3].mood=MOOD_CONTENT; cats[3].moodTimer=4;
    cats[3].tailAngle=0; cats[3].tailDir=1; cats[3].tailWobble=0;
    cats[3].blinkTimer=0; cats[3].blinking=false; cats[3].pawAnim=0; cats[3].breathe=0;
    cats[3].walkX=0; cats[3].walkDir=1; cats[3].walkTimer=0; cats[3].stretchTimer=0; cats[3].stretching=false;
    cats[3].eating=false; cats[3].grooming=false; cats[3].playing=false; cats[3].sleeping=false;
    cats[3].sick=false; cats[3].teaching=false; cats[3].actTimer=0;
    cats[3].trickCount=0; cats[3].currentTrick=TRICK_NONE; cats[3].trickTimer=0; cats[3].performingTrick=false;
    for(int t=0;t<8;t++) cats[3].knownTricks[t]=TRICK_NONE;
    cats[3].wx=980; cats[3].wy=300; cats[3].targetX=980; cats[3].targetY=300; cats[3].moving=false; cats[3].moveSpeed=50;
    cats[3].br=0.14f; cats[3].bg=0.11f; cats[3].bb=0.13f;
    cats[3].sr=0.08f; cats[3].sg=0.06f; cats[3].sb=0.07f;
    cats[3].er=0.90f; cats[3].eg=0.85f; cats[3].eb=0.05f;
    cats[3].hasSpots=false; for(int s=0;s<6;s++) cats[3].spotSeeds[s]=0;
    cats[3].fed10=false; cats[3].played10=false; cats[3].healed5=false; cats[3].levelMax=false;

    // Ragdoll – Mochi
    cats[4].type=RAGDOLL; cats[4].name="Mochi"; cats[4].breed="Ragdoll";
    cats[4].hunger=0.4f; cats[4].dirty=0.3f; cats[4].happy=0.75f; cats[4].health=0.88f;
    cats[4].energy=0.8f; cats[4].social=0.7f; cats[4].xp=0; cats[4].level=1;
    cats[4].curiosity=0.5f; cats[4].playfulness=0.7f; cats[4].affection=0.95f; cats[4].independence=0.4f;
    cats[4].mood=MOOD_HAPPY; cats[4].moodTimer=2;
    cats[4].tailAngle=0; cats[4].tailDir=1; cats[4].tailWobble=0;
    cats[4].blinkTimer=0; cats[4].blinking=false; cats[4].pawAnim=0; cats[4].breathe=0;
    cats[4].walkX=0; cats[4].walkDir=1; cats[4].walkTimer=0; cats[4].stretchTimer=0; cats[4].stretching=false;
    cats[4].eating=false; cats[4].grooming=false; cats[4].playing=false; cats[4].sleeping=false;
    cats[4].sick=false; cats[4].teaching=false; cats[4].actTimer=0;
    cats[4].trickCount=0; cats[4].currentTrick=TRICK_NONE; cats[4].trickTimer=0; cats[4].performingTrick=false;
    for(int t=0;t<8;t++) cats[4].knownTricks[t]=TRICK_NONE;
    cats[4].wx=1240; cats[4].wy=300; cats[4].targetX=1240; cats[4].targetY=300; cats[4].moving=false; cats[4].moveSpeed=45;
    cats[4].br=0.92f; cats[4].bg=0.86f; cats[4].bb=0.82f;
    cats[4].sr=0.50f; cats[4].sg=0.35f; cats[4].sb=0.55f;
    cats[4].er=0.55f; cats[4].eg=0.40f; cats[4].eb=0.85f;
    cats[4].hasSpots=false; for(int s=0;s<6;s++) cats[4].spotSeeds[s]=0;
    cats[4].fed10=false; cats[4].played10=false; cats[4].healed5=false; cats[4].levelMax=false;

    // Calico – Patches
    cats[5].type=CALICO; cats[5].name="Patches"; cats[5].breed="Calico";
    cats[5].hunger=0.35f; cats[5].dirty=0.25f; cats[5].happy=0.85f; cats[5].health=0.92f;
    cats[5].energy=0.85f; cats[5].social=0.65f; cats[5].xp=0; cats[5].level=1;
    cats[5].curiosity=0.75f; cats[5].playfulness=0.8f; cats[5].affection=0.8f; cats[5].independence=0.35f;
    cats[5].mood=MOOD_HAPPY; cats[5].moodTimer=3;
    cats[5].tailAngle=0; cats[5].tailDir=1; cats[5].tailWobble=0;
    cats[5].blinkTimer=0; cats[5].blinking=false; cats[5].pawAnim=0; cats[5].breathe=0;
    cats[5].walkX=0; cats[5].walkDir=1; cats[5].walkTimer=0; cats[5].stretchTimer=0; cats[5].stretching=false;
    cats[5].eating=false; cats[5].grooming=false; cats[5].playing=false; cats[5].sleeping=false;
    cats[5].sick=false; cats[5].teaching=false; cats[5].actTimer=0;
    cats[5].trickCount=0; cats[5].currentTrick=TRICK_NONE; cats[5].trickTimer=0; cats[5].performingTrick=false;
    for(int t=0;t<8;t++) cats[5].knownTricks[t]=TRICK_NONE;
    cats[5].wx=1500; cats[5].wy=300; cats[5].targetX=1500; cats[5].targetY=300; cats[5].moving=false; cats[5].moveSpeed=55;
    cats[5].br=0.97f; cats[5].bg=0.93f; cats[5].bb=0.88f;
    cats[5].sr=0.88f; cats[5].sg=0.42f; cats[5].sb=0.15f;
    cats[5].er=0.15f; cats[5].eg=0.55f; cats[5].eb=0.30f;
    cats[5].hasSpots=true;
    cats[5].spotSeeds[0]=0.3f; cats[5].spotSeeds[1]=0.8f; cats[5].spotSeeds[2]=0.5f;
    cats[5].spotSeeds[3]=0.2f; cats[5].spotSeeds[4]=0.7f; cats[5].spotSeeds[5]=0.4f;
    cats[5].fed10=false; cats[5].played10=false; cats[5].healed5=false; cats[5].levelMax=false;

    // Tiger Cat – Tiger (new)
    cats[6].type=TIGER_CAT; cats[6].name="Tiger"; cats[6].breed="Bengal";
    cats[6].hunger=0.5f; cats[6].dirty=0.4f; cats[6].happy=0.6f; cats[6].health=0.8f;
    cats[6].energy=0.9f; cats[6].social=0.5f; cats[6].xp=0; cats[6].level=1;
    cats[6].curiosity=0.9f; cats[6].playfulness=0.95f; cats[6].affection=0.4f; cats[6].independence=0.7f;
    cats[6].mood=MOOD_CONTENT; cats[6].moodTimer=3;
    cats[6].tailAngle=0; cats[6].tailDir=1; cats[6].tailWobble=0;
    cats[6].blinkTimer=0; cats[6].blinking=false; cats[6].pawAnim=0; cats[6].breathe=0;
    cats[6].walkX=0; cats[6].walkDir=1; cats[6].walkTimer=0; cats[6].stretchTimer=0; cats[6].stretching=false;
    cats[6].eating=false; cats[6].grooming=false; cats[6].playing=false; cats[6].sleeping=false;
    cats[6].sick=false; cats[6].teaching=false; cats[6].actTimer=0;
    cats[6].trickCount=0; cats[6].currentTrick=TRICK_NONE; cats[6].trickTimer=0; cats[6].performingTrick=false;
    for(int t=0;t<8;t++) cats[6].knownTricks[t]=TRICK_NONE;
    cats[6].wx=1760; cats[6].wy=300; cats[6].targetX=1760; cats[6].targetY=300; cats[6].moving=false; cats[6].moveSpeed=75;
    cats[6].br=0.82f; cats[6].bg=0.52f; cats[6].bb=0.18f;
    cats[6].sr=0.22f; cats[6].sg=0.12f; cats[6].sb=0.05f;
    cats[6].er=0.90f; cats[6].eg=0.60f; cats[6].eb=0.05f;
    cats[6].hasSpots=false; for(int s=0;s<6;s++) cats[6].spotSeeds[s]=0;
    cats[6].fed10=false; cats[6].played10=false; cats[6].healed5=false; cats[6].levelMax=false;

    // Snowball – White cat
    cats[7].type=SNOWBALL_CAT; cats[7].name="Snowball"; cats[7].breed="White";
    cats[7].hunger=0.3f; cats[7].dirty=0.2f; cats[7].happy=0.88f; cats[7].health=0.95f;
    cats[7].energy=0.85f; cats[7].social=0.75f; cats[7].xp=0; cats[7].level=1;
    cats[7].curiosity=0.6f; cats[7].playfulness=0.7f; cats[7].affection=0.85f; cats[7].independence=0.3f;
    cats[7].mood=MOOD_HAPPY; cats[7].moodTimer=2;
    cats[7].tailAngle=0; cats[7].tailDir=1; cats[7].tailWobble=0;
    cats[7].blinkTimer=0; cats[7].blinking=false; cats[7].pawAnim=0; cats[7].breathe=0;
    cats[7].walkX=0; cats[7].walkDir=1; cats[7].walkTimer=0; cats[7].stretchTimer=0; cats[7].stretching=false;
    cats[7].eating=false; cats[7].grooming=false; cats[7].playing=false; cats[7].sleeping=false;
    cats[7].sick=false; cats[7].teaching=false; cats[7].actTimer=0;
    cats[7].trickCount=0; cats[7].currentTrick=TRICK_NONE; cats[7].trickTimer=0; cats[7].performingTrick=false;
    for(int t=0;t<8;t++) cats[7].knownTricks[t]=TRICK_NONE;
    cats[7].wx=2020; cats[7].wy=300; cats[7].targetX=2020; cats[7].targetY=300; cats[7].moving=false; cats[7].moveSpeed=50;
    cats[7].br=0.97f; cats[7].bg=0.97f; cats[7].bb=0.99f;
    cats[7].sr=0.80f; cats[7].sg=0.80f; cats[7].sb=0.85f;
    cats[7].er=0.05f; cats[7].eg=0.70f; cats[7].eb=0.90f;
    cats[7].hasSpots=false; for(int s=0;s<6;s++) cats[7].spotSeeds[s]=0;
    cats[7].fed10=false; cats[7].played10=false; cats[7].healed5=false; cats[7].levelMax=false;

    // Sphinx – Cleo
    cats[8].type=SPHINX_CAT; cats[8].name="Cleo"; cats[8].breed="Sphinx";
    cats[8].hunger=0.55f; cats[8].dirty=0.1f; cats[8].happy=0.7f; cats[8].health=0.75f;
    cats[8].energy=0.65f; cats[8].social=0.55f; cats[8].xp=0; cats[8].level=1;
    cats[8].curiosity=0.7f; cats[8].playfulness=0.5f; cats[8].affection=0.6f; cats[8].independence=0.6f;
    cats[8].mood=MOOD_CONTENT; cats[8].moodTimer=3;
    cats[8].tailAngle=0; cats[8].tailDir=1; cats[8].tailWobble=0;
    cats[8].blinkTimer=0; cats[8].blinking=false; cats[8].pawAnim=0; cats[8].breathe=0;
    cats[8].walkX=0; cats[8].walkDir=1; cats[8].walkTimer=0; cats[8].stretchTimer=0; cats[8].stretching=false;
    cats[8].eating=false; cats[8].grooming=false; cats[8].playing=false; cats[8].sleeping=false;
    cats[8].sick=false; cats[8].teaching=false; cats[8].actTimer=0;
    cats[8].trickCount=0; cats[8].currentTrick=TRICK_NONE; cats[8].trickTimer=0; cats[8].performingTrick=false;
    for(int t=0;t<8;t++) cats[8].knownTricks[t]=TRICK_NONE;
    cats[8].wx=2280; cats[8].wy=300; cats[8].targetX=2280; cats[8].targetY=300; cats[8].moving=false; cats[8].moveSpeed=45;
    cats[8].br=0.76f; cats[8].bg=0.60f; cats[8].bb=0.50f;
    cats[8].sr=0.55f; cats[8].sg=0.40f; cats[8].sb=0.32f;
    cats[8].er=0.92f; cats[8].eg=0.70f; cats[8].eb=0.05f;
    cats[8].hasSpots=false; for(int s=0;s<6;s++) cats[8].spotSeeds[s]=0;
    cats[8].fed10=false; cats[8].played10=false; cats[8].healed5=false; cats[8].levelMax=false;

    // Ginger – Ginger
    cats[9].type=GINGER_CAT; cats[9].name="Ginger"; cats[9].breed="Ginger";
    cats[9].hunger=0.4f; cats[9].dirty=0.3f; cats[9].happy=0.78f; cats[9].health=0.88f;
    cats[9].energy=0.80f; cats[9].social=0.70f; cats[9].xp=0; cats[9].level=1;
    cats[9].curiosity=0.7f; cats[9].playfulness=0.75f; cats[9].affection=0.75f; cats[9].independence=0.4f;
    cats[9].mood=MOOD_HAPPY; cats[9].moodTimer=2;
    cats[9].tailAngle=0; cats[9].tailDir=1; cats[9].tailWobble=0;
    cats[9].blinkTimer=0; cats[9].blinking=false; cats[9].pawAnim=0; cats[9].breathe=0;
    cats[9].walkX=0; cats[9].walkDir=1; cats[9].walkTimer=0; cats[9].stretchTimer=0; cats[9].stretching=false;
    cats[9].eating=false; cats[9].grooming=false; cats[9].playing=false; cats[9].sleeping=false;
    cats[9].sick=false; cats[9].teaching=false; cats[9].actTimer=0;
    cats[9].trickCount=0; cats[9].currentTrick=TRICK_NONE; cats[9].trickTimer=0; cats[9].performingTrick=false;
    for(int t=0;t<8;t++) cats[9].knownTricks[t]=TRICK_NONE;
    cats[9].wx=2540; cats[9].wy=300; cats[9].targetX=2540; cats[9].targetY=300; cats[9].moving=false; cats[9].moveSpeed=60;
    cats[9].br=0.92f; cats[9].bg=0.52f; cats[9].bb=0.12f;
    cats[9].sr=0.75f; cats[9].sg=0.38f; cats[9].sb=0.05f;
    cats[9].er=0.88f; cats[9].eg=0.65f; cats[9].eb=0.08f;
    cats[9].hasSpots=false; for(int s=0;s<6;s++) cats[9].spotSeeds[s]=0;
    cats[9].fed10=false; cats[9].played10=false; cats[9].healed5=false; cats[9].levelMax=false;

    const int unlockLevels[MAX_CATS]={1,1,1,1,2,3,4,5,6,7};
    const int careNeeds[MAX_CATS] ={0,0,0,0,8,14,22,32,45,60};
    for(int i=0;i<MAX_CATS;i++){
        cats[i].happyHistory.clear();
        cats[i].unlockLevel=unlockLevels[i]; cats[i].careRequirement=careNeeds[i]; cats[i].careScore=0;
        cats[i].aiAction=0; cats[i].aiTimer=2.0f+(rand()%400)/100.0f; cats[i].interactionTarget=-1;
        for(int j=0;j<MAX_CATS;j++) cats[i].friendship[j]=(i==j)?100:10;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Progression-based adoption
// ─────────────────────────────────────────────────────────────────────────────
int playerLevel=1;
float playerXP=0.0f;
int totalCareActions=0;
int shopWindowCat=4;
bool catAdopted[MAX_CATS]={true,true,true,true,false,false,false,false,false,false};

enum WeatherType { WEATHER_SUNNY, WEATHER_CLOUDY, WEATHER_RAIN, WEATHER_SNOW, WEATHER_FOG, WEATHER_COUNT };
const char* weatherNames[]={"Sunny","Cloudy","Rain","Snow","Fog"};
WeatherType currentWeather=WEATHER_SUNNY;
float weatherTimer=28.0f;
float weatherIntensity=0.0f;

enum AIAction { AI_IDLE, AI_EXPLORE, AI_TOY, AI_BUTTERFLY, AI_SLEEP_TOGETHER, AI_GROOM_FRIEND, AI_FURNITURE };
const char* aiActionNames[]={"Relaxing","Exploring","Following a toy","Chasing a butterfly","Sleeping together","Grooming a friend","Exploring furniture"};

struct Quest{const char* title; const char* desc; int goal; int progress; bool completed;};
Quest quests[3]={{"Caring Start","Perform 5 care actions",5,0,false},{"Social Circle","Raise friendship 3 times",3,0,false},{"Play Time","Play with 3 cats",3,0,false}};
std::deque<std::string> diary;
bool showDiary=false;
bool musicOn=true, soundOn=true;
float notificationSlide=0.0f;
float targetCamX=0,targetCamY=0,targetCamZoom=1.0f;
bool smoothCamera=true;


// ───────────────────────────────────────────────────────────────────────────── 
//  Rooms / views 
// ───────────────────────────────────────────────────────────────────────────── 
enum RoomView { ROOM_INSIDE, ROOM_OUTSIDE, ROOM_VET, ROOM_GROOM, ROOM_COUNT }; 
RoomView currentRoom = ROOM_INSIDE; 

// ───────────────────────────────────────────────────────────────────────────── 
//  Camera 
// ───────────────────────────────────────────────────────────────────────────── 
float camX = 0, camY = 0;
float camZoom = 1.0f;
bool  dragging = false; 
int   dragStartX, dragStartY; 
float dragCamX, dragCamY; 

// ───────────────────────────────────────────────────────────────────────────── 
//  Global state 
// ───────────────────────────────────────────────────────────────────────────── 
int   selectedCat = 0; 
float globalTime  = 0; 
float dayTime     = 0.5f;
float daySpeed    = 0.004f; 
bool  nightMode   = false; 
bool  showAchievements = false; 
bool  showTrickPanel = false;

// Message system 
struct Message { char text[256]; float timer; float r,g,b; }; 
std::deque<Message> msgQueue; 

void showMsg(const char* m, float r=1,float g=0.9f,float b=0.5f, float t=3.0f){ 
    Message msg; strncpy(msg.text,m,255); msg.timer=t; 
    msg.r=r; msg.g=g; msg.b=b; 
    msgQueue.push_front(msg); 
    if(msgQueue.size()>4) msgQueue.pop_back(); 
} 

// Achievements 
struct Achievement { const char* name; const char* desc; bool unlocked; }; 
Achievement achievements[]={
    {"First Feed","Feed a cat for the first time",false},
    {"Purr-fectionist","Groom 5 cats",false},
    {"Doctor Meow","Heal 3 sick cats",false},
    {"Best Friend","Reach maximum happiness",false},
    {"Rising Caretaker","Reach player level 5",false},
    {"Cat Whisperer","Level up a cat to 5",false},
    {"Night Shift","Care for cats at night",false},
    {"Playful!","Play with all adopted cats",false},
    {"Forever Home","Adopt all 10 cats",false},
    {"Zen Master","Keep all stats green for 30 seconds",false},
    {"Trick Master","Teach a cat 5 tricks",false},
    {"Friendship Circle","Reach friendship level 80",false}
};
const int ACH_COUNT=12;
float zenTimer = 0; 
int   groomCount=0, healCount=0; 
bool  playedAll[MAX_CATS]={false}; 


void addDiary(const std::string& text){
    char stamp[32]; int hour=(int)(dayTime*24.0f)%24; snprintf(stamp,32,"%02d:00",hour);
    diary.push_front(std::string(stamp)+"  "+text); if(diary.size()>18) diary.pop_back();
}
void gainProgress(float xp,const char* reason){
    playerXP+=xp;
    while(playerXP>=100.0f){ playerXP-=100.0f; playerLevel++; char b[96]; snprintf(b,96,"Caretaker level increased to %d!",playerLevel); showMsg(b,0.4f,0.9f,1.0f,4); addDiary(b); }
    if(reason) addDiary(reason);
}
bool canAdopt(int i){ return playerLevel>=cats[i].unlockLevel && totalCareActions>=cats[i].careRequirement; }
void tryUnlockCats(){
    for(int i=0;i<MAX_CATS;i++) if(!catAdopted[i]&&canAdopt(i)){ char b[96]; snprintf(b,96,"%s is ready for adoption! Visit outside and press B.",cats[i].name); showMsg(b,0.5f,1.0f,0.6f,5); }
}
void recordCare(const char* text,int questIndex=-1){
    totalCareActions++; gainProgress(8.0f,text);
    quests[0].progress=std::min(quests[0].goal,totalCareActions);
    if(questIndex>=0&&questIndex<3) quests[questIndex].progress=std::min(quests[questIndex].goal,quests[questIndex].progress+1);
    for(int q=0;q<3;q++) if(!quests[q].completed&&quests[q].progress>=quests[q].goal){ quests[q].completed=true; char b[96]; snprintf(b,96,"Daily quest complete: %s",quests[q].title); showMsg(b,1,0.85f,0.25f,5); gainProgress(25,b); }
    tryUnlockCats();
}
void changeWeather(){
    WeatherType old=currentWeather;
    do currentWeather=(WeatherType)(rand()%WEATHER_COUNT); while(currentWeather==old);
    weatherTimer=24.0f+(rand()%20); weatherIntensity=0;
    char b[64]; snprintf(b,64,"Weather changed: %s",weatherNames[currentWeather]); showMsg(b,0.6f,0.85f,1.0f,4); addDiary(b);
}
void drawWeatherOverlay(){
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    if(currentWeather==WEATHER_RAIN){ setColor4(0.45f,0.65f,0.9f,0.55f); for(int i=0;i<130;i++){ float x=fmodf(i*97.0f+globalTime*230.0f,WIN_W); float y=fmodf(i*53.0f-globalTime*420.0f,WIN_H); glBegin(GL_LINES); glVertex2f(x,y); glVertex2f(x-5,y-14); glEnd(); }}
    else if(currentWeather==WEATHER_SNOW){ setColor4(1,1,1,0.82f); for(int i=0;i<90;i++){ float x=fmodf(i*83.0f+20*sinf(globalTime+i),WIN_W); float y=fmodf(i*67.0f-globalTime*55.0f,WIN_H); drawCircle(x,y,2.5f+(i%3),8); }}
    else if(currentWeather==WEATHER_FOG){ for(int i=0;i<8;i++){ setColor4(0.85f,0.88f,0.92f,0.08f); drawEllipse(fmodf(i*220.0f+globalTime*18,WIN_W+300)-150,120+i*80,260,55); }}
    else if(currentWeather==WEATHER_CLOUDY){ setColor4(0.35f,0.40f,0.48f,0.12f); drawRect(0,0,WIN_W,WIN_H); }
    else { setColor4(1.0f,0.9f,0.45f,0.035f); drawRect(0,0,WIN_W,WIN_H); }
    glDisable(GL_BLEND);
}
void drawDiaryPanel(){
    glEnable(GL_BLEND); setColor4(0,0,0,0.6f); drawRect(0,0,WIN_W,WIN_H); glDisable(GL_BLEND);
    float x=170,y=90,w=860,h=570; drawPanel(x,y,w,h,0.96f); setColor(0.85f,0.92f,1); drawTextBold(x+28,y+h-38,"CAT CARE DIARY & HISTORY",1.2f);
    setColor(0.6f,0.7f,0.8f); drawText(x+28,y+h-62,"Press H to close",0.72f);
    int row=0; for(auto &e:diary){ if(row>=16) break; float ry=y+h-100-row*30; setColor(row%2?0.10f:0.08f,row%2?0.14f:0.12f,row%2?0.19f:0.17f); drawRoundedRect(x+22,ry-14,w-44,24,7,true); setColor(0.82f,0.88f,0.94f); drawText(x+36,ry,e.c_str(),0.72f); row++; }
    if(diary.empty()){ setColor(0.65f,0.7f,0.75f); drawText(x+300,y+280,"No diary entries yet.",0.9f); }
}

// ───────────────────────────────────────────────────────────────────────────── 
//  Day/Night sky colour 
// ───────────────────────────────────────────────────────────────────────────── 
void getSkyColor(float t, float& r,float& g,float& b){ 
    if(t<0.25f){
        float u=t/0.25f; 
        r=lerp(0.03f,0.95f,u); g=lerp(0.03f,0.60f,u); b=lerp(0.12f,0.40f,u); 
    } else if(t<0.5f){
        float u=(t-0.25f)/0.25f; 
        r=lerp(0.95f,0.45f,u); g=lerp(0.60f,0.72f,u); b=lerp(0.40f,0.98f,u); 
    } else if(t<0.75f){
        float u=(t-0.5f)/0.25f; 
        r=lerp(0.45f,0.98f,u); g=lerp(0.72f,0.55f,u); b=lerp(0.98f,0.35f,u); 
    } else {
        float u=(t-0.75f)/0.25f; 
        r=lerp(0.98f,0.03f,u); g=lerp(0.55f,0.03f,u); b=lerp(0.35f,0.12f,u); 
    } 
} 

// ───────────────────────────────────────────────────────────────────────────── 
//  Draw Cat (full featured) 
// ───────────────────────────────────────────────────────────────────────────── 
void drawMoodIcon(float cx, float topY, CatMood mood){ 
    float ix=cx, iy=topY+6; 
    float alpha=0.9f; 
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); 
    switch(mood){ 
    case MOOD_HAPPY: 
        setColor4(0.95f,0.9f,0.1f,alpha); 
        drawCircle(ix,iy,9); 
        setColor4(0.1f,0.1f,0.1f,alpha); 
        drawCircle(ix-3,iy+2,1.5f); 
        drawCircle(ix+3,iy+2,1.5f); 
        drawArc(ix,iy-1,4,-PI*0.8f,PI*1.8f,1.5f); 
        break; 
    case MOOD_SAD: 
        setColor4(0.4f,0.6f,0.95f,alpha); 
        drawCircle(ix,iy,9); 
        setColor4(0.1f,0.1f,0.1f,alpha); 
        drawCircle(ix-3,iy+2,1.5f); 
        drawCircle(ix+3,iy+2,1.5f); 
        drawArc(ix,iy+1,4,PI+0.3f,2*PI-0.3f,1.5f); 
        break; 
    case MOOD_ANGRY: 
        setColor4(0.95f,0.25f,0.2f,alpha); 
        drawCircle(ix,iy,9); 
        setColor4(1,1,1,alpha); 
        drawText(ix-4,iy-4,">_<",0.5f); 
        break; 
    case MOOD_SLEEPING: 
        setColor4(0.5f,0.5f,0.9f,alpha); 
        drawCircle(ix,iy,9); 
        setColor4(1,1,1,alpha); 
        drawText(ix-4,iy-4,"zz",0.5f); 
        break; 
    case MOOD_SICK: 
        setColor4(0.5f,0.85f,0.3f,alpha); 
        drawCircle(ix,iy,9); 
        setColor4(0.1f,0.1f,0.1f,alpha); 
        drawText(ix-4,iy-4,"X(",0.5f); 
        break; 
    default: 
        setColor4(0.7f,0.9f,0.7f,alpha); 
        drawCircle(ix,iy,9); 
        break; 
    } 
    glDisable(GL_BLEND); 
} 

// Draw trick effect on top of cat
void drawTrickEffect(float cx, float cy, TrickType trick, float timer, float scale=1.0f){
    if(trick==TRICK_NONE) return;
    float bh=42*scale;
    float headY=cy+bh*0.55f+26*scale*0.55f;
    float alpha=clamp(timer,0,1.0f);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

    switch(trick){
    case TRICK_SIT:
        // Cat sitting upright – show "SIT!" badge
        setColor4(0.2f,0.8f,0.9f,alpha);
        drawRect(cx-22*scale, headY+45*scale, 44*scale, 18*scale);
        setColor4(1,1,1,alpha);
        drawText(cx-16*scale, headY+58*scale, "SIT!", 0.7f);
        // Arrow pointing down
        setColor4(0.2f,0.8f,0.9f,alpha);
        for(int ai=0;ai<3;ai++){
            float ay=headY+30*scale+ai*8*scale;
            drawTriangle(cx, ay+8*scale, cx-5*scale, ay, cx+5*scale, ay);
        }
        break;
    case TRICK_WAVE:
        // Paw wave animation
        setColor4(1.0f,0.8f,0.2f,alpha);
        drawRect(cx-20*scale, headY+45*scale, 40*scale, 18*scale);
        setColor4(0.1f,0.1f,0.1f,alpha);
        drawText(cx-18*scale, headY+58*scale, "WAVE!", 0.65f);
        // Waving paw line
        setColor4(cats[selectedCat].br, cats[selectedCat].bg, cats[selectedCat].bb, alpha);
        glLineWidth(3*scale);
        glBegin(GL_LINE_STRIP);
        for(int wi=0;wi<8;wi++){
            float wa=wi*PI/7;
            glVertex2f(cx+25*scale+wi*4*scale, cy+20*scale+10*scale*sinf(globalTime*5+wa));
        }
        glEnd(); glLineWidth(1);
        break;
    case TRICK_JUMP:
        // Stars bursting upward
        setColor4(0.9f,0.4f,1.0f,alpha);
        drawRect(cx-22*scale, headY+45*scale, 44*scale, 18*scale);
        setColor4(1,1,1,alpha);
        drawText(cx-18*scale, headY+58*scale, "JUMP!", 0.65f);
        for(int si=0;si<6;si++){
            float sa=si*PI/3+globalTime*3;
            float sd=20*scale+10*scale*sinf(globalTime*4+si);
            setColor4(0.9f,0.85f,0.1f,alpha*0.9f);
            drawCircle(cx+cosf(sa)*sd, headY+30*scale+sinf(sa)*sd, 4*scale, 5);
        }
        break;
    case TRICK_SPIN:
        // Rotating stars ring
        setColor4(0.1f,0.9f,0.5f,alpha);
        drawRect(cx-22*scale, headY+45*scale, 44*scale, 18*scale);
        setColor4(1,1,1,alpha);
        drawText(cx-18*scale, headY+58*scale, "SPIN!", 0.65f);
        for(int si=0;si<8;si++){
            float sa=si*PI/4+globalTime*6;
            setColor4(0.2f,0.9f,0.5f,alpha*0.85f);
            drawCircle(cx+cosf(sa)*28*scale, cy+sinf(sa)*28*scale, 5*scale, 5);
        }
        break;
    case TRICK_HIGHFIVE:
        setColor4(1.0f,0.5f,0.1f,alpha);
        drawRect(cx-30*scale, headY+45*scale, 60*scale, 18*scale);
        setColor4(1,1,1,alpha);
        drawText(cx-26*scale, headY+58*scale, "HI-5!", 0.65f);
        // Two paws
        setColor4(cats[selectedCat].br, cats[selectedCat].bg, cats[selectedCat].bb, alpha);
        drawEllipse(cx+32*scale, cy+20*scale, 10*scale, 7*scale);
        break;
    case TRICK_ROLL:
        setColor4(0.6f,0.3f,0.9f,alpha);
        drawRect(cx-22*scale, headY+45*scale, 44*scale, 18*scale);
        setColor4(1,1,1,alpha);
        drawText(cx-20*scale, headY+58*scale, "ROLL!", 0.65f);
        // Rolling arc
        setColor4(0.6f,0.3f,0.9f,alpha*0.7f);
        drawArc(cx, cy, 40*scale, globalTime*4, globalTime*4+PI, 2.5f*scale);
        break;
    case TRICK_BEG:
        setColor4(0.9f,0.2f,0.6f,alpha);
        drawRect(cx-22*scale, headY+45*scale, 44*scale, 18*scale);
        setColor4(1,1,1,alpha);
        drawText(cx-18*scale, headY+58*scale, "BEG!", 0.65f);
        // Both paws up
        setColor4(cats[selectedCat].br, cats[selectedCat].bg, cats[selectedCat].bb, alpha);
        drawEllipse(cx-22*scale, cy+25*scale, 8*scale, 6*scale);
        drawEllipse(cx+22*scale, cy+25*scale, 8*scale, 6*scale);
        break;
case TRICK_FETCH:
    {
        setColor4(0.2f,0.6f,1.0f,alpha);
        drawRect(cx-26*scale, headY+45*scale, 52*scale, 18*scale);
        setColor4(1,1,1,alpha);
        drawText(cx-22*scale, headY+58*scale, "FETCH!", 0.65f);
        // Ball
        float bx=cx+50*scale*sinf(globalTime*3);
        setColor4(0.95f,0.7f,0.1f,alpha);
        drawCircle(bx, cy+10*scale, 10*scale);
        break;
    }
    default: break;
    }
    glDisable(GL_BLEND);
}

// Quadratic curve helper used by the realistic coat, tail and facial details.
// Kept local to the cat renderer so the rest of the project remains unchanged.
void drawCatBezier(float x0,float y0,float x1,float y1,float x2,float y2,
                   float width,int segments=16){
    glLineWidth(width);
    glBegin(GL_LINE_STRIP);
    for(int i=0;i<=segments;i++){
        float t=(float)i/(float)segments, u=1.0f-t;
        glVertex2f(u*u*x0+2.0f*u*t*x1+t*t*x2,
                   u*u*y0+2.0f*u*t*y1+t*t*y2);
    }
    glEnd();
    glLineWidth(1.0f);
}

void drawCat(float cx, float cy, Cat& cat, float scale=1.0f, bool selected=false){
    // Realistic side/three-quarter cat silhouette. Signature and game-state
    // inputs are unchanged: all existing callers and AI/animation code remain valid.
    const float s=scale;
    const float breath=1.0f+0.012f*sinf(cat.breathe);
    const bool asleep=cat.sleeping;
    const bool fluffy=(cat.type==PERSIAN || cat.type==RAGDOLL);
    const float bodyX=cx-5.0f*s;
    const float bodyY=cy+1.0f*s;
    const float bodyRX=(cat.stretching?56.0f:48.0f)*s*breath;
    const float bodyRY=(cat.stretching?23.0f:27.0f)*s*breath;
    const float headX=cx+29.0f*s;
    float headY=cy+30.0f*s;
    if(cat.eating) headY-=7.0f*s;
    if(asleep) headY-=13.0f*s;
    const float floorY=cy-34.0f*s;

    const float cr=cat.br, cg=cat.bg, cb=cat.bb;
    const float dr=clamp(cr*0.62f,0.0f,1.0f);
    const float dg=clamp(cg*0.62f,0.0f,1.0f);
    const float db=clamp(cb*0.62f,0.0f,1.0f);
    const float lr=clamp(cr+0.18f,0.0f,1.0f);
    const float lg=clamp(cg+0.18f,0.0f,1.0f);
    const float lb=clamp(cb+0.18f,0.0f,1.0f);

    // Ground contact shadow and selected-cat highlight.
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    setColor4(0.02f,0.015f,0.025f,0.20f);
    drawEllipse(cx-2.0f*s,floorY-1.0f*s,53.0f*s,6.5f*s,40,true);
    glDisable(GL_BLEND);
    if(selected){
        float pulse=0.5f+0.5f*sinf(globalTime*3.0f);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        setColor4(1.0f,0.78f,0.16f,0.10f+0.10f*pulse);
        drawEllipse(cx+2.0f*s,cy+12.0f*s,69.0f*s,78.0f*s,48,true);
        glDisable(GL_BLEND);
        setColor(0.96f,0.76f,0.12f);
        drawEllipse(cx+2.0f*s,cy+12.0f*s,70.0f*s,79.0f*s,48,false);
    }

    // Tail: layered stroke creates a tapered, softly shaded tail.
    float tailA=(cat.tailAngle+cat.tailWobble)*(PI/180.0f);
    float tailX0=bodyX-bodyRX*0.88f, tailY0=bodyY+1.0f*s;
    float curl=asleep?1.0f:0.0f;
    float tailX1=tailX0-20.0f*s*cosf(tailA+0.12f);
    float tailY1=tailY0+17.0f*s*sinf(tailA+0.12f)+curl*10.0f*s;
    float tailX2=tailX1-20.0f*s*cosf(tailA+0.42f);
    float tailY2=tailY1+24.0f*s*sinf(tailA+0.42f)+curl*13.0f*s;
    float tailX3=tailX2-12.0f*s*cosf(tailA+0.72f);
    float tailY3=tailY2+18.0f*s*sinf(tailA+0.72f)+curl*9.0f*s;
    setColor(dr,dg,db);
    glLineWidth((fluffy?10.0f:7.0f)*s);
    glBegin(GL_LINE_STRIP);
    for(int i=0;i<=20;i++){
        float t=(float)i/20.0f,u=1.0f-t;
        float x=u*u*u*tailX0+3*u*u*t*tailX1+3*u*t*t*tailX2+t*t*t*tailX3;
        float y=u*u*u*tailY0+3*u*u*t*tailY1+3*u*t*t*tailY2+t*t*t*tailY3;
        glVertex2f(x,y);
    }
    glEnd();
    setColor(cr,cg,cb);
    glLineWidth((fluffy?6.5f:4.2f)*s);
    glBegin(GL_LINE_STRIP);
    for(int i=0;i<=20;i++){
        float t=(float)i/20.0f,u=1.0f-t;
        float x=u*u*u*tailX0+3*u*u*t*tailX1+3*u*t*t*tailX2+t*t*t*tailX3;
        float y=u*u*u*tailY0+3*u*u*t*tailY1+3*u*t*t*tailY2+t*t*t*tailY3;
        glVertex2f(x,y);
    }
    glEnd(); glLineWidth(1.0f);

    // Hind legs are behind the torso. The gait still uses the original pawAnim.
    float gait=cat.moving?cat.pawAnim:0.0f;
    for(int side=-1;side<=1;side+=2){
        float lx=bodyX-side*22.0f*s;
        float offset=(side<0?gait:-gait)*0.30f;
        setColor(dr,dg,db);
        drawEllipse(lx+offset,floorY+17.0f*s,10.0f*s,19.0f*s,32,true);
        setColor(cr,cg,cb);
        drawEllipse(lx+offset,floorY+7.0f*s,10.5f*s,7.0f*s,28,true);
    }

    // Torso, belly shade and shoulder/chest volume.
    setColor(dr,dg,db);
    drawEllipse(bodyX,bodyY-2.0f*s,bodyRX*1.02f,bodyRY*1.02f,56,true);
    setColor(cr,cg,cb);
    drawEllipse(bodyX,bodyY+1.0f*s,bodyRX,bodyRY,56,true);
    setColor(lr,lg,lb);
    drawEllipse(bodyX+4.0f*s,bodyY+bodyRY*0.48f,bodyRX*0.62f,bodyRY*0.34f,48,true);
    setColor(clamp(cr+0.22f,0,1),clamp(cg+0.21f,0,1),clamp(cb+0.20f,0,1));
    drawEllipse(headX-10.0f*s,bodyY+8.0f*s,17.0f*s,20.0f*s,40,true);

    // Breed coat markings follow the body curvature rather than square blocks.
    if(cat.type==TABBY || cat.type==GINGER_CAT || cat.type==TIGER_CAT){
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        setColor4(cat.sr,cat.sg,cat.sb,cat.type==TIGER_CAT?0.78f:0.58f);
        int stripes=(cat.type==TIGER_CAT?5:4);
        for(int i=0;i<stripes;i++){
            float x=bodyX-25.0f*s+i*13.0f*s;
            drawCatBezier(x-3.0f*s,bodyY+bodyRY*0.86f,
                          x+5.0f*s,bodyY+2.0f*s,
                          x-1.0f*s,bodyY-bodyRY*0.82f,2.3f*s,14);
        }
        glDisable(GL_BLEND);
    }
    if(cat.hasSpots || cat.type==CALICO){
        for(int i=0;i<3;i++){
            float px=bodyX+(cat.spotSeeds[i*2]-0.5f)*bodyRX*1.35f;
            float py=bodyY+(cat.spotSeeds[i*2+1]-0.5f)*bodyRY*1.30f;
            setColor(cat.sr,cat.sg,cat.sb);
            drawEllipse(px,py,7.0f*s+(i%2)*2.0f*s,5.0f*s,24,true);
        }
        if(cat.type==CALICO){
            setColor(0.86f,0.38f,0.12f); drawEllipse(bodyX-25*s,bodyY+8*s,9*s,6*s,24,true);
            setColor(0.12f,0.10f,0.10f); drawEllipse(bodyX+14*s,bodyY-10*s,8*s,6*s,24,true);
        }
    }
    if(cat.type==SIAMESE || cat.type==RAGDOLL){
        setColor(cat.sr,cat.sg,cat.sb);
        drawEllipse(bodyX-2.0f*s,bodyY-1.0f*s,bodyRX*0.22f,bodyRY*0.60f,36,true);
    }
    if(cat.type==BLACK_CAT){
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        setColor4(0.82f,0.80f,0.88f,0.16f);
        drawEllipse(bodyX+5*s,bodyY+bodyRY*0.55f,bodyRX*0.55f,4*s,36,true);
        glDisable(GL_BLEND);
    }
    if(cat.type==SPHINX_CAT){
        setColor(dr,dg,db);
        for(int i=-1;i<=1;i++)
            drawCatBezier(bodyX-22*s,bodyY+i*8*s,bodyX,bodyY+i*11*s,bodyX+22*s,bodyY+i*7*s,1.0f*s,12);
    }
    if(cat.type==PERSIAN || cat.type==RAGDOLL){
        setColor(lr,lg,lb);
        for(int i=0;i<7;i++){
            float x=bodyX-28*s+i*9*s;
            drawEllipse(x,bodyY+bodyRY*0.66f,5.0f*s,4.0f*s,18,true);
        }
    }

    // Forelegs and rounded paws; alternating offsets retain the walk animation.
    for(int side=-1;side<=1;side+=2){
        float lx=headX-15.0f*s+(side<0?-7.0f:8.0f)*s;
        float pawOffset=cat.pawAnim*(side>0?0.42f:-0.42f);
        setColor(dr,dg,db);
        drawEllipse(lx,floorY+19.0f*s,7.5f*s,18.0f*s,28,true);
        setColor(cr,cg,cb);
        drawEllipse(lx+pawOffset,floorY+6.0f*s,9.0f*s,7.0f*s,28,true);
        setColor(lr,lg,lb);
        for(int toe=-1;toe<=1;toe++)
            drawCatBezier(lx+pawOffset+(toe*3.0f-1.0f)*s,floorY+4.0f*s,
                          lx+pawOffset+toe*3.0f*s,floorY+2.5f*s,
                          lx+pawOffset+(toe*3.0f+1.0f)*s,floorY+4.0f*s,0.8f*s,6);
    }

    // Head: cheeks and muzzle are offset forward to make a recognizable feline profile.
    setColor(dr,dg,db); drawEllipse(headX,headY-1.5f*s,26.0f*s,23.0f*s,48,true);
    setColor(cr,cg,cb); drawEllipse(headX,headY+1.0f*s,25.0f*s,22.0f*s,48,true);
    setColor(lr,lg,lb); drawEllipse(headX+5.0f*s,headY-7.0f*s,20.0f*s,13.0f*s,40,true);
    if(cat.type==SIAMESE || cat.type==RAGDOLL){
        setColor(cat.sr,cat.sg,cat.sb);
        drawEllipse(headX+6.0f*s,headY-4.0f*s,17.0f*s,17.0f*s,40,true);
    }
    if(cat.type==PERSIAN){
        setColor(lr,lg,lb);
        for(int i=0;i<9;i++){
            float a=PI*0.10f+i*(PI*0.80f/8.0f);
            drawEllipse(headX+cosf(a)*23.0f*s,headY-4.0f*s+sinf(a)*18.0f*s,4.5f*s,5.5f*s,18,true);
        }
    }
    if(cat.type==SPHINX_CAT){
        setColor(dr,dg,db);
        drawCatBezier(headX-12*s,headY+7*s,headX,headY+3*s,headX+12*s,headY+7*s,1.0f*s,10);
        drawCatBezier(headX-11*s,headY-1*s,headX,headY-4*s,headX+11*s,headY-1*s,0.9f*s,10);
    }

    // Tall triangular ears, smaller and rounder on the Persian.
    float earH=(cat.type==SPHINX_CAT?29.0f:(cat.type==PERSIAN?16.0f:22.0f))*s;
    setColor(dr,dg,db);
    drawTriangle(headX-19*s,headY+12*s,headX-16*s,headY+earH,headX-3*s,headY+16*s);
    drawTriangle(headX+3*s,headY+16*s,headX+17*s,headY+earH,headX+20*s,headY+12*s);
    setColor(cr,cg,cb);
    drawTriangle(headX-17*s,headY+13*s,headX-15*s,headY+earH-4*s,headX-7*s,headY+16*s);
    drawTriangle(headX+7*s,headY+16*s,headX+15*s,headY+earH-4*s,headX+18*s,headY+13*s);
    setColor(0.78f,0.40f,0.44f);
    drawTriangle(headX-15*s,headY+14*s,headX-15*s,headY+earH-7*s,headX-9*s,headY+16*s);
    drawTriangle(headX+9*s,headY+16*s,headX+15*s,headY+earH-7*s,headX+15*s,headY+14*s);

    // Forehead M and short cheek bars on tabby/ginger/tiger coats.
    if(cat.type==TABBY || cat.type==GINGER_CAT || cat.type==TIGER_CAT){
        setColor(cat.sr,cat.sg,cat.sb);
        drawCatBezier(headX-10*s,headY+11*s,headX-5*s,headY+17*s,headX,headY+11*s,1.5f*s,10);
        drawCatBezier(headX,headY+11*s,headX+5*s,headY+17*s,headX+10*s,headY+11*s,1.5f*s,10);
    }

    // Almond-shaped eyes with breed-specific iris colours and the original blink state.
    float eyeY=headY+2.0f*s;
    float eyeSep=9.0f*s;
    float eyeH=(cat.blinking||asleep)?1.0f*s:4.4f*s;
    for(int side=-1;side<=1;side+=2){
        float ex=headX+side*eyeSep;
        if(cat.blinking || asleep){
            setColor(dr,dg,db);
            drawCatBezier(ex-5*s,eyeY,ex,eyeY-2*s,ex+5*s,eyeY,1.7f*s,10);
        }else{
            setColor(0.97f,0.95f,0.89f); drawEllipse(ex,eyeY,5.7f*s,eyeH+1.0f*s,24,true);
            setColor(cat.er,cat.eg,cat.eb); drawEllipse(ex,eyeY,3.8f*s,eyeH,24,true);
            setColor(0.025f,0.018f,0.018f); drawEllipse(ex+0.3f*s,eyeY,1.25f*s,eyeH,18,true);
            setColor(1,1,1); drawCircle(ex-1.2f*s,eyeY+1.5f*s,1.0f*s,10,true);
            setColor(dr,dg,db);
            drawCatBezier(ex-5.8f*s,eyeY+2.5f*s,ex,eyeY+5.0f*s,ex+5.8f*s,eyeY+2.5f*s,0.9f*s,8);
        }
    }

    // Muzzle pads, triangular nose, philtrum, mouth and whisker follicles.
    setColor(clamp(cr+0.27f,0,1),clamp(cg+0.25f,0,1),clamp(cb+0.23f,0,1));
    drawEllipse(headX+1.0f*s,headY-9.0f*s,7.0f*s,5.0f*s,24,true);
    drawEllipse(headX+10.0f*s,headY-9.0f*s,7.0f*s,5.0f*s,24,true);
    setColor(0.86f,0.47f,0.54f);
    drawTriangle(headX+3.0f*s,headY-5.0f*s,headX+9.0f*s,headY-5.0f*s,headX+6.0f*s,headY-9.0f*s);
    setColor(0.22f,0.12f,0.13f);
    glBegin(GL_LINES);
    glVertex2f(headX+6*s,headY-9*s); glVertex2f(headX+6*s,headY-13*s);
    glVertex2f(headX+6*s,headY-13*s); glVertex2f(headX+2*s,headY-15*s);
    glVertex2f(headX+6*s,headY-13*s); glVertex2f(headX+10*s,headY-15*s);
    glEnd();
    for(int side=-1;side<=1;side+=2)
        for(int i=0;i<3;i++) drawCircle(headX+6*s+side*(7.0f+i*2.0f)*s,headY-(8.0f+(i%2)*2.0f)*s,0.65f*s,8,true);

    // Three fine whiskers on each cheek.
    setColor(cat.type==BLACK_CAT?0.72f:0.88f,cat.type==BLACK_CAT?0.70f:0.86f,cat.type==BLACK_CAT?0.76f:0.84f);
    glLineWidth(0.8f*s);
    for(int side=-1;side<=1;side+=2){
        for(int i=0;i<3;i++){
            float y=headY-9.0f*s+i*3.0f*s;
            float ex=headX+6.0f*s+side*(28.0f+(i%2)*3.0f)*s;
            float ey=headY-7.0f*s+i*6.0f*s;
            glBegin(GL_LINES); glVertex2f(headX+side*8.0f*s,y); glVertex2f(ex,ey); glEnd();
        }
    }
    glLineWidth(1.0f);

    // State overlays: preserve eating, grooming, playing, sick and stretching cues.
    if(cat.eating){
        setColor(0.65f,0.36f,0.16f); drawEllipse(headX+20*s,headY-19*s,5*s,3*s,18,true);
        setColor(0.94f,0.82f,0.48f); drawCircle(headX+21*s,headY-17*s,1.4f*s,10,true);
    }
    if(cat.grooming){
        setColor(0.95f,0.86f,0.25f);
        for(int i=0;i<5;i++) drawCircle(headX-17*s+i*3*s,headY+24*s+2*sinf(globalTime*8+i),1.2f*s,8,true);
    }
    if(cat.playing){
        float bx=cx+62*s*sinf(globalTime*2.5f), by=cy-8*s;
        setColor(0.92f,0.18f,0.48f); drawCircle(bx,by,7*s,24,true);
        setColor(0.62f,0.06f,0.28f); drawArc(bx,by,6*s,0,PI,1.0f*s,12);
    }
    if(cat.sick){
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        float a=0.35f+0.25f*sinf(globalTime*4.0f);
        setColor4(0.38f,0.82f,0.30f,a);
        drawEllipse(headX+18*s,headY+16*s,2.8f*s,2.8f*s,16,true);
        drawEllipse(headX-18*s,headY+12*s,2.3f*s,2.3f*s,16,true);
        glDisable(GL_BLEND);
    }
    if(cat.stretching){
        setColor(lr,lg,lb); drawEllipse(bodyX,bodyY+bodyRY*0.35f,bodyRX*0.68f,3.0f*s,32,true);
    }
    if(asleep){
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        float za=0.5f+0.35f*sinf(globalTime*1.5f);
        setColor4(0.62f,0.72f,1.0f,za); drawText(headX+25*s,headY+23*s,"z",0.7f);
        setColor4(0.62f,0.72f,1.0f,za*0.75f); drawText(headX+36*s,headY+34*s,"z",0.9f);
        glDisable(GL_BLEND);
    }

    // Keep existing trick, mood, needs and progression indicators.
    if(cat.performingTrick && cat.trickTimer>0)
        drawTrickEffect(cx,cy,cat.currentTrick,cat.trickTimer,s);
    drawMoodIcon(cx,headY+earH+8.0f*s,cat.mood);
    float labelY=headY+earH+27.0f*s;
    if(cat.hunger>0.65f){
        setColor(1.0f,0.35f,0.1f); drawText(cx-18*s,labelY,"Hungry!",0.65f); labelY+=16*s;
    }
    if(cat.dirty>0.65f){
        setColor(0.5f,0.75f,0.2f); drawText(cx-15*s,labelY,"Dirty!",0.65f); labelY+=16*s;
    }
    if(cat.health<0.35f){
        setColor(0.3f,0.85f,0.4f); drawText(cx-12*s,labelY,"Sick!",0.65f);
    }
    if(cat.trickCount>0){
        char tbuf[16]; snprintf(tbuf,16,"T:%d",cat.trickCount);
        setColor(0.2f,0.6f,0.9f); drawRect(cx+15*s,headY+earH+22*s,28*s,13*s);
        setColor(1,1,1); drawText(cx+17*s,headY+earH+28*s,tbuf,0.55f);
    }
    char lbuf[8]; snprintf(lbuf,8,"Lv%d",cat.level);
    setColor(0.95f,0.75f,0.1f); drawRect(cx-15*s,headY+earH+22*s,30*s,13*s);
    setColor(0.1f,0.05f,0.0f); drawText(cx-12*s,headY+earH+28*s,lbuf,0.55f);
}

// ───────────────────────────────────────────────────────────────────────────── 
//  Room decoration helpers 
// ───────────────────────────────────────────────────────────────────────────── 
void drawScratchPost(float x, float y){ 
    setColor(0.52f,0.35f,0.18f); 
    drawRect(x, y, 36, 160); 
    for(int ry=0;ry<160;ry+=8){ 
        setColor(0.72f+(ry%16>8?0.06f:0), 0.56f, 0.32f); 
        drawRect(x-1,y+ry,38,7); 
    } 
    setColor(0.50f,0.32f,0.14f); 
    drawRect(x-16,y+155,68,16); 
    setColor(0.85f,0.72f,0.58f); 
    drawRect(x-12,y+165,60,12); 
    float byo=y+80+15*sinf(globalTime+x*0.01f); 
    setColor(0.35f,0.35f,0.35f); 
    glLineWidth(1.2f); 
    glBegin(GL_LINES); 
    glVertex2f(x+18,y+170); glVertex2f(x+18,byo+8); 
    glEnd(); 
    setColor(0.9f,0.2f,0.2f); 
    drawCircle(x+18, byo, 8); 
} 

void drawFoodBowl(float x, float y, bool hasFood=true){ 
    setColor(0.3f,0.3f,0.3f); 
    drawEllipse(x+22,y-2, 24,5); 
    setColor(0.72f,0.72f,0.78f); 
    drawEllipse(x+22,y+6, 22,9); 
    setColor(0.55f,0.55f,0.62f); 
    drawRect(x,y+2, 44,5); 
    if(hasFood){ 
        setColor(0.68f,0.32f,0.10f); 
        drawEllipse(x+22,y+8, 17,5); 
    } 
} 

void drawWaterFountain(float x, float y){ 
    setColor(0.55f,0.75f,0.92f); 
    drawRect(x,y, 36,28); 
    setColor(0.42f,0.62f,0.85f); 
    drawEllipse(x+18,y+28, 20,7); 
    setColor4(0.6f,0.88f,1.0f,0.75f); 
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); 
    float wphase=globalTime*2; 
    for(int wi=0;wi<4;wi++){ 
        float wx2=x+10+wi*5+2*sinf(wphase+wi); 
        glBegin(GL_LINE_STRIP); 
        for(int wk=0;wk<6;wk++){ 
            glVertex2f(wx2,y+28+wk*3-2*sinf(wphase+wi+wk*0.5f)); 
        } 
        glEnd(); 
    } 
    glDisable(GL_BLEND); 
} 

void drawBed(float x, float y){ 
    setColor(0.60f,0.38f,0.22f); 
    drawEllipse(x+40,y+8, 44,20); 
    setColor(0.88f,0.65f,0.58f); 
    drawEllipse(x+40,y+12, 36,15); 
    setColor(0.96f,0.84f,0.76f); 
    drawEllipse(x+18,y+16, 16,10); 
    setColor(0.9f,0.4f,0.5f); 
    drawCircle(x+18,y+17,3,8); 
} 

void drawToy(float x, float y){ 
    setColor(0.55f,0.38f,0.18f); 
    glLineWidth(2); 
    glBegin(GL_LINES); 
    glVertex2f(x+5,y); glVertex2f(x+20,y+25); glEnd(); 
    glLineWidth(1); 
    for(int fi=0;fi<4;fi++){ 
        float fa=fi*PI/4+globalTime*2; 
        setColor(0.9f-fi*0.1f, 0.3f, 0.6f+fi*0.1f); 
        drawTriangle(x+5,y, x+5+cosf(fa)*18,y+sinf(fa)*18, 
                     x+5+cosf(fa+0.4f)*14,y+sinf(fa+0.4f)*14); 
    } 
} 

// ─────────────────────────────────────────────────────────────────────────────
//  Interior decoration helpers (environment only; cat rendering is untouched)
// ─────────────────────────────────────────────────────────────────────────────
void drawWallFrame(float x, float y, float w=74.0f, float h=82.0f){
    // Soft shadow, wooden frame and a calm botanical print.
    setColor(0.34f,0.22f,0.14f); drawRoundedRect(x+4,y-4,w,h,5,true);
    setColor(0.48f,0.29f,0.16f); drawRoundedRect(x,y,w,h,5,true);
    setColor(0.93f,0.88f,0.75f); drawRect(x+6,y+6,w-12,h-12);
    setColor(0.78f,0.84f,0.72f); drawEllipse(x+w*0.50f,y+h*0.52f,17,23);
    setColor(0.30f,0.52f,0.34f);
    glLineWidth(2.0f); glBegin(GL_LINES);
    glVertex2f(x+w*0.50f,y+13); glVertex2f(x+w*0.50f,y+h-13);
    glVertex2f(x+w*0.50f,y+h*0.45f); glVertex2f(x+w*0.31f,y+h*0.64f);
    glVertex2f(x+w*0.50f,y+h*0.60f); glVertex2f(x+w*0.70f,y+h*0.77f);
    glEnd(); glLineWidth(1.0f);
    setColor(0.48f,0.67f,0.43f);
    drawEllipse(x+w*0.34f,y+h*0.65f,8,4);
    drawEllipse(x+w*0.67f,y+h*0.77f,8,4);
    drawEllipse(x+w*0.43f,y+h*0.39f,7,4);
}

void drawIndoorPlant(float x, float y, float scale=1.0f){
    // Decorative potted plant; kept clear of cat sprites and interaction objects.
    setColor(0.20f,0.14f,0.10f); drawEllipse(x+23*scale,y+3*scale,25*scale,5*scale);
    setColor(0.72f,0.39f,0.24f);
    drawRect(x+7*scale,y+5*scale,32*scale,25*scale);
    drawEllipse(x+23*scale,y+30*scale,16*scale,5*scale);
    setColor(0.34f,0.22f,0.14f); drawRect(x+7*scale,y+5*scale,32*scale,4*scale);
    setColor(0.25f,0.48f,0.30f);
    for(int i=0;i<5;i++){
        float a=(-1.15f+i*0.57f);
        float ex=x+(23+cosf(a)*25)*scale;
        float ey=y+(42+sinf(a)*25)*scale;
        glLineWidth(2.0f); glBegin(GL_LINES);
        glVertex2f(x+23*scale,y+29*scale); glVertex2f(ex,ey); glEnd();
        drawEllipse(ex,ey,7*scale,13*scale);
    }
    setColor(0.48f,0.68f,0.42f);
    drawEllipse(x+23*scale,y+62*scale,7*scale,15*scale);
}

void drawWallShelf(float x, float y){
    setColor(0.34f,0.20f,0.11f); drawRect(x,y,150,9);
    setColor(0.60f,0.38f,0.21f); drawRect(x-3,y+9,156,5);
    setColor(0.42f,0.26f,0.15f); drawRect(x+12,y-18,7,18); drawRect(x+130,y-18,7,18);
    // A few neatly arranged books and a small planter.
    setColor(0.70f,0.36f,0.28f); drawRect(x+16,y+14,13,28);
    setColor(0.34f,0.52f,0.66f); drawRect(x+31,y+14,12,33);
    setColor(0.82f,0.68f,0.36f); drawRect(x+45,y+14,14,25);
    setColor(0.48f,0.31f,0.20f); drawRect(x+72,y+14,29,12);
    drawIndoorPlant(x+103,y+10,0.48f);
}

void drawFloorRug(float x, float y, float w, float h){
    setColor(0.30f,0.19f,0.12f); drawRoundedRect(x+5,y-4,w,h,18,true);
    setColor(0.72f,0.48f,0.34f); drawRoundedRect(x,y,w,h,18,true);
    setColor(0.88f,0.70f,0.53f); drawRoundedRect(x+10,y+9,w-20,h-18,13,false);
    setColor(0.88f,0.70f,0.53f);
    for(int i=0;i<9;i++){
        float px=x+35+i*(w-70)/8.0f;
        drawCircle(px,y+h*0.5f,2.4f,12,true);
    }
}

// ───────────────────────────────────────────────────────────────────────────── 
//  Draw Inside Shop
// ───────────────────────────────────────────────────────────────────────────── 
void drawInsideShop(){ 
    float wr=0.96f,wg=0.91f,wb=0.80f; 
    if(nightMode){ wr*=0.55f; wg*=0.55f; wb*=0.6f; } 
    setColor(wr,wg,wb); 
    drawRect(0,200,WORLD_W,WORLD_H-200); 

    setColor(clamp(wr-0.04f,0,1), clamp(wg-0.04f,0,1), clamp(wb-0.04f,0,1)); 
    for(int px=0;px<(int)WORLD_W;px+=90){ 
        for(int py=240;py<(int)WORLD_H;py+=90){ 
            drawRect(px+42,py+42,6,6); 
            drawRect(px,py+42,6,6); 
        } 
    } 

    setColor(0.68f,0.48f,0.28f); 
    drawRect(0,196,WORLD_W,12); 

    float fr=0.52f,fg=0.36f,fb=0.20f; 
    if(nightMode){ fr*=0.6f; fg*=0.6f; fb*=0.6f; } 
    setColor(fr,fg,fb); 
    drawRect(0,0,WORLD_W,200); 
    for(int px=0;px<(int)WORLD_W;px+=90){ 
        setColor(fr*0.88f,fg*0.88f,fb*0.88f); 
        drawRect(px,0,2,200); 
    } 

    float skyr,skyg,skyb; 
    getSkyColor(dayTime,skyr,skyg,skyb); 

    for(int wi=0;wi<6;wi++){ 
        float wx=200+wi*500; 
        setColor(skyr,skyg,skyb); 
        drawRect(wx,360,200,200); 
        setColor(0.88f,0.28f,0.40f); 
        drawRect(wx,360,35,200); 
        drawRect(wx+165,360,35,200); 
        setColor(0.60f,0.38f,0.18f); 
        drawRectOutline(wx,360,200,200,4); 
        drawRect(wx+98,360,4,200); 
        drawRect(wx,458,200,4); 
        if(!nightMode){ 
            glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); 
            setColor4(1,0.95f,0.7f, 0.08f*sinf(globalTime*0.3f+wi)+0.10f); 
            glBegin(GL_TRIANGLES); 
            glVertex2f(wx+45,360); glVertex2f(wx+155,360); 
            glVertex2f(wx+165,200); glEnd(); 
            glDisable(GL_BLEND); 
        } 
        if(nightMode){ 
            setColor(0.95f,0.92f,0.78f); 
            drawCircle(wx+130,500,22); 
            setColor(skyr*0.85f,skyg*0.85f,skyb*0.85f); 
            drawCircle(wx+142,494,18); 
        } 
    } 

    // Warm, lived-in shop details: framed prints, wall shelves and plants.
    // These are drawn behind the cats and do not alter drawCat() or its animation.
    const float artXs[] = {455, 955, 1455, 1955, 2455, 2955};
    for(int ai=0;ai<6;ai++) drawWallFrame(artXs[ai],245,62,78);
    drawWallShelf(610,285);
    drawWallShelf(2110,285);
    drawIndoorPlant(82,202,0.88f);
    drawIndoorPlant(3060,202,0.88f);
    drawFloorRug(1120,35,520,112);

    // Scratch posts
    for(int spi=0;spi<4;spi++){ 
        float spx=60+spi*800; 
        drawScratchPost(spx,200); 
    } 

    // Beds (10 cats)
    for(int bi=0;bi<10;bi++){ 
        drawBed(bi*310+155, 215); 
    } 

    // Food bowls
    for(int i=0;i<MAX_CATS;i++){ 
        bool hasFood=cats[i].hunger<0.9f; 
        drawFoodBowl(cats[i].wx-25, 175, catAdopted[i]&&hasFood); 
    } 

    // Water fountains
    drawWaterFountain(310, 175); 
    drawWaterFountain(880, 175); 
    drawWaterFountain(1450, 175); 
    drawWaterFountain(2020, 175); 
    drawWaterFountain(2600, 175); 

    // Toys
    drawToy(270, 195); 
    drawToy(820, 195); 
    drawToy(1380, 195); 
    drawToy(1920, 195); 
    drawToy(2480, 195);

    // Medicine cabinet
    setColor(0.85f,0.88f,0.90f); 
    drawRect(2950,360,70,110); 
    setColor(0.6f,0.65f,0.7f); 
    drawRectOutline(2950,360,70,110,2); 
    setColor(0.8f,0.2f,0.3f); 
    drawRect(2978,380,14,60); 
    drawRect(2968,395,34,14); 
    setColor(0.4f,0.4f,0.4f); 
    drawText(2950,480,"Medicine",0.6f); 

    // Shop sign
    float bx=WORLD_W/2-310; 
    setColor(0.88f,0.14f,0.36f); 
    drawRect(bx,640,620,58); 
    setColor(0.55f,0.04f,0.18f); 
    drawRectOutline(bx,640,620,58,3); 
    for(int si=0;si<7;si++){ 
        float sx=bx+40+si*88; 
        setColor(0.9f,0.85f,0.2f); 
        for(int k=0;k<5;k++){ 
            float a=k*2*PI/5-PI/2; 
            float bb=a+PI/5; 
            drawTriangle(sx,648+12, 
                         sx+cosf(a)*10,648+12+sinf(a)*10, 
                         sx+cosf(bb)*5,648+12+sinf(bb)*5); 
        } 
    } 
    setColor(1,1,1); 
    drawTextBold(bx+30,668,"PURRFECT CAT SHOP",1.25f); 
    setColor(0.95f,0.88f,0.55f); 
    drawText(bx+90,650,"~ Where Every Kitty Finds a Home ~",0.85f); 

    // Night overlay
    if(nightMode){ 
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); 
        setColor4(0.02f,0.02f,0.08f, 0.50f); 
        drawRect(0,0,WORLD_W,WORLD_H); 
        for(int li=0;li<8;li++){ 
            float lx=li*400+200; 
            for(int ra=80;ra>0;ra-=10){ 
                setColor4(0.95f,0.88f,0.55f, 0.025f); 
                drawCircle(lx,400,(float)ra,32); 
            } 
        } 
        glDisable(GL_BLEND); 
    } 

    // Cats
    for(int i=0;i<MAX_CATS;i++){ 
        if(!catAdopted[i]) continue; 
        drawCat(cats[i].wx, cats[i].wy, cats[i], 1.0f, i==selectedCat); 
        float ntw=textWidth(cats[i].name,0.7f)+8; 
        setColor(0.92f,0.82f,0.65f); 
        drawRect(cats[i].wx-ntw/2-2, cats[i].wy-102, ntw+4, 16); 
        setColor(0.2f,0.1f,0.05f); 
        drawText(cats[i].wx-ntw/2, cats[i].wy-91, cats[i].name, 0.7f); 
    } 
} 

// ───────────────────────────────────────────────────────────────────────────── 
//  Draw Outside Shop (ENHANCED with Vet+Groom doors, adoption panel)
// ───────────────────────────────────────────────────────────────────────────── 
void drawOutsideShop(){ 
    float skyr,skyg,skyb; 
    getSkyColor(dayTime,skyr,skyg,skyb); 

    setColor(skyr,skyg,skyb); 
    drawRect(0,300,WORLD_W,WORLD_H-300); 
    setColor(clamp(skyr+0.1f,0,1),clamp(skyg+0.05f,0,1),clamp(skyb+0.05f,0,1)); 
    drawRect(0,450,WORLD_W,WORLD_H-450); 

    // Stars at night
    if(nightMode || dayTime<0.2f || dayTime>0.8f){ 
        srand(42); 
        for(int si=0;si<80;si++){ 
            float sx=(rand()%((int)WORLD_W)); 
            float sy=400+(rand()%330); 
            float alpha=0.4f+0.6f*(float)rand()/RAND_MAX; 
            float twinkle=0.5f+0.5f*sinf(globalTime*2+si); 
            setColor4(1,1,0.95f,alpha*twinkle); 
            glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); 
            drawCircle(sx,sy,1.5f,5); 
            glDisable(GL_BLEND); 
        } 
        srand((unsigned)time(0)); 
    } 

    if(!nightMode){ 
        float sunX=WORLD_W*0.85f, sunY=550+(dayTime-0.5f)*200; 
        setColor4(1,0.95f,0.5f,0.9f); 
        drawCircle(sunX,sunY,32); 
        for(int ri=0;ri<8;ri++){ 
            float ra=ri*PI/4+globalTime*0.2f; 
            glLineWidth(2.5f); 
            glBegin(GL_LINES); 
            glVertex2f(sunX+cosf(ra)*36,sunY+sinf(ra)*36); 
            glVertex2f(sunX+cosf(ra)*50,sunY+sinf(ra)*50); 
            glEnd(); 
            glLineWidth(1); 
        } 
    } else { 
        setColor(0.95f,0.92f,0.78f); 
        drawCircle(WORLD_W*0.85f, 580, 28); 
        setColor(skyr*0.85f,skyg*0.85f,skyb*0.85f); 
        drawCircle(WORLD_W*0.85f+14, 574, 22); 
    } 

    // Clouds
    auto cloud=[&](float cx,float cy){ 
        setColor(1,1,1); if(nightMode) setColor(0.4f,0.4f,0.5f); 
        drawEllipse(cx,cy,50,22); 
        drawEllipse(cx-38,cy-6,32,18); 
        drawEllipse(cx+38,cy-6,32,18); 
        drawEllipse(cx-12,cy-14,28,18); 
        drawEllipse(cx+14,cy-12,24,16); 
    }; 
    float co=fmodf(globalTime*18,WORLD_W+300); 
    for(int ci=0;ci<6;ci++) cloud(ci*550-co+100, 580+ci*30%60); 

    // Ground / sidewalk
    setColor(0.52f,0.52f,0.52f); 
    drawRect(0,0,WORLD_W,170); 
    for(int x=0;x<(int)WORLD_W;x+=65){ 
        setColor(0.46f,0.46f,0.46f); 
        drawRect(x,0,2,170); 
    } 
    for(int y=0;y<170;y+=45) drawRect(0,y,WORLD_W,2); 

    // Road
    setColor(0.26f,0.26f,0.26f); 
    drawRect(0,0,WORLD_W,90); 
    setColor(0.92f,0.88f,0.1f); 
    for(int x=0;x<(int)WORLD_W;x+=130) drawRect(x,40,80,6); 

    // Building
    setColor(0.86f,0.73f,0.58f); 
    drawRect(100,170,WORLD_W-200,WORLD_H-170); 
    setColor(0.78f,0.62f,0.48f); 
    for(int by=170;by<(int)WORLD_H;by+=22){ 
        int shift=(by%44==0)?0:32; 
        for(int bx=shift;bx<(int)WORLD_W-100;bx+=64){ 
            drawRect(100+bx,by,62,20); 
        } 
    } 
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); 
    setColor4(0.86f,0.73f,0.58f,0.45f); 
    drawRect(100,170,WORLD_W-200,WORLD_H-170); 
    glDisable(GL_BLEND); 

    // Roof trim
    setColor(0.38f,0.20f,0.08f); 
    drawRect(80,WORLD_H-65,WORLD_W-160+40,65); 
    setColor(0.28f,0.13f,0.04f); 
    for(int x=80;x<(int)WORLD_W-120;x+=44){ 
        drawEllipse(x+22,WORLD_H-65,22,14); 
    } 

    // Main shop sign
    setColor(0.88f,0.12f,0.32f); 
    drawRect(WORLD_W/2-420, WORLD_H-138, 840, 70); 
    setColor(0.55f,0.04f,0.18f); 
    drawRectOutline(WORLD_W/2-420, WORLD_H-138, 840, 70, 4); 
    setColor(1,1,1); 
    drawTextBold(WORLD_W/2-400, WORLD_H-102, "PURRFECT CAT SHOP", 1.25f); 
    setColor(0.95f,0.88f,0.55f); 
    drawText(WORLD_W/2-300, WORLD_H-122, "~ Adopt Your Purr-fect Companion Today! ~", 0.95f); 

    // ── THREE MAIN DOORS ─────────────────────────────────────────────────────
    // Center: Main entrance
    float doorW=WORLD_W/2;
    setColor(0.38f,0.20f,0.08f); 
    drawRect(doorW-72,170,144,245); 
    setColor(0.30f,0.14f,0.05f); 
    drawRectOutline(doorW-72,170,144,245,5); 
    setColor(0.62f,0.86f,1.0f); 
    drawRect(doorW-56,245,48,88); 
    drawRect(doorW+8,245,48,88); 
    setColor(0.80f,0.68f,0.2f); 
    drawCircle(doorW+68,300,8); 
    setColor(0.88f,0.96f,0.65f); 
    drawRect(doorW-52,285,104,36); 
    setColor(0.15f,0.55f,0.12f); 
    drawRectOutline(doorW-52,285,104,36,2); 
    setColor(0.05f,0.42f,0.06f); 
    drawTextBold(doorW-38,299,"ENTER",1.0f);

    // Left side door: Vet Clinic
    float vetDoor=WORLD_W*0.25f;
    setColor(0.22f,0.40f,0.68f);
    drawRect(vetDoor-64,170,128,220);
    setColor(0.16f,0.28f,0.50f);
    drawRectOutline(vetDoor-64,170,128,220,5);
    setColor(0.72f,0.90f,1.0f);
    drawRect(vetDoor-48,230,40,80);
    drawRect(vetDoor+8,230,40,80);
    setColor(0.80f,0.68f,0.2f);
    drawCircle(vetDoor+48,270,7);
    // Red cross on vet door
    setColor(0.9f,0.1f,0.15f);
    drawRect(vetDoor-9,260,18,60);
    drawRect(vetDoor-25,278,50,18);
    // Vet sign above
    setColor(0.2f,0.5f,0.85f);
    drawRect(vetDoor-90,384,180,35);
    setColor(0.12f,0.28f,0.55f);
    drawRectOutline(vetDoor-90,384,180,35,3);
    setColor(1,1,1);
    drawTextBold(vetDoor-75,402,"VETERINARY CLINIC",0.72f);
    setColor(0.8f,0.95f,1.0f);
    drawText(vetDoor-48,388,"Press TAB -> Vet",0.65f);

    // Right side door: Grooming Salon
    float groomDoor=WORLD_W*0.75f;
    setColor(0.78f,0.32f,0.55f);
    drawRect(groomDoor-64,170,128,220);
    setColor(0.55f,0.18f,0.35f);
    drawRectOutline(groomDoor-64,170,128,220,5);
    setColor(1.0f,0.82f,0.92f);
    drawRect(groomDoor-48,230,40,80);
    drawRect(groomDoor+8,230,40,80);
    setColor(0.80f,0.68f,0.2f);
    drawCircle(groomDoor+48,270,7);
    // Scissors icon on groom door
    setColor(0.95f,0.85f,0.20f);
    glLineWidth(3);
    glBegin(GL_LINES);
    glVertex2f(groomDoor-12,265); glVertex2f(groomDoor+12,295); glEnd();
    glBegin(GL_LINES);
    glVertex2f(groomDoor+12,265); glVertex2f(groomDoor-12,295); glEnd();
    glLineWidth(1);
    // Groom sign above
    setColor(0.85f,0.35f,0.60f);
    drawRect(groomDoor-90,384,180,35);
    setColor(0.55f,0.15f,0.32f);
    drawRectOutline(groomDoor-90,384,180,35,3);
    setColor(1,1,1);
    drawTextBold(groomDoor-80,402,"GROOMING SALON",0.72f);
    setColor(1.0f,0.85f,0.95f);
    drawText(groomDoor-52,388,"Press TAB -> Groom",0.65f);

    // ── CAT SHOP WINDOWS (show cats for sale/adoption) ─────────────────────
    // Place windows between doors along facade
    // Left section windows (between left edge and vet door)
    auto shopWindow=[&](float wx,float wy,int catIdx){
        // Window frame
        setColor(0.62f,0.86f,1.0f);
        drawRect(wx,wy,230,220);
        setColor(0.38f,0.20f,0.08f);
        drawRectOutline(wx,wy,230,220,6);
        drawRect(wx+112,wy,5,220);
        drawRect(wx,wy+108,230,5);
        // Reflection
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        setColor4(1,1,1,0.10f);
        drawRect(wx+6,wy+6,26,208);
        glDisable(GL_BLEND);

        bool adopted=catAdopted[catIdx];

        // Draw cat image ALWAYS (show cat in window when browsing)
        drawCat(wx+115, wy+110, cats[catIdx], 0.78f, catIdx==shopWindowCat);

        // Adopted overlay
        if(adopted){
            glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
            setColor4(0.08f,0.30f,0.08f,0.35f);
            drawRect(wx,wy,230,220);
            glDisable(GL_BLEND);
            setColor(0.15f,0.85f,0.25f);
            drawTextBold(wx+45,wy+20,"ADOPTED",0.82f);
        }

        // Price / sell tag at top
        setColor(adopted?0.82f:1, adopted?0.95f:0.95f, adopted?0.72f:0.72f);
        drawRect(wx,wy-30,230,30);
        setColor(0.38f,0.12f,0.06f);
        drawRectOutline(wx,wy-30,230,30,2);

        char ptag[80];
        if(!adopted){
            snprintf(ptag,80,"%s (%s)  Unlock: Lv%d / Care %d", cats[catIdx].name, cats[catIdx].breed, cats[catIdx].unlockLevel, cats[catIdx].careRequirement);
        } else {
            snprintf(ptag,80,"%s (%s)  ADOPTED", cats[catIdx].name, cats[catIdx].breed);
        }
        setColor(adopted?0.1f:0.65f, adopted?0.50f:0.05f, adopted?0.1f:0.12f);
        drawText(wx+6,wy-12,ptag,0.60f);

        // Highlight selected window
        if(catIdx==shopWindowCat){
            setColor(0.95f,0.85f,0.10f);
            glLineWidth(3);
            drawRectOutline(wx-2,wy-32,234,255,3);
            glLineWidth(1);
        }
    };

    // Position windows: 5 left of vet door, 5 right of groom door area, arranged across facade
    // We'll place 10 windows total, 5 per side (skip door areas)
    float wStartLeft=120, wStartRight=groomDoor+80;
    float ww=240;
    int wc=0;
    // Left group (cats 0-4): between left edge and vet area
    for(int wi=0;wi<5&&wc<MAX_CATS;wi++,wc++){
        float wwx=wStartLeft+wi*220;
        if(wwx+230>vetDoor-80) break;
        shopWindow(wwx,310,wc);
    }
    // Right group (cats 5-9): between groom area and right edge
    for(int wi=0;wc<MAX_CATS;wi++,wc++){
        float wwx=wStartRight+wi*220;
        if(wwx+230>WORLD_W-130) break;
        shopWindow(wwx,310,wc);
    }

    // ── BUY/SELL INFO PANEL (center below doors) ──────────────────────────
    float panelX=WORLD_W/2-220, panelY=180;
    setColor(0.10f,0.06f,0.04f);
    drawRect(panelX,panelY,440,115);
    setColor(0.88f,0.68f,0.28f);
    drawRectOutline(panelX,panelY,440,115,2);
    setColor(1,0.85f,0.4f);
    drawTextBold(panelX+92,panelY+100,"ADOPTION CENTER",1.0f);
    setColor(1,0.92f,0.78f);
    Cat& sc2=cats[shopWindowCat];
    char info1[80], info2[80], info3[80];
    snprintf(info1,80,"Selected: %s (%s)  Lv%d", sc2.name, sc2.breed, sc2.level);
    if(!catAdopted[shopWindowCat])
        snprintf(info2,80,"B = Adopt when Lv%d and Care %d are reached",sc2.unlockLevel,sc2.careRequirement);
    else
        snprintf(info2,80,"Adopted companion - friendship and care continue");
    snprintf(info3,80,"N = Next Cat   K = Previous Cat");
    drawText(panelX+12,panelY+80,info1,0.70f);
    drawText(panelX+12,panelY+58,info2,0.70f);
    drawText(panelX+12,panelY+36,info3,0.70f);
    setColor(0.7f,0.7f,0.8f);
    drawText(panelX+12,panelY+16,"TAB = Enter/Switch Rooms   V = Enter Shop",0.65f);

    // Flower boxes
    auto flowerBox=[&](float fx,float fy){ 
        setColor(0.42f,0.22f,0.08f); 
        drawRect(fx,fy,130,22); 
        for(int fi=0;fi<5;fi++){ 
            float ffx=fx+14+fi*22; 
            setColor(0.18f,0.68f,0.2f); 
            drawRect(ffx+5,fy+22,4,22); 
            float hue=fi*0.15f; 
            setColor(0.9f+hue*0.1f, 0.3f+hue*0.4f, 0.5f+hue*0.2f); 
            drawCircle(ffx+7,fy+46,10); 
            setColor(1,0.92f,0.2f); 
            drawCircle(ffx+7,fy+46,4); 
        } 
    }; 
    for(int wi=0;wi<7;wi++) flowerBox(120+wi*440,296); 

    // Street lamps
    auto lamp=[&](float lx,float ly){ 
        setColor(0.22f,0.20f,0.18f); 
        drawRect(lx,ly,14,190); 
        drawRect(lx-34,ly+162,48,13); 
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); 
        if(nightMode || dayTime<0.25f || dayTime>0.75f){ 
            setColor4(1,0.92f,0.55f,0.7f); 
            drawCircle(lx-27,ly+200,26); 
        } 
        glDisable(GL_BLEND); 
        setColor(0.82f,0.76f,0.18f); 
        drawCircle(lx-27,ly+200,11); 
    }; 
    for(int li=0;li<8;li++) lamp(li*400+60, 85); 

    // Walking people
    auto person=[&](float px,float py,float phase){ 
        float bx=px+50*sinf(globalTime*0.5f+phase); 
        setColor(0.35f,0.22f,0.55f); 
        drawRect(bx-7,py+30,14,42); 
        setColor(0.82f,0.62f,0.44f); 
        drawCircle(bx,py+66,14); 
        glLineWidth(3); 
        setColor(0.20f,0.14f,0.42f); 
        glBegin(GL_LINES); 
        glVertex2f(bx-4,py+30); 
        glVertex2f(bx-11+6*sinf(globalTime*2.5f+phase),py+5); 
        glEnd(); 
        glBegin(GL_LINES); 
        glVertex2f(bx+4,py+30); 
        glVertex2f(bx+11-6*sinf(globalTime*2.5f+phase),py+5); 
        glEnd(); 
        glLineWidth(1); 
    }; 
    person(250,105,0); person(700,108,1.2f); person(1400,103,2.1f); person(2100,107,0.8f); person(2700,104,1.6f);

    // Night overlay
    if(nightMode){ 
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); 
        setColor4(0.02f,0.02f,0.08f,0.55f); 
        drawRect(0,0,WORLD_W,WORLD_H); 
        glDisable(GL_BLEND); 
    } 
} 

// ───────────────────────────────────────────────────────────────────────────── 
//  Vet Room 
// ───────────────────────────────────────────────────────────────────────────── 
void drawVetRoom(){ 
    setColor(0.95f,0.98f,0.98f); 
    drawRect(0,200,WORLD_W,WORLD_H-200); 
    setColor(0.5f,0.75f,0.9f); 
    drawRect(0,196,WORLD_W,8); 

    for(int x=0;x<(int)WORLD_W;x+=50){ 
        for(int y=0;y<200;y+=50){ 
            if(((x/50)+(y/50))%2==0) setColor(0.88f,0.88f,0.90f); 
            else                      setColor(0.98f,0.98f,1.0f); 
            drawRect(x,y,50,50); 
        } 
    } 

    for(int ti=0;ti<6;ti++){ 
        float tx=80+ti*500; 
        setColor(0.82f,0.88f,0.90f); 
        drawRect(tx,200,200,25); 
        drawRect(tx+20,140,160,65); 
        setColor(0.98f,0.98f,0.98f); 
        drawRect(tx+20,200,160,8); 
        setColor(0.65f,0.72f,0.75f); 
        drawRect(tx+30,120,8,25); 
        drawRect(tx+162,120,8,25); 
    } 

    // Medical equipment
    setColor(0.75f,0.88f,0.85f); 
    drawRect(2900,300,120,200); 
    setColor(0.55f,0.72f,0.70f); 
    drawRectOutline(2900,300,120,200,2); 
    setColor(0.9f,0.35f,0.35f); 
    for(int mi=0;mi<3;mi++){ 
        drawRect(2915,315+mi*55,90,40); 
        setColor(0.95f,0.95f,0.95f); 
        drawText(2920,330+mi*55,"Medicine",0.65f); 
        setColor(0.9f,0.35f,0.35f); 
    } 

    // Red cross
    setColor(0.9f,0.15f,0.2f); 
    drawRect(WORLD_W/2-10,550,20,70); 
    drawRect(WORLD_W/2-35,575,70,20); 

    setColor(0.3f,0.55f,0.75f); 
    drawTextBold(WORLD_W/2-160,690,"PURRFECT VETERINARY CLINIC",1.2f); 
    setColor(0.4f,0.4f,0.5f); 
    drawText(WORLD_W/2-200,668,"Press M to give medicine • Press 1-0 to select cat",0.8f); 

    int tableIdx=0; 
    for(int i=0;i<MAX_CATS;i++){ 
        if(!catAdopted[i]) continue; 
        if(cats[i].health<0.5f && tableIdx<6){ 
            float tx=80+tableIdx*500; 
            drawCat(tx+100, 230, cats[i], 0.85f, i==selectedCat); 
            tableIdx++; 
        } 
    } 
    if(tableIdx==0){ 
        drawCat(550, 250, cats[selectedCat], 1.0f, true); 
        setColor(0.4f,0.6f,0.9f); 
        drawText(430,150,"All cats are healthy!",0.95f); 
    } 

    if(nightMode){ 
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); 
        setColor4(0.02f,0.02f,0.08f,0.40f); 
        drawRect(0,0,WORLD_W,WORLD_H); 
        glDisable(GL_BLEND); 
    } 
} 

// ───────────────────────────────────────────────────────────────────────────── 
//  Grooming Room 
// ───────────────────────────────────────────────────────────────────────────── 
void drawGroomRoom(){ 
    setColor(0.98f,0.90f,0.92f); 
    drawRect(0,200,WORLD_W,WORLD_H-200); 

    setColor(0.94f,0.84f,0.88f); 
    for(int px=30;px<(int)WORLD_W;px+=80){ 
        for(int py=230;py<(int)WORLD_H;py+=80){ 
            drawCircle(px,py,8); 
        } 
    } 

    for(int x=0;x<(int)WORLD_W;x+=45){ 
        for(int y=0;y<200;y+=45){ 
            if(((x/45)+(y/45))%2==0) setColor(0.92f,0.86f,0.88f); 
            else                      setColor(0.98f,0.96f,0.97f); 
            drawRect(x,y,45,45); 
        } 
    } 
    setColor(0.82f,0.68f,0.72f); 
    drawRect(0,196,WORLD_W,8); 

    for(int ti=0;ti<6;ti++){ 
        float tx=80+ti*500; 
        setColor(0.75f,0.55f,0.60f); 
        drawRect(tx,200,200,20); 
        drawRect(tx+25,145,150,60); 
        setColor(0.95f,0.78f,0.82f); 
        drawRect(tx+30,196,140,10); 
    } 

    for(int mi=0;mi<6;mi++){ 
        float mx=90+mi*500; 
        setColor(0.72f,0.55f,0.60f); 
        drawRect(mx,420,140,200); 
        setColor(0.82f,0.92f,0.95f); 
        drawRect(mx+8,430,124,182); 
        setColor(0.88f,0.65f,0.72f); 
        for(int dk=0;dk<6;dk++){ 
            drawCircle(mx+8+dk*23,422,6); 
        } 
    } 

    setColor(0.7f,0.3f,0.45f); 
    drawTextBold(WORLD_W/2-170,690,"PURRFECT GROOMING SALON",1.2f); 
    setColor(0.6f,0.3f,0.42f); 
    drawText(WORLD_W/2-210,668,"Press C to groom selected cat • Press 1-0 to select",0.82f); 

    int tableIdx=0; 
    for(int i=0;i<MAX_CATS;i++){ 
        if(!catAdopted[i]) continue; 
        if(cats[i].dirty>0.4f && tableIdx<6){ 
            float tx=80+tableIdx*500; 
            drawCat(tx+100, 238, cats[i], 0.88f, i==selectedCat); 
            tableIdx++; 
        } 
    } 
    if(tableIdx==0){ 
        drawCat(550,260, cats[selectedCat], 1.0f, true); 
        setColor(0.7f,0.3f,0.45f); 
        drawText(420,160,"All cats are squeaky clean!",0.95f); 
    } 

    if(nightMode){ 
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); 
        setColor4(0.05f,0.02f,0.06f,0.45f); 
        drawRect(0,0,WORLD_W,WORLD_H); 
        glDisable(GL_BLEND); 
    } 
} 

// ───────────────────────────────────────────────────────────────────────────── 
//  Trick Panel overlay
// ───────────────────────────────────────────────────────────────────────────── 
void drawTrickPanel(){
    Cat& sc=cats[selectedCat];
    float px=WIN_W/2-200, py=WIN_H/2-180;

    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    setColor4(0,0,0,0.6f);
    drawRect(0,0,WIN_W,WIN_H);
    glDisable(GL_BLEND);

    setColor(0.10f,0.05f,0.03f);
    drawRect(px,py,400,360);
    setColor(0.88f,0.68f,0.28f);
    drawRectOutline(px,py,400,360,2);

    setColor(1,0.85f,0.4f);
    char tbuf[64]; snprintf(tbuf,64,"%s's Tricks",sc.name);
    drawTextBold(px+90,py+340,tbuf,1.0f);

    setColor(0.7f,0.7f,0.7f);
    drawText(px+80,py+320,"Press A to close / T to teach",0.72f);

    // List known tricks
    for(int ti=0;ti<sc.trickCount;ti++){
        float ty=py+285-ti*42;
        TrickType t=sc.knownTricks[ti];
        setColor(0.18f,0.10f,0.04f);
        drawRect(px+15,ty-4,370,38);
        setColor(0.90f,0.75f,0.10f);
        drawCircle(px+38,ty+16,16);
        setColor(1,1,1);
        drawText(px+31,ty+13,"★",0.85f);
        setColor(1,0.88f,0.5f);
        drawTextBold(px+62,ty+22,trickNames[t],0.82f);
        // Demo button
        setColor(0.2f,0.55f,0.88f);
        drawRect(px+280,ty+2,90,24);
        setColor(1,1,1);
        char dbuf[32]; snprintf(dbuf,32,"Demo [%d]",ti+1);
        drawText(px+286,ty+15,dbuf,0.65f);
    }

    if(sc.trickCount==0){
        setColor(0.6f,0.6f,0.6f);
        drawText(px+100,py+180,"No tricks learned yet!",0.82f);
        drawText(px+80,py+155,"Press T to teach a trick",0.72f);
    }

    char prog[64]; snprintf(prog,64,"Tricks learned: %d / 8",sc.trickCount);
    setColor(0.75f,0.62f,0.30f);
    drawText(px+100,py+18,prog,0.80f);
}

// ───────────────────────────────────────────────────────────────────────────── 
//  HUD 
// ───────────────────────────────────────────────────────────────────────────── 
void drawStatusBar(float x,float y,const char* label,float value,float r,float g,float b){
    setColor(0.76f,0.82f,0.88f); drawText(x,y+4,label,0.67f);
    setColor(0.12f,0.16f,0.22f); drawRoundedRect(x+82,y-1,170,13,6,true);
    setColor(r,g,b); drawRoundedRect(x+82,y-1,170*clamp(value,0,1),13,6,true);
    char pct[8]; snprintf(pct,8,"%d%%",(int)(value*100)); setColor(0.92f,0.95f,1); drawText(x+258,y+4,pct,0.58f);
}
void drawHUD(){
    Cat& sc=cats[selectedCat];
    // top-left identity card
    drawPanel(14,WIN_H-126,350,110,0.86f);
    drawCat(53,WIN_H-72,sc,0.34f,false);
    setColor(0.94f,0.97f,1); char b[96]; snprintf(b,96,"%s",sc.name); drawTextBold(86,WIN_H-48,b,1.05f);
    setColor(0.58f,0.72f,0.84f); snprintf(b,96,"%s  |  %s",sc.breed, aiActionNames[sc.aiAction]); drawText(86,WIN_H-69,b,0.70f);
    snprintf(b,96,"Mood: %s   Cat Lv%d", sc.mood==MOOD_HAPPY?"Happy":sc.mood==MOOD_SLEEPING?"Sleeping":sc.mood==MOOD_PLAYING?"Playing":sc.mood==MOOD_SAD?"Sad":"Content",sc.level); drawText(86,WIN_H-89,b,0.68f);
    setColor(0.13f,0.18f,0.24f); drawRoundedRect(86,WIN_H-110,245,12,6,true); setColor(0.28f,0.76f,0.92f); drawRoundedRect(86,WIN_H-110,245*(sc.xp/100.0f),12,6,true); setColor(0.78f,0.88f,0.95f); snprintf(b,96,"XP %.0f / 100",sc.xp); drawText(176,WIN_H-99,b,0.58f);

    // left status panel
    drawPanel(14,WIN_H-345,300,204,0.84f);
    setColor(0.30f,0.72f,0.86f); drawRoundedRect(28,WIN_H-174,46,3,1.5f,true);
    setColor(0.88f,0.94f,1); drawTextBold(30,WIN_H-164,"STATUS",0.88f);
    drawStatusBar(30,WIN_H-190,"Health",sc.health,0.22f,0.78f,0.56f);
    drawStatusBar(30,WIN_H-216,"Hunger",1-sc.hunger,0.96f,0.56f,0.22f);
    drawStatusBar(30,WIN_H-242,"Energy",sc.energy,0.58f,0.48f,0.94f);
    drawStatusBar(30,WIN_H-268,"Clean",1-sc.dirty,0.30f,0.72f,0.92f);
    drawStatusBar(30,WIN_H-294,"Happy",sc.happy,0.96f,0.78f,0.22f);
    drawStatusBar(30,WIN_H-320,"Social",sc.social,0.92f,0.42f,0.68f);

    // top-right only clock and weather
    drawPanel(WIN_W-250,WIN_H-82,236,66,0.84f); int hour=(int)(dayTime*24)%24; int minute=(int)(dayTime*24*60)%60;
    setColor(0.92f,0.96f,1); snprintf(b,96,"%02d:%02d",hour,minute); drawTextBold(WIN_W-232,WIN_H-43,b,1.05f);
    setColor(0.58f,0.78f,0.90f); drawText(WIN_W-140,WIN_H-43,weatherNames[currentWeather],0.82f);

    // right information panel
    drawPanel(WIN_W-334,WIN_H-355,320,255,0.84f);
    setColor(0.82f,0.57f,0.30f); drawRoundedRect(WIN_W-316,WIN_H-134,58,3,1.5f,true);
    setColor(0.88f,0.94f,1); drawTextBold(WIN_W-316,WIN_H-124,"ACTIVITY & OBJECTIVES",0.86f);
    setColor(0.60f,0.76f,0.88f); drawText(WIN_W-316,WIN_H-151,"Current activity",0.64f); setColor(0.95f,0.97f,1); drawText(WIN_W-316,WIN_H-170,aiActionNames[sc.aiAction],0.75f);
    setColor(0.60f,0.76f,0.88f); drawText(WIN_W-316,WIN_H-195,"Current trick",0.64f); setColor(0.95f,0.97f,1); drawText(WIN_W-316,WIN_H-214,sc.performingTrick?trickNames[sc.currentTrick]:"None",0.75f);
    setColor(0.60f,0.76f,0.88f); drawText(WIN_W-316,WIN_H-239,"Daily quests",0.64f);
    for(int q=0;q<3;q++){ snprintf(b,96,"%s  %d/%d%s",quests[q].title,quests[q].progress,quests[q].goal,quests[q].completed?"  DONE":""); setColor(quests[q].completed?0.42f:0.86f,quests[q].completed?0.95f:0.88f,quests[q].completed?0.58f:0.92f); drawText(WIN_W-316,WIN_H-260-q*22,b,0.64f); }
    setColor(0.60f,0.76f,0.88f); snprintf(b,96,"Caretaker Lv%d  XP %.0f/100",playerLevel,playerXP); drawText(WIN_W-316,WIN_H-334,b,0.67f);

    // bottom controls and notifications
    drawPanel(14,12,WIN_W-28,58,0.86f); setColor(0.72f,0.84f,0.92f); drawText(28,48,"1-0 Select   F Feed   C Groom   P Play   M Heal   T Teach   S Sleep   TAB Room   A Achievements   H Diary   W Weather   B Adopt",0.66f);
    setColor(0.50f,0.68f,0.80f); drawText(28,27,"Arrow keys / drag: camera     Mouse wheel: zoom     D: day/night     U: music     I: sound",0.62f);

    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    int mi=0; for(auto &m:msgQueue){ if(mi>=3) break; float a=clamp(m.timer,0,1); float w=textWidth(m.text,0.72f)+28; float x=WIN_W/2-w/2; float y=82+mi*34; setColor4(0.05f,0.08f,0.12f,0.88f*a); drawRoundedRect(x,y,w,27,9,true); setColor4(m.r,m.g,m.b,a); drawTextBold(x+14,y+9,m.text,0.72f); mi++; }
    glDisable(GL_BLEND);
}

// ───────────────────────────────────────────────────────────────────────────── 
//  Achievements overlay 
// ───────────────────────────────────────────────────────────────────────────── 
void drawAchievementsPanel(){ 
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); 
    setColor4(0,0,0,0.7f); 
    drawRect(0,0,WIN_W,WIN_H); 
    glDisable(GL_BLEND); 

    float px=WIN_W/2-320, py=WIN_H/2-290; 
    setColor(0.12f,0.06f,0.04f); 
    drawRect(px,py,640,580); 
    setColor(0.88f,0.68f,0.28f); 
    drawRectOutline(px,py,640,580,3); 

    setColor(1,0.85f,0.45f); 
    drawTextBold(px+195,py+560,"ACHIEVEMENTS",1.25f); 
    setColor(0.7f,0.7f,0.7f); 
    drawText(px+205,py+538,"Press A to close",0.75f); 

    int unlocked=0; 
    for(int ai=0;ai<ACH_COUNT;ai++){ 
        if(achievements[ai].unlocked) unlocked++; 
        float ay=py+500-ai*42; 
        setColor(achievements[ai].unlocked?0.18f:0.12f, 
                 achievements[ai].unlocked?0.10f:0.06f, 
                 achievements[ai].unlocked?0.04f:0.03f); 
        drawRect(px+15,ay-4,610,38); 
        if(achievements[ai].unlocked){ 
            setColor(0.90f,0.75f,0.10f); 
            drawCircle(px+38,ay+16,16); 
            setColor(1,1,1); 
            drawText(px+31,ay+13,"★",0.85f); 
        } else { 
            setColor(0.35f,0.35f,0.35f); 
            drawCircle(px+38,ay+16,16,16,false); 
            setColor(0.5f,0.5f,0.5f); 
            drawText(px+33,ay+13,"?",0.85f); 
        } 
        setColor(achievements[ai].unlocked?1:0.5f, 
                 achievements[ai].unlocked?0.88f:0.5f, 
                 achievements[ai].unlocked?0.5f:0.5f); 
        drawTextBold(px+62,ay+22,achievements[ai].name,0.82f); 
        setColor(achievements[ai].unlocked?0.75f:0.38f, 
                 achievements[ai].unlocked?0.70f:0.38f, 
                 achievements[ai].unlocked?0.60f:0.38f); 
        drawText(px+62,ay+6,achievements[ai].desc,0.68f); 
    } 

    char pbuf[48]; snprintf(pbuf,48,"%d / %d Unlocked",unlocked,ACH_COUNT); 
    setColor(0.75f,0.62f,0.30f); 
    drawText(px+230,py+12,pbuf,0.82f); 
} 

// ───────────────────────────────────────────────────────────────────────────── 
//  Particle draw 
// ───────────────────────────────────────────────────────────────────────────── 
void drawParticles(){ 
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); 
    for(auto& p:particles){ 
        float alpha=p.life/p.maxLife; 
        setColor4(p.r,p.g,p.b,alpha); 
        if(p.isStar){ 
            for(int si=0;si<4;si++){ 
                float a=(float)si*PI/4; 
                glLineWidth(1.5f); 
                glBegin(GL_LINES); 
                glVertex2f(p.x,p.y); 
                glVertex2f(p.x+cosf(a)*p.size*alpha, p.y+sinf(a)*p.size*alpha); 
                glEnd(); 
                glLineWidth(1); 
            } 
        } else { 
            drawCircle(p.x,p.y,p.size*alpha,6); 
        } 
    } 
    glDisable(GL_BLEND); 
} 

// ───────────────────────────────────────────────────────────────────────────── 
//  Achievement checks 
// ───────────────────────────────────────────────────────────────────────────── 
void checkAchievements(){ 
    for(int i=0;i<MAX_CATS;i++){ 
        if(cats[i].fed10 && !achievements[0].unlocked){ 
            achievements[0].unlocked=true; 
            showMsg("Achievement: First Feed!",0.9f,0.75f,0.1f,5); 
        } 
    } 
    if(groomCount>=5 && !achievements[1].unlocked){ 
        achievements[1].unlocked=true; 
        showMsg("Achievement: Purr-fectionist!",0.9f,0.75f,0.1f,5); 
    } 
    if(healCount>=3 && !achievements[2].unlocked){ 
        achievements[2].unlocked=true; 
        showMsg("Achievement: Doctor Meow!",0.9f,0.75f,0.1f,5); 
    } 
    for(int i=0;i<MAX_CATS;i++){ 
        if(cats[i].happy>=0.99f && !achievements[3].unlocked){ 
            achievements[3].unlocked=true; 
            showMsg("Achievement: Best Friend!",0.9f,0.75f,0.1f,5); 
        } 
    } 
    if(playerLevel>=5 && !achievements[4].unlocked){ achievements[4].unlocked=true; showMsg("Achievement: Rising Caretaker!",0.9f,0.75f,0.1f,5); }
    for(int i=0;i<MAX_CATS;i++){ 
        if(cats[i].level>=5 && !achievements[5].unlocked){ 
            achievements[5].unlocked=true; 
            showMsg("Achievement: Cat Whisperer!",0.9f,0.75f,0.1f,5); 
        } 
    } 
    if(nightMode && !achievements[6].unlocked){ 
        achievements[6].unlocked=true; 
        showMsg("Achievement: Night Shift!",0.9f,0.75f,0.1f,5); 
    } 
    bool allPlayed=true; 
    for(int i=0;i<MAX_CATS;i++) if(catAdopted[i]&&!playedAll[i]) allPlayed=false; 
    if(allPlayed && !achievements[7].unlocked){ 
        achievements[7].unlocked=true; 
        showMsg("Achievement: Playful!",0.9f,0.75f,0.1f,5); 
    } 
    bool allAdopted=true; 
    for(int i=0;i<MAX_CATS;i++) if(!catAdopted[i]) allAdopted=false; 
    if(allAdopted && !achievements[8].unlocked){ 
        achievements[8].unlocked=true; 
        showMsg("Achievement: Collector!",0.9f,0.75f,0.1f,5); 
    } 
    if(zenTimer>=30.0f && !achievements[9].unlocked){ 
        achievements[9].unlocked=true; 
        showMsg("Achievement: Zen Master!",0.9f,0.75f,0.1f,5); 
    }
    // Trick Master
    for(int i=0;i<MAX_CATS;i++) if(cats[i].trickCount>=5 && !achievements[10].unlocked){ achievements[10].unlocked=true; showMsg("Achievement: Trick Master!",0.9f,0.75f,0.1f,5); }
    for(int i=0;i<MAX_CATS;i++) for(int j=i+1;j<MAX_CATS;j++) if(cats[i].friendship[j]>=80 && !achievements[11].unlocked){ achievements[11].unlocked=true; showMsg("Achievement: Friendship Circle!",0.9f,0.75f,0.1f,5); }
} 

// ───────────────────────────────────────────────────────────────────────────── 
//  Display callback
// ───────────────────────────────────────────────────────────────────────────── 
void display(){ 
    glClearColor(0.08f,0.05f,0.04f,1); 
    glClear(GL_COLOR_BUFFER_BIT); 

    glMatrixMode(GL_PROJECTION); 
    glLoadIdentity(); 

    if(currentRoom==ROOM_INSIDE || currentRoom==ROOM_OUTSIDE){ 
        float cx=clamp(camX,0,WORLD_W-WIN_W/camZoom); 
        float cy=clamp(camY,0,WORLD_H-WIN_H/camZoom); 
        gluOrtho2D(cx, cx+WIN_W/camZoom, cy, cy+WIN_H/camZoom); 
    } else { 
        float cx=clamp(camX,0,WORLD_W-WIN_W/camZoom); 
        gluOrtho2D(cx, cx+WIN_W/camZoom, 0, WIN_H/camZoom); 
    } 
    glMatrixMode(GL_MODELVIEW); 
    glLoadIdentity(); 

    switch(currentRoom){ 
    case ROOM_INSIDE:  drawInsideShop();  break; 
    case ROOM_OUTSIDE: drawOutsideShop(); break; 
    case ROOM_VET:     drawVetRoom();     break; 
    case ROOM_GROOM:   drawGroomRoom();   break; 
    } 

    // HUD in screen space
    glMatrixMode(GL_PROJECTION); 
    glLoadIdentity(); 
    gluOrtho2D(0,WIN_W,0,WIN_H); 
    glMatrixMode(GL_MODELVIEW); 
    glLoadIdentity(); 

    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); 
    for(auto& p:particles){ 
        float alpha=p.life/p.maxLife; 
        setColor4(p.r,p.g,p.b,alpha); 
        float sx=p.x-camX, sy=p.y-camY; 
        drawCircle(sx,sy,p.size*alpha,6); 
    } 
    glDisable(GL_BLEND); 

    drawWeatherOverlay();
    drawHUD(); 
    if(showAchievements) drawAchievementsPanel(); 
    if(showTrickPanel && !showAchievements) drawTrickPanel();
    if(showDiary) drawDiaryPanel();

    glutSwapBuffers(); 
} 

// ───────────────────────────────────────────────────────────────────────────── 
//  Update / simulation 
// ───────────────────────────────────────────────────────────────────────────── 
void updateCatAI(Cat& c, float dt){ 
    c.aiTimer-=dt;
    if(c.aiTimer<=0 && !c.eating && !c.grooming && !c.performingTrick){
        c.aiTimer=5.0f+(rand()%700)/100.0f; c.aiAction=rand()%7; c.interactionTarget=-1;
        if(currentWeather==WEATHER_RAIN||currentWeather==WEATHER_SNOW||currentWeather==WEATHER_FOG) c.aiAction=(rand()%2)?AI_FURNITURE:AI_SLEEP_TOGETHER;
        if(c.aiAction==AI_TOY){ float toys[]={270,820,1380,1920,2480}; c.targetX=toys[rand()%5]; c.targetY=275; c.playing=true; c.actTimer=3; }
        else if(c.aiAction==AI_BUTTERFLY){ c.targetX=clamp(c.wx+(rand()%700-350),100.0f,WORLD_W-100); c.targetY=330+rand()%100; c.playing=true; c.actTimer=3; }
        else if(c.aiAction==AI_FURNITURE){ float furn[]={75,390,930,1550,2350,2950}; c.targetX=furn[rand()%6]; c.targetY=280; }
        else if(c.aiAction==AI_SLEEP_TOGETHER||c.aiAction==AI_GROOM_FRIEND){ int best=-1; for(int j=0;j<MAX_CATS;j++) if(catAdopted[j] && &cats[j]!=&c){best=j;break;} if(best>=0){ c.interactionTarget=best; c.targetX=cats[best].wx+35; c.targetY=cats[best].wy; if(c.aiAction==AI_SLEEP_TOGETHER) c.sleeping=true; else {c.grooming=true;c.actTimer=3; cats[best].friendship[&c-cats]=std::min(100,cats[best].friendship[&c-cats]+2); c.friendship[best]=std::min(100,c.friendship[best]+2); quests[1].progress=std::min(quests[1].goal,quests[1].progress+1);} } }
        else { c.targetX=clamp(c.wx+(rand()%500-250),100.0f,WORLD_W-100); c.targetY=clamp(c.wy+(rand()%120-60),240.0f,390.0f); }
        c.moving=!c.sleeping;
    }
    c.walkTimer-=dt; 
    if(c.moving && !c.sleeping){ 
        float dx=c.targetX-c.wx, dy=c.targetY-c.wy; 
        float d=sqrtf(dx*dx+dy*dy); 
        if(d<5){ c.moving=false; } 
        else { 
            c.wx+=dx/d*c.moveSpeed*dt; 
            c.wy+=dy/d*c.moveSpeed*dt; 
        } 
    } 

    c.stretchTimer-=dt; 
    if(c.stretchTimer<0 && !c.sleeping){ 
        c.stretchTimer=8+6*(float)rand()/RAND_MAX; 
        c.stretching=true; 
        c.actTimer=1.0f; 
    } 

    c.tailAngle+=c.tailDir*55*dt; 
    float wag=(c.happy>0.6f)?45.0f:25.0f; 
    if(c.tailAngle>wag)  c.tailDir=-1; 
    if(c.tailAngle<-10)  c.tailDir= 1; 
    c.tailWobble=8*sinf(globalTime*4+c.wx*0.01f); 

    c.breathe+=dt*(c.sleeping?1.5f:3.0f); 

    c.blinkTimer+=dt; 
    if(c.blinkTimer>3.2f){ c.blinking=true; } 
    if(c.blinkTimer>3.45f){ c.blinking=false; c.blinkTimer=0; } 

    c.pawAnim=(c.moving?6.0f:2.5f)*sinf(globalTime*3+c.wx*0.01f); 

    if(c.actTimer>0){ 
        c.actTimer-=dt; 
        if(c.actTimer<=0){ 
            c.eating=false; c.grooming=false; c.playing=false; 
            c.teaching=false; c.stretching=false; 
        } 
    }

    // Trick timer
    if(c.performingTrick){
        c.trickTimer-=dt;
        if(c.trickTimer<=0){
            c.performingTrick=false;
            c.currentTrick=TRICK_NONE;
        }
    }

    c.moodTimer-=dt; 
    if(c.moodTimer<0){ 
        c.moodTimer=2.0f; 
        if(c.sleeping)           c.mood=MOOD_SLEEPING; 
        else if(c.health<0.3f)   c.mood=MOOD_SICK; 
        else if(c.happy<0.3f)    c.mood=MOOD_SAD; 
        else if(c.happy>0.75f)   c.mood=MOOD_HAPPY; 
        else if(c.playing)       c.mood=MOOD_PLAYING; 
        else if(c.eating)        c.mood=MOOD_EATING; 
        else if(c.grooming)      c.mood=MOOD_GROOMING; 
        else                     c.mood=MOOD_CONTENT; 
    } 

    c.sick=(c.health<0.35f); 

    c.hunger=clamp(c.hunger+0.0008f*dt*(1.0f+c.playfulness*0.5f),0,1); 
    c.dirty =clamp(c.dirty +0.0005f*dt*(1.0f-c.independence*0.3f),0,1); 
    c.energy=clamp(c.energy-(c.playing?0.002f:0.0003f)*dt,0,1); 
    c.social=clamp(c.social-0.0004f*dt,0,1); 

    if(c.hunger>0.7f) c.happy=clamp(c.happy-0.003f*dt,0,1); 
    if(c.dirty >0.7f) c.happy=clamp(c.happy-0.001f*dt,0,1); 
    if(c.health<0.4f) c.happy=clamp(c.happy-0.002f*dt,0,1); 
    if(c.energy<0.2f) c.happy=clamp(c.happy-0.001f*dt,0,1); 

    if(c.sleeping) c.energy=clamp(c.energy+0.005f*dt,0,1);
    if(currentWeather==WEATHER_SUNNY){ c.happy=clamp(c.happy+0.00025f*dt,0,1); }
    if(currentWeather==WEATHER_RAIN){ c.energy=clamp(c.energy-0.00025f*dt,0,1); if(c.playfulness>0.75f)c.happy=clamp(c.happy-0.0002f*dt,0,1); }
    if(currentWeather==WEATHER_SNOW){ c.happy=clamp(c.happy+(c.playfulness-0.5f)*0.0004f*dt,0,1); }
    if(currentWeather==WEATHER_FOG){ c.curiosity=clamp(c.curiosity+0.0001f*dt,0,1); }

    if(!c.sleeping) c.xp=clamp(c.xp+0.02f*dt,0,100); 
    if(c.xp>=100){ 
        c.xp=0; c.level++; 
        char buf2[64]; snprintf(buf2,64,"%s leveled up to Lv%d!",c.name,c.level); 
        showMsg(buf2,0.9f,0.85f,0.1f,4.0f); 
        spawnParticles(c.wx,c.wy,0.9f,0.85f,0.1f,20,100,true); 
    } 

    if((int)(globalTime*0.5f) != (int)((globalTime-dt)*0.5f)){ 
        c.happyHistory.push_back(c.happy); 
        if(c.happyHistory.size()>30) c.happyHistory.pop_front(); 
    } 

    bool allGood=true; 
    for(int i=0;i<MAX_CATS;i++){ 
        if(!catAdopted[i]) continue; 
        if(cats[i].hunger>0.5f||cats[i].dirty>0.5f||cats[i].health<0.5f||cats[i].happy<0.5f) 
            allGood=false; 
    } 
    zenTimer = allGood ? zenTimer+dt : 0; 
} 

void update(int){ 
    float dt=1.0f/60.0f; 
    globalTime+=dt; 
    dayTime=fmodf(dayTime+daySpeed*dt,1.0f);
    weatherTimer-=dt; weatherIntensity=lerp(weatherIntensity,1.0f,dt*0.5f); if(weatherTimer<=0) changeWeather();
    if(smoothCamera){ camX=lerp(camX,targetCamX,dt*4.0f); camY=lerp(camY,targetCamY,dt*4.0f); camZoom=lerp(camZoom,targetCamZoom,dt*4.0f); }

    for(auto& m:msgQueue) m.timer-=dt; 
    msgQueue.erase(std::remove_if(msgQueue.begin(),msgQueue.end(), 
        [](const Message& m){return m.timer<=0;}),msgQueue.end()); 

    for(auto& p:particles){ 
        p.x+=p.vx*dt; p.y+=p.vy*dt; 
        p.vy-=120*dt; 
        p.life-=dt*0.7f; 
    } 
    particles.erase(std::remove_if(particles.begin(),particles.end(), 
        [](const Particle& p){return p.life<=0;}),particles.end()); 

    for(int i=0;i<MAX_CATS;i++){ 
        if(catAdopted[i]) updateCatAI(cats[i],dt); 
    } 
checkAchievements(); 
    glutPostRedisplay(); 
    glutTimerFunc(16,update,0); 
} 

// ───────────────────────────────────────────────────────────────────────────── 
//  Input 
// ───────────────────────────────────────────────────────────────────────────── 

// Teach a random trick to selected cat
void teachTrick(int catIdx){
    Cat& c=cats[catIdx];
    if(c.trickCount>=8){
        char b[64]; snprintf(b,64,"%s knows all tricks!",c.name);
        showMsg(b,0.9f,0.85f,0.5f);
        return;
    }
    // Find a trick they don't know
    TrickType available[TRICK_COUNT];
    int avCount=0;
    for(int ti=1;ti<TRICK_COUNT;ti++){
        bool known=false;
        for(int ki=0;ki<c.trickCount;ki++)
            if(c.knownTricks[ki]==(TrickType)ti) known=true;
        if(!known) available[avCount++]=(TrickType)ti;
    }
    if(avCount==0) return;
    TrickType newTrick=available[rand()%avCount];
    c.knownTricks[c.trickCount++]=newTrick;
    c.xp=clamp(c.xp+15,0,100);
    c.happy=clamp(c.happy+0.1f,0,1);
    c.teaching=true; c.actTimer=3.0f;
    // Perform trick IMMEDIATELY
    c.currentTrick=newTrick;
    c.trickTimer=4.0f;
    c.performingTrick=true;
    spawnParticles(c.wx,c.wy+20,0.5f,0.5f,0.9f,15,60,true);
    spawnHearts(c.wx,c.wy+40,4);
    char b[80]; snprintf(b,80,"%s learned: %s! Watch them perform!",c.name,trickNames[newTrick]);
    showMsg(b,0.5f,0.8f,1.0f,4.0f);
}

void keyboard(unsigned char key,int,int){ 
    Cat& sc=cats[selectedCat]; 
    switch(key){ 
    case 27: exit(0); 
    case '\t':
        currentRoom=(RoomView)(((int)currentRoom+1)%ROOM_COUNT); 
        showMsg(currentRoom==ROOM_INSIDE?"Entered Cat Room": 
                currentRoom==ROOM_OUTSIDE?"Outside the Shop": 
                currentRoom==ROOM_VET?"Entered Vet Clinic":"Entered Grooming Salon"); 
        break; 
    case 'v': case 'V': 
        currentRoom=(currentRoom==ROOM_INSIDE)?ROOM_OUTSIDE:ROOM_INSIDE; 
        showMsg(currentRoom==ROOM_INSIDE?"Entered the shop!":"Outside – looking at kitties!"); 
        break; 

    // Cat selection 1-9, 0
    case '1': selectedCat=0; { char b[48]; snprintf(b,48,"Selected: %s (%s)",cats[0].name,cats[0].breed); showMsg(b); } break;
    case '2': selectedCat=1; { char b[48]; snprintf(b,48,"Selected: %s (%s)",cats[1].name,cats[1].breed); showMsg(b); } break;
    case '3': selectedCat=2; { char b[48]; snprintf(b,48,"Selected: %s (%s)",cats[2].name,cats[2].breed); showMsg(b); } break;
    case '4': selectedCat=3; { char b[48]; snprintf(b,48,"Selected: %s (%s)",cats[3].name,cats[3].breed); showMsg(b); } break;
    case '5': selectedCat=4;
        if(!catAdopted[4]) showMsg("Mochi not adopted! Go outside & press B");
        else { char b[48]; snprintf(b,48,"Selected: %s (%s)",cats[4].name,cats[4].breed); showMsg(b); } break;
    case '6': selectedCat=5;
        if(!catAdopted[5]) showMsg("Patches not adopted! Go outside & press B");
        else { char b[48]; snprintf(b,48,"Selected: %s (%s)",cats[5].name,cats[5].breed); showMsg(b); } break;
    case '7': selectedCat=6;
        if(!catAdopted[6]) showMsg("Tiger not adopted! Go outside & press B");
        else { char b[48]; snprintf(b,48,"Selected: %s (%s)",cats[6].name,cats[6].breed); showMsg(b); } break;
    case '8': selectedCat=7;
        if(!catAdopted[7]) showMsg("Snowball not adopted! Go outside & press B");
        else { char b[48]; snprintf(b,48,"Selected: %s (%s)",cats[7].name,cats[7].breed); showMsg(b); } break;
    case '9': selectedCat=8;
        if(!catAdopted[8]) showMsg("Cleo not adopted! Go outside & press B");
        else { char b[48]; snprintf(b,48,"Selected: %s (%s)",cats[8].name,cats[8].breed); showMsg(b); } break;
    case '0': selectedCat=9;
        if(!catAdopted[9]) showMsg("Ginger not adopted! Go outside & press B");
        else { char b[48]; snprintf(b,48,"Selected: %s (%s)",cats[9].name,cats[9].breed); showMsg(b); } break;

    case 'f': case 'F': 
        if(currentRoom==ROOM_OUTSIDE){ showMsg("Go inside to feed cats!"); break; } 
        sc.hunger=clamp(sc.hunger-0.5f,0,1); 
        sc.happy =clamp(sc.happy +0.15f,0,1); 
        sc.eating=true; sc.actTimer=2.5f; 
        sc.fed10=true; 
        spawnParticles(sc.wx,sc.wy-50, 0.85f,0.45f,0.1f,15); 
        { char b[64]; snprintf(b,64,"Fed %s – nom nom!",sc.name); showMsg(b); } 
        achievements[0].unlocked=true; recordCare("Fed a cat"); 
        break; 

    case 'c': case 'C': 
        if(currentRoom==ROOM_OUTSIDE){ showMsg("Go inside to groom cats!"); break; } 
        sc.dirty =clamp(sc.dirty -0.65f,0,1); 
        sc.happy =clamp(sc.happy +0.12f,0,1); 
        sc.grooming=true; sc.actTimer=3.0f; 
        groomCount++; 
        spawnParticles(sc.wx,sc.wy+10, 0.9f,0.9f,0.2f,18,60,true); 
        { char b[64]; snprintf(b,64,"Groomed %s - sparkly clean!",sc.name); showMsg(b); } recordCare("Groomed a cat");
        break; 

    case 'p': case 'P': 
        if(currentRoom==ROOM_OUTSIDE){ showMsg("Go inside to play with cats!"); break; } 
        if(sc.energy<0.1f){ showMsg("Cat is too tired to play!",1,0.4f,0.2f); break; } 
        sc.happy  =clamp(sc.happy  +0.25f,0,1); 
        sc.social =clamp(sc.social +0.20f,0,1); 
        sc.energy =clamp(sc.energy -0.15f,0,1); 
        sc.playing=true; sc.actTimer=3.0f; 
        sc.xp=clamp(sc.xp+5,0,100); 
        playedAll[selectedCat]=true; 
        spawnHearts(sc.wx,sc.wy+30); 
        spawnParticles(sc.wx+50,sc.wy, 0.9f,0.2f,0.6f,20); 
        { char b[64]; snprintf(b,64,"%s loves playing!",sc.name); showMsg(b); } recordCare("Played with a cat",2);
        break; 

    case 'm': case 'M': 
        if(currentRoom==ROOM_OUTSIDE){ showMsg("Go to Vet room to give medicine!"); break; } 

        sc.health=clamp(sc.health+0.45f,0,1); 
        sc.happy =clamp(sc.happy -0.05f,0,1); 
        healCount++; 
        spawnParticles(sc.wx,sc.wy, 0.2f,0.85f,0.9f,12,50,true); 
        { char b2[80]; snprintf(b2,80,"Gave medicine to %s. Health+",sc.name); showMsg(b2); } recordCare("Healed a cat");
        break; 

    case 't': case 'T': 
        if(currentRoom==ROOM_OUTSIDE){ showMsg("Go inside to teach tricks!"); break; }
        if(!catAdopted[selectedCat]){ showMsg("Adopt this cat first!",1,0.4f,0.2f); break; }
        teachTrick(selectedCat);
        break; 

    case 's': case 'S': 
        sc.sleeping=!sc.sleeping; 
        if(sc.sleeping){ 
            sc.eating=sc.grooming=sc.playing=false; 
            sc.actTimer=0; 
            { char b[64]; snprintf(b,64,"%s is now sleeping... zz",sc.name); showMsg(b); } 
        } else { 
            sc.energy=clamp(sc.energy+0.2f,0,1); 
            { char b[64]; snprintf(b,64,"%s woke up! (+energy)",sc.name); showMsg(b); } 
        } 
        break; 

    // Progression-based adoption
    case 'b': case 'B':
        if(currentRoom!=ROOM_OUTSIDE){ showMsg("Go outside to adopt cats!"); break; }
        {
            int ci=shopWindowCat;
            if(catAdopted[ci]){ showMsg("This cat already has a home with you!"); break; }
            if(!canAdopt(ci)){ char z[100]; snprintf(z,100,"Locked: need caretaker Lv%d and %d care actions",cats[ci].unlockLevel,cats[ci].careRequirement); showMsg(z,1,0.45f,0.3f,4); break; }
            catAdopted[ci]=true; selectedCat=ci; spawnParticles(WIN_W/2,WIN_H/2,1,0.85f,0.2f,30,120,true); spawnHearts(WIN_W/2,WIN_H/2+50);
            char z[90]; snprintf(z,90,"Adopted %s! Welcome to the family!",cats[ci].name); showMsg(z,0.5f,1,0.6f,5); gainProgress(30,z);
        }
        break;

    case 'n': case 'N': 
        shopWindowCat=(shopWindowCat+1)%MAX_CATS; 
        { char b[48]; snprintf(b,48,"Viewing: %s (%s)",cats[shopWindowCat].name,cats[shopWindowCat].breed); showMsg(b); } 
        break;

    case 'k': case 'K':
        shopWindowCat=(shopWindowCat+MAX_CATS-1)%MAX_CATS;
        { char b[48]; snprintf(b,48,"Viewing: %s (%s)",cats[shopWindowCat].name,cats[shopWindowCat].breed); showMsg(b); }
        break;

    case 'h': case 'H': showDiary=!showDiary; if(showDiary){showAchievements=false;showTrickPanel=false;} break;
    case 'w': case 'W': changeWeather(); break;
    case 'u': case 'U': musicOn=!musicOn; showMsg(musicOn?"Background music enabled":"Background music muted"); break;
    case 'i': case 'I': soundOn=!soundOn; showMsg(soundOn?"Ambient sounds enabled":"Ambient sounds muted"); break;

    case 'd': case 'D': 
        nightMode=!nightMode; 
        showMsg(nightMode?"Night mode – the shop is quiet...":"Good morning! A new day begins!", 
                nightMode?0.5f:1, nightMode?0.5f:0.88f, nightMode?0.8f:0.4f); 
        if(nightMode && !achievements[6].unlocked){ 
            achievements[6].unlocked=true; 
            showMsg("Achievement: Night Shift!",0.9f,0.75f,0.1f,5); 
        } 
        break; 

    case 'a': case 'A': 
        if(showTrickPanel){ showTrickPanel=false; break; }
        showAchievements=!showAchievements;
        if(showAchievements) showTrickPanel=false;
        break; 
    } 
} 

void specialKey(int key,int,int){ 
    float step=50; 
    switch(key){ 
    case GLUT_KEY_LEFT:  targetCamX-=step; break; 
    case GLUT_KEY_RIGHT: targetCamX+=step; break; 
    case GLUT_KEY_UP:    targetCamY+=step; break; 
    case GLUT_KEY_DOWN:  targetCamY-=step; break; 
    } 
    targetCamX=clamp(targetCamX,0,WORLD_W-WIN_W);
    targetCamY=clamp(targetCamY,0,WORLD_H-WIN_H); 
} 

void mouseButton(int button,int state,int mx,int my){ 
    if(button==GLUT_LEFT_BUTTON){ 
        if(state==GLUT_DOWN){ 
            dragging=true; 
            dragStartX=mx; dragStartY=my; 
            dragCamX=camX; dragCamY=camY; 

            float wx=mx/camZoom+camX; 
            float wy=(WIN_H-my)/camZoom+camY; 
            for(int i=0;i<MAX_CATS;i++){ 
                if(!catAdopted[i]) continue; 
                if(dist2(wx,wy,cats[i].wx,cats[i].wy)<70){ 
                    selectedCat=i; 
                    spawnHearts(cats[i].wx,cats[i].wy+50,4); 
                    char b[48]; snprintf(b,48,"Selected %s",cats[i].name); 
                    showMsg(b); 
                    break; 
                } 
            } 
        } 
        if(state==GLUT_UP) dragging=false; 
    } 
    if(button==3){ 
        targetCamZoom=clamp(targetCamZoom+0.08f,0.5f,2.5f); 
        showMsg("Zoomed in",0.7f,0.7f,0.9f,0.5f); 
    } 
    if(button==4){ 
        targetCamZoom=clamp(targetCamZoom-0.08f,0.5f,2.5f); 
        showMsg("Zoomed out",0.7f,0.7f,0.9f,0.5f); 
    } 
} 

void mouseMotion(int mx,int my){ 
    if(dragging){ 
        float dx=(mx-dragStartX)/camZoom; 
        float dy=(my-dragStartY)/camZoom; 
        camX=clamp(dragCamX-dx,0,WORLD_W-WIN_W/camZoom); 
        camY=clamp(dragCamY+dy,0,WORLD_H-WIN_H/camZoom); 
    } 
} 

// ───────────────────────────────────────────────────────────────────────────── 
//  Main 
// ───────────────────────────────────────────────────────────────────────────── 
int main(int argc,char** argv){ 
    srand((unsigned)time(0)); 
    initCats(); 

    glutInit(&argc,argv); 
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB); 
    glutInitWindowSize(WIN_W,WIN_H); 
    glutInitWindowPosition(80,40); 
    glutCreateWindow("Purrfect Virtual Cat Simulator - Progression Edition"); 

    glEnable(GL_LINE_SMOOTH); 
    glHint(GL_LINE_SMOOTH_HINT,GL_NICEST); 
    glEnable(GL_BLEND); 
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); 
    glDisable(GL_BLEND); 

    glutDisplayFunc(display); 
    glutKeyboardFunc(keyboard); 
    glutSpecialFunc(specialKey); 
    glutMouseFunc(mouseButton); 
    glutMotionFunc(mouseMotion); 
    glutTimerFunc(16,update,0); 

    showMsg("Welcome to Purrfect Cat Simulator - Progression Edition!",1,0.85f,0.3f,5.0f); addDiary("Simulation started"); 
    showMsg("Care for cats, level up, and unlock new adoptions.",0.7f,0.9f,1.0f,7.0f); 

    glutMainLoop(); 
    return 0; 
}