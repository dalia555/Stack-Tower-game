
#include <GL/freeglut.h>
#include <iostream>
#include <algorithm>
#include <vector>
#include <cstdlib>
#include <cmath>
#include <cstdio>

// =====================================
// WINDOW SETTINGS
// =====================================

const int WINDOW_WIDTH = 900;
const int WINDOW_HEIGHT = 700;

// =====================================
// GAME VARIABLES
// =====================================

float movingX = -3.0f;
float movingZ = 0.0f;

float movingSpeed = 0.04f;

int direction = 1;
int level = 1;
int score = 0;
int bestScore = 0;

bool movingOnX = true;
bool gameOver = false;
bool paused = false;

float movingWidth = 4.0f;
float movingDepth = 4.0f;
float blockHeight = 1.0f;
 


// =====================================
// PERFECT PLACEMENT
// =====================================

int combo = 0;
int perfectFlashFrames = 0;

const float PERFECT_TOLERANCE = 0.12f;
const float MAX_BLOCK_SIZE = 4.0f;
float placementLimit = 3.0f;

// =====================================
// CAMERA VARIABLES
// =====================================

float cameraY = 8.0f;
float targetCameraY = 8.0f;

float cameraDistance = 18.0f;
float targetCameraDistance = 18.0f;

float cameraSmoothness = 0.06f;

// =====================================
// TOWER STABILITY PHYSICS
// =====================================

bool towerUnstable = false;
bool towerCollapsing = false;

float towerTilt = 0.0f;
float towerAngularVelocity = 0.0f;
float towerAngularAcceleration = 0.0f;

float pivotX = 0.0f;
float pivotZ = 0.0f;

float gravity = 9.8f;

const float COLLAPSE_ANGLE = 35.0f;
int pivotLayer = -1;

float pivotY = 0.0f;

float towerTiltDirection = 1.0f;

// 0 = rotate around X axis
// 1 = rotate around Z axis
int tiltAxis = 0;
// =====================================
// BLOCK STRUCTURE
// =====================================


enum BlockType
{
    NORMAL,
    FRAGILE,
    BONUS,
    HEAVY
};
BlockType nextBlockType = NORMAL;
struct Block
{
    float x, y, z;

    float width;
    float height;
    float depth;

    float r, g, b;

    BlockType type;
};

// =====================================
// FRAGMENT STRUCTURE
// =====================================


 struct Fragment
{
    float x, y, z;

    float width;
    float height;
    float depth;

    float r, g, b;

    float velocityX;
    float velocityY;
    float velocityZ;

    float rotation;
    float rotationSpeed;

    bool active;
};


// =====================================
// GHOST RECORDING SYSTEM
// =====================================

struct GhostBlock
{
    float x, y, z;

    float width, height, depth;

    float offsetX;
    float offsetZ;
};

std::vector<GhostBlock> bestTower;
std::vector<GhostBlock> currentTowerRecord;

bool showGhost = true;


// =====================================
// GAME ARRAYS
// =====================================

std::vector<Block> tower;
std::vector<Fragment> fragments;
bool windActive = false;

float windForce = 0.0f;

float windTimer = 0.0f;
float windDurationTimer = 0.0f;

const float WIND_DURATION = 5.0f;
const float WIND_INTERVAL = 10.0f;
const float MAX_WIND_FORCE = 0.025f;

float windDirection = 1.0f;
int bonusScore = 0;

// =====================================
// FUNCTION DECLARATIONS
// =====================================

void display();
void checkTowerStability();
void updateTowerPhysics();
void updateFragments();
void updateCamera();
void dropBlock();
void drawHUD();
void initializeTower();
void chooseNextBlockType();
void drawBlock(
    float x, float y, float z,
    float width, float height, float depth,
    float r, float g, float b
);
void updateDifficulty();
void updateSpeed();
void drawTower();
void drawFragments();
void drawMovingBlock();
void drawGuideLines();
void saveBestScore();
void loadBestScore();
void getLayerColor(int layer, float& r, float& g, float& b);

// =====================================
// INITIALIZE OPENGL
// =====================================

void init()
{
    glClearColor(
        0.027f,
        0.075f,
        0.161f,
        1.0f
    );

    glEnable(GL_DEPTH_TEST);

    
glEnable(GL_LIGHTING);
glEnable(GL_LIGHT0);
glEnable(GL_COLOR_MATERIAL);
glEnable(GL_NORMALIZE);

glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);

GLfloat lightPosition[] = {
    -5.0f, 12.0f, 8.0f, 1.0f
};

GLfloat ambientLight[] = {
    0.20f, 0.20f, 0.25f, 1.0f
};

GLfloat diffuseLight[] = {
    0.85f, 0.85f, 0.85f, 1.0f
};

GLfloat specularLight[] = {
    0.35f, 0.35f, 0.35f, 1.0f
};

glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);
glLightfv(GL_LIGHT0, GL_AMBIENT, ambientLight);
glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuseLight);
glLightfv(GL_LIGHT0, GL_SPECULAR, specularLight);

glShadeModel(GL_SMOOTH);
glMatrixMode(GL_PROJECTION);
glLoadIdentity();

gluPerspective(
    45.0,
    (double)WINDOW_WIDTH / WINDOW_HEIGHT,
    0.1,
    500.0
);

glMatrixMode(GL_MODELVIEW);
}

// =====================================
// DRAW 3D BLOCK
// =====================================


void drawBlock(
    float x, float y, float z,
    float width, float height, float depth,
    float r, float g, float b
)
{
    glPushMatrix();

    glTranslatef(x, y, z);

    // Main block
    glEnable(GL_LIGHTING);
    glColor3f(r, g, b);

    glPushMatrix();
    glScalef(width, height, depth);
    glutSolidCube(1.0f);
    glPopMatrix();

    // Dark outline
    glDisable(GL_LIGHTING);
    glColor3f(
        r * 0.35f,
        g * 0.35f,
        b * 0.45f
    );

    glLineWidth(1.5f);
    glScalef(width, height, depth);
    glutWireCube(1.003f);
    glLineWidth(1.0f);

    glPopMatrix();

    glEnable(GL_LIGHTING);
}


// =====================================
// BLUE TO PINK GRADIENT
// =====================================




void getLayerColor(
    int layer,
    float& r,
    float& g,
    float& b
)
{
    // Blue (240°) to pink (330°)
    float t = std::min(layer / 20.0f, 1.0f);

    float h = 240.0f + t * 90.0f;

    // Keep colors vibrant and distinguishable
    float s = 0.90f;
    float v = 0.85f;

    float c = v * s;

    float x = c * (1.0f - std::fabs(
        std::fmod(h / 60.0f, 2.0f) - 1.0f
    ));

    float m = v - c;

    float rr = 0.0f;
    float gg = 0.0f;
    float bb = 0.0f;

    if (h < 60)
        rr = c, gg = x;
    else if (h < 120)
        rr = x, gg = c;
    else if (h < 180)
        gg = c, bb = x;
    else if (h < 240)
        gg = x, bb = c;
    else if (h < 300)
        rr = x, bb = c;
    else
        rr = c, bb = x;

    r = rr + m;
    g = gg + m;
    b = bb + m;
}


// =====================================
// INITIALIZE TOWER
// =====================================

void saveBestScore()
{
    if (score > bestScore)
    {
        bestScore = score;

        bestTower = currentTowerRecord;

        FILE* file = fopen("bestscore.txt", "w");

        if (file != NULL)
        {
            fprintf(file, "%d\n", bestScore);

            fprintf(file, "%d\n",
                (int)bestTower.size());

            for (const GhostBlock& b : bestTower)
            {
                
                    fprintf(file,
                          "%f %f %f %f %f %f %f %f\n",
                           b.x, b.y, b.z,
                           b.width, b.height, b.depth,
                           b.offsetX, b.offsetZ);
                }

            fclose(file);
        }
    }
}


void loadBestScore()
{
    FILE* file = fopen("bestscore.txt", "r");

    if (file != NULL)
    {
        int count = 0;

        fscanf(file, "%d", &bestScore);
        fscanf(file, "%d", &count);

        bestTower.clear();

        for (int i = 0; i < count; i++)
        {
            GhostBlock b;

            fscanf(file,
    "%f %f %f %f %f %f %f %f",
    &b.x, &b.y, &b.z,
    &b.width, &b.height, &b.depth,
    &b.offsetX, &b.offsetZ);

            bestTower.push_back(b);
        }

        fclose(file);
    }
}


void initializeTower()
{
    tower.clear();
    fragments.clear();

    tower.push_back({
    0.0f, 0.5f, 0.0f,
    4.0f, 1.0f, 4.0f,
    0.09f, 0.20f, 0.65f,
    NORMAL
});
   currentTowerRecord.clear();
   currentTowerRecord.push_back({
    0.0f, 0.5f, 0.0f,
    4.0f, 1.0f, 4.0f,
    0.0f, 0.0f
});
    level = 1;
    score = 0;
    bonusScore = 0;

    movingWidth = 4.0f;
    movingDepth = 4.0f;

    movingX = -3.0f;
    movingZ = 0.0f;

    movingOnX = true;
    direction = 1;

    movingSpeed = 0.04f;
    placementLimit = 3.0f;

    windActive = false;
windForce = 0.0f;
windTimer = 0.0f;
windDurationTimer = 0.0f;

    nextBlockType = NORMAL;
    chooseNextBlockType();

    gameOver = false;
    paused = false;

    combo = 0;
    perfectFlashFrames = 0;

    cameraY = 8.0f;
    targetCameraY = 8.0f;

    cameraDistance = 18.0f;
    targetCameraDistance = 18.0f;

    // =================================
    // RESET TOWER STABILITY PHYSICS
    // =================================

    towerUnstable = false;
    towerCollapsing = false;

    towerTilt = 0.0f;
    towerAngularVelocity = 0.0f;
    towerAngularAcceleration = 0.0f;

    pivotX = 0.0f;
    pivotY = 0.0f;
    pivotZ = 0.0f;

    pivotLayer = -1;

    towerTiltDirection = 1.0f;
    tiltAxis = 0;
}
void checkTowerStability()
{
    if (towerUnstable || tower.size() < 2)
        return;

    // Check every supporting layer
    for (int i = 0; i < (int)tower.size() - 1; i++)
    {
        
Block support = tower[i];

// Calculate the center of mass
// of all blocks ABOVE the supporting block

float totalMass = 0.0f;

float centerX = 0.0f;
float centerZ = 0.0f;


        // Calculate COM of all blocks above this layer
        for (int j = i + 1; j < (int)tower.size(); j++)
        {
            Block b = tower[j];

            // Volume-based mass
            float mass = b.width * b.height * b.depth;

             if (b.type == HEAVY)
               {
                  mass *= 2.0f;
                 }

            totalMass += mass;

            centerX += b.x * mass;
            centerZ += b.z * mass;
        }

        if (totalMass <= 0.0f)
            continue;

        centerX /= totalMass;
        centerZ /= totalMass;

        // Support boundaries
        float left = support.x - support.width / 2.0f;
        float right = support.x + support.width / 2.0f;

        float front = support.z - support.depth / 2.0f;
        float back = support.z + support.depth / 2.0f;

        float overflowX = 0.0f;
        float overflowZ = 0.0f;

        if (centerX < left)
            overflowX = left - centerX;

        else if (centerX > right)
            overflowX = centerX - right;

        if (centerZ < front)
            overflowZ = front - centerZ;

        else if (centerZ > back)
            overflowZ = centerZ - back;

        // Tower is stable on this layer
        if (overflowX <= 0.001f &&
            overflowZ <= 0.001f)
        {
            continue;
        }

        // Tower is unstable!
        towerUnstable = true;

        pivotLayer = i;

        pivotY = support.y + support.height / 2.0f;

        // Choose the direction with the larger
        // normalized overhang
        float normalizedX =
            overflowX / support.width;

        float normalizedZ =
            overflowZ / support.depth;

        if (normalizedX >= normalizedZ)
        {
            // Rotate around Z axis
            tiltAxis = 1;

            pivotX = (centerX > support.x)
                ? right : left;

            pivotZ = support.z;

            towerTiltDirection =
                (centerX > support.x) ? -1.0f : 1.0f;
        }
        else
        {
            // Rotate around X axis
            tiltAxis = 0;

            pivotZ = (centerZ > support.z)
                ? back : front;

            pivotX = support.x;

            towerTiltDirection =
                (centerZ > support.z) ? 1.0f : -1.0f;
        }

        towerAngularVelocity = 0.0f;

        towerCollapsing = false;

        break;
    }
} 
    
void updateWind()
{
    const float dt = 0.016f;

    if (gameOver || paused || towerUnstable)
    {
        windForce = 0.0f;
        windActive = false;
        return;
    }

    // Wait before activating wind
    if (!windActive)
    {
        windTimer += dt;

        if (windTimer >= WIND_INTERVAL)
        {
            windActive = true;
            windDurationTimer = 0.0f;

            windDirection = (rand() % 2 == 0)
                ? 1.0f : -1.0f;
        }
    }

    // Apply wind while active
    if (windActive)
    {
        windDurationTimer += dt;

        windForce =
            MAX_WIND_FORCE *
            std::sin(windDurationTimer * 3.0f);

        if (movingOnX)
        {
            movingX += windForce * windDirection;

            movingX = std::max(
                -placementLimit,
                std::min(movingX, placementLimit)
            );
        }
        else
        {
            movingZ += windForce * windDirection;

            movingZ = std::max(
                -placementLimit,
                std::min(movingZ, placementLimit)
            );
        }

        // Stop wind after its duration
        if (windDurationTimer >= WIND_DURATION)
        {
            windActive = false;

            windTimer = 0.0f;
            windDurationTimer = 0.0f;
            windForce = 0.0f;
        }
    }
}

void updateTowerPhysics()
{
    if (!towerUnstable)
        return;

    const float dt = 0.016f;

    // Continue rotating even after collapse starts
    float angleRadians =
        towerTilt * 3.14159f / 180.0f;

    // Angular acceleration increases as the tower tilts
    towerAngularAcceleration =
        20.0f + 80.0f * std::sin(angleRadians);

    towerAngularVelocity +=
        towerAngularAcceleration * dt;

    towerTilt += towerAngularVelocity * dt;

    // Start game over when the tower reaches
    // the collapse angle
    if (towerTilt >= COLLAPSE_ANGLE &&
        !towerCollapsing)
    {
        towerCollapsing = true;
        gameOver = true;

        saveBestScore();
    }

    // Continue the falling animation
    // until the tower has rotated completely
    if (towerTilt > 90.0f)
    {
        towerTilt = 90.0f;
    }
}

// =====================================
// UPDATE CAMERA
// =====================================

void updateCamera()
{
    if (!tower.empty())
    {
        // Follow the actual top of the tower
        targetCameraY =
            tower.back().y + 5.0f;

        // Zoom out as the tower grows
        targetCameraDistance =
            18.0f + tower.size() * 0.12f;
    }

    // Exponential smoothing
    const float dt = 0.016f;

    float alphaY = 1.0f - exp(-4.0f * dt);
    float alphaDistance = 1.0f - exp(-2.5f * dt);

    cameraY +=
        (targetCameraY - cameraY) * alphaY;

    cameraDistance +=
        (targetCameraDistance - cameraDistance)
        * alphaDistance;
}
void updateDifficulty()
{
    // Gradually shrink the movement range
    placementLimit = 3.0f - level * 0.025f;

    // Prevent the movement range from becoming too small
    placementLimit = std::max(1.0f, placementLimit);
}
void updateSpeed()
{
    float t = std::min(level / 50.0f, 1.0f);

    // Smooth difficulty progression
    float eased = t * t * (3.0f - 2.0f * t);

    movingSpeed = 0.04f + eased * 0.16f;
}

// =====================================
// DRAW TOWER
// =====================================


void drawTower()
{
    for (int i = 0; i < (int)tower.size(); i++)
    {
        const Block& block = tower[i];

        glPushMatrix();

        // Only rotate blocks above the pivot layer
        if (towerUnstable && i > pivotLayer)
        {
            glTranslatef(
                pivotX,
                pivotY,
                pivotZ
            );

            glRotatef(
                towerTilt * towerTiltDirection,
                (tiltAxis == 0) ? 1.0f : 0.0f,
                0.0f,
                (tiltAxis == 1) ? 1.0f : 0.0f
            );

            glTranslatef(
                -pivotX,
                -pivotY,
                -pivotZ
            );
        }

        drawBlock(
            block.x,
            block.y,
            block.z,
            block.width,
            block.height,
            block.depth,
            block.r,
            block.g,
            block.b
        );

        glPopMatrix();
    }
}


void drawGhostTower()
{
    if (!showGhost || bestTower.empty())
        return;

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(0.3f, 0.9f, 1.0f, 0.35f);

    glLineWidth(2.0f);

    float ghostX = bestTower[0].x;
    float ghostZ = bestTower[0].z;

    for (int i = 0; i < (int)bestTower.size(); i++)
    {
        const GhostBlock& b = bestTower[i];

        if (i > 0)
        {
            ghostX += b.offsetX;
            ghostZ += b.offsetZ;
        }

        glPushMatrix();

        glTranslatef(ghostX, b.y, ghostZ);

        glScalef(
            b.width,
            b.height,
            b.depth
        );

        glutWireCube(1.01f);

        glPopMatrix();
    }

    glLineWidth(1.0f);

    glDisable(GL_BLEND);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

// =====================================
// DRAW FRAGMENTS
// =====================================

void drawFragments()
{
    for (const Fragment& f : fragments)
    {
        if (!f.active)
            continue;

        glPushMatrix();

        glTranslatef(f.x, f.y, f.z);

        glRotatef(
            f.rotation,
            0.0f, 0.0f, 1.0f
        );

        glScalef(
            f.width,
            f.height,
            f.depth
        );

        glColor3f(f.r, f.g, f.b);

        glutSolidCube(1.0f);

        glPopMatrix();
    }
}

// =====================================
// DRAW MOVING YELLOW BLOCK
// =====================================

void drawMovingBlock()
{
    if (gameOver || towerUnstable)
    return;

    drawBlock(
        movingX,
        level + 0.5f,
        movingZ,
        movingWidth,
        blockHeight,
        movingDepth,
        (nextBlockType == FRAGILE) ? 1.0f :
(nextBlockType == BONUS) ? 0.2f :
(nextBlockType == HEAVY) ? 0.6f : 1.0f,

(nextBlockType == FRAGILE) ? 0.2f :
(nextBlockType == BONUS) ? 1.0f :
(nextBlockType == HEAVY) ? 0.6f : 0.85f,

(nextBlockType == FRAGILE) ? 0.2f :
(nextBlockType == BONUS) ? 0.3f :
(nextBlockType == HEAVY) ? 0.7f : 0.12f
    );

    
if (perfectFlashFrames > 0)
{
    glDisable(GL_LIGHTING);

    // Outer glow
    glPushMatrix();

    glTranslatef(
        movingX,
        level + 0.5f,
        movingZ
    );

    glScalef(
        movingWidth * 1.12f,
        blockHeight * 1.12f,
        movingDepth * 1.12f
    );

    glColor3f(1.0f, 0.75f, 0.2f);

    glLineWidth(5.0f);
    glutWireCube(1.0f);

    glPopMatrix();

    // Bright inner outline
    glPushMatrix();

    glTranslatef(
        movingX,
        level + 0.5f,
        movingZ
    );

    glScalef(
        movingWidth * 1.04f,
        blockHeight * 1.04f,
        movingDepth * 1.04f
    );

    glColor3f(1.0f, 1.0f, 0.7f);

    glLineWidth(2.0f);
    glutWireCube(1.0f);

    glPopMatrix();

    glLineWidth(1.0f);

    glEnable(GL_LIGHTING);
}
}

void drawMovementArrows()
{
    if (gameOver || towerUnstable)
        return;

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    glColor3f(1.0f, 0.85f, 0.2f);
    glLineWidth(3.0f);

    float y = level + 0.5f;

    glBegin(GL_LINES);

    if (movingOnX)
    {
        // Left arrow
        glVertex3f(movingX - 2.8f, y, movingZ);
        glVertex3f(movingX - 3.5f, y, movingZ);

        glVertex3f(movingX - 3.5f, y, movingZ);
        glVertex3f(movingX - 3.2f, y, movingZ + 0.25f);

        glVertex3f(movingX - 3.5f, y, movingZ);
        glVertex3f(movingX - 3.2f, y, movingZ - 0.25f);

        // Right arrow
        glVertex3f(movingX + 2.8f, y, movingZ);
        glVertex3f(movingX + 3.5f, y, movingZ);

        glVertex3f(movingX + 3.5f, y, movingZ);
        glVertex3f(movingX + 3.2f, y, movingZ + 0.25f);

        glVertex3f(movingX + 3.5f, y, movingZ);
        glVertex3f(movingX + 3.2f, y, movingZ - 0.25f);
    }
    else
    {
        // Front arrow
        glVertex3f(movingX, y, movingZ - 2.8f);
        glVertex3f(movingX, y, movingZ - 3.5f);

        glVertex3f(movingX, y, movingZ - 3.5f);
        glVertex3f(movingX + 0.25f, y, movingZ - 3.2f);

        glVertex3f(movingX, y, movingZ - 3.5f);
        glVertex3f(movingX - 0.25f, y, movingZ - 3.2f);

        // Back arrow
        glVertex3f(movingX, y, movingZ + 2.8f);
        glVertex3f(movingX, y, movingZ + 3.5f);

        glVertex3f(movingX, y, movingZ + 3.5f);
        glVertex3f(movingX + 0.25f, y, movingZ + 3.2f);

        glVertex3f(movingX, y, movingZ + 3.5f);
        glVertex3f(movingX - 0.25f, y, movingZ + 3.2f);
    }

    glEnd();

    glLineWidth(1.0f);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}


// =====================================
// CREATE FALLING FRAGMENT
// =====================================



void createFragment(
    float x, float y, float z,
    float width, float height, float depth,
    float rotationSpeed,
    float velocityX,
    float velocityZ
)
{
    if (width <= 0.001f || depth <= 0.001f)
        return;

    // Get the current layer color using HSV
    float r, g, b;
    getLayerColor(level, r, g, b);

    fragments.push_back({
        x, y, z,

        width, height, depth,

        r, g, b,

        velocityX,
        0.0f,
        velocityZ,

        0.0f,
        rotationSpeed,

        true
    });
}


void chooseNextBlockType()
{
    int chance = rand() % 100;

    if (chance < 10)
        nextBlockType = FRAGILE;
    else if (chance < 20)
        nextBlockType = BONUS;
    else if (chance < 30)
        nextBlockType = HEAVY;
    else
        nextBlockType = NORMAL;
}


// =====================================
// DROP BLOCK
// =====================================

void dropBlock()
{
    if (gameOver || paused || towerUnstable || tower.empty())
    return;

    Block previous = tower.back();

    float overlap;
    bool perfectPlacement = false;
    // Heavy blocks require at least 70% overlap
float requiredOverlap = 0.0f;

if (nextBlockType == HEAVY)
{
    requiredOverlap = 0.70f;
}

    // =================================
    // X AXIS
    // =================================

    if (movingOnX)
    {
        float oldLeft =
            movingX - movingWidth / 2.0f;

        float oldRight =
            movingX + movingWidth / 2.0f;

        float left = std::max(
            oldLeft,
            previous.x - previous.width / 2.0f
        );

        float right = std::min(
            oldRight,
            previous.x + previous.width / 2.0f
        );

        overlap = right - left;

       if (overlap <= 0.0f ||
    overlap < movingWidth * requiredOverlap)
{
    gameOver = true;
    combo = 0;

    saveBestScore();

    return;
}

        perfectPlacement =
    std::fabs(movingX - previous.x) <= PERFECT_TOLERANCE
    && std::fabs(movingZ - previous.z) <= PERFECT_TOLERANCE
    && movingWidth <= previous.width
    && movingDepth <= previous.depth;

        if (perfectPlacement)
        {
            movingX = previous.x;

            combo++;

            perfectFlashFrames = 30;
        }
        else
        {
            combo = 0;

            createFragment(
           (oldLeft + left) / 2.0f,
           level + 0.5f,
           movingZ,
           left - oldLeft,
           blockHeight,
           movingDepth,
           3.0f,
           -0.04f,
            0.0f
          );

            createFragment(
            (right + oldRight) / 2.0f,
            level + 0.5f,
            movingZ,
            oldRight - right,
            blockHeight,
            movingDepth,
            -3.0f,
             0.04f,
             0.0f
             );
            movingX = (left + right) / 2.0f;
            movingWidth = overlap;
        }
    }

    // =================================
    // Z AXIS
    // =================================

    else
    {
        float oldFront =
            movingZ - movingDepth / 2.0f;

        float oldBack =
            movingZ + movingDepth / 2.0f;

        float front = std::max(
            oldFront,
            previous.z - previous.depth / 2.0f
        );

        float back = std::min(
            oldBack,
            previous.z + previous.depth / 2.0f
        );

        overlap = back - front;

       if (overlap <= 0.0f ||
    overlap < movingDepth * requiredOverlap)
{
    gameOver = true;
    combo = 0;

    saveBestScore();

    return;
}

        perfectPlacement =
            std::fabs(movingZ - previous.z)
                <= PERFECT_TOLERANCE
            && movingDepth <= previous.depth;

        if (perfectPlacement)
        {
            movingZ = previous.z;

            combo++;

            perfectFlashFrames = 30;
        }
        else
        {
            combo = 0;

           createFragment(
    movingX,
    level + 0.5f,
    (oldFront + front) / 2.0f,
    movingWidth,
    blockHeight,
    front - oldFront,
    3.0f,
    0.0f,
    -0.04f
);

           createFragment(
    movingX,
    level + 0.5f,
    (back + oldBack) / 2.0f,
    movingWidth,
    blockHeight,
    oldBack - back,
    -3.0f,
    0.0f,
    0.04f
);

            movingZ = (front + back) / 2.0f;
            movingDepth = overlap;
        }
    }

    // =================================
    // COMBO REWARD
    // =================================

    if (perfectPlacement && combo % 3 == 0)
    {
        if (movingOnX)
        {
            movingWidth = std::min(
                previous.width,
                movingWidth + 0.20f
            );
        }
        else
        {
            movingDepth = std::min(
                previous.depth,
                movingDepth + 0.20f
            );
        }
    }

    // =================================
    // ADD NEW LAYER
    // =================================

    // Fragile block breaks on imperfect placement
if (nextBlockType == FRAGILE && !perfectPlacement)
{
    gameOver = true;
    combo = 0;
    saveBestScore();
    return;
}
    float r, g, b;

    getLayerColor(level, r, g, b);

   tower.push_back({
    movingX,
    level + 0.5f,
    movingZ,
    movingWidth,
    blockHeight,
    movingDepth,
    r, g, b,
    nextBlockType
});
currentTowerRecord.push_back({
    movingX,
    level + 0.5f,
    movingZ,
    movingWidth,
    blockHeight,
    movingDepth,

    movingX - previous.x,
    movingZ - previous.z
});
// Bonus block reward
if (nextBlockType == BONUS)
{
    bonusScore += 5;

}



// Choose next block
chooseNextBlockType();

checkTowerStability();

score++;
saveBestScore();
level++;
    // =================================
    // ALTERNATE X AND Z
    // =================================

    movingOnX = !movingOnX;

if (movingOnX)
{
    movingX = -placementLimit;
    movingZ = tower.back().z;
}
else
{
    movingZ = -placementLimit;
    movingX = tower.back().x;
}

direction = 1;
}

// =====================================
// UPDATE FRAGMENTS
// =====================================


void updateFragments()
{
    const float gravity = 0.012f;

    for (Fragment& f : fragments)
    {
        if (!f.active)
            continue;

        // Gravity
        f.velocityY -= gravity;

        // Movement
        f.x += f.velocityX;
        f.y += f.velocityY;
        f.z += f.velocityZ;

        // Rotation
        f.rotation += f.rotationSpeed;

        // Remove fragments after falling
        if (f.y < -10.0f)
        {
            f.active = false;
        }
    }
}

// =====================================
// DRAW TEXT
// =====================================

void drawText(float x, float y, const char* message)
{
    glRasterPos2f(x, y);

    for (int i = 0; message[i] != '\0'; i++)
    {
        glutBitmapCharacter(
            GLUT_BITMAP_HELVETICA_18,
            message[i]
        );
    }
}

// =====================================
// HUD
// =====================================

void drawHUD()
{
    char text[150];

    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();

    gluOrtho2D(
        0, WINDOW_WIDTH,
        0, WINDOW_HEIGHT
    );

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_LIGHTING);

    glColor3f(1.0f, 0.85f, 0.3f);

   sprintf(
    text,
    "LEVEL: %d   SCORE: %d   BEST: %d   COMBO: %d",
    level,
    score,
    bestScore,
    combo
);

    drawText(25, 670, text);
    sprintf(
    text,
    "BONUS SCORE: %d",
    bonusScore
);

glColor3f(1.0f, 0.85f, 0.2f);

drawText(25, 610, text);
    sprintf(
    text,
    "BLOCK SIZE: %.2f x %.2f",
    movingWidth,
    movingDepth
); 

if (windActive)
{
    glColor3f(0.3f, 0.8f, 1.0f);

    drawText(
        25, 520,
        "WIND ACTIVE!"
    );
}

glColor3f(0.4f, 0.85f, 1.0f);

drawText(25, 580, text);

    glColor3f(0.75f, 0.82f, 0.95f);

    drawText(
        25, 640,
        "SPACE: DROP    P: PAUSE    R: RESTART"
    );

    if (combo >= 3)
{
    glColor3f(1.0f, 0.6f, 0.85f);

    drawText(
        25, 550,
        "PERFECT COMBO!"
    );
}
    if (paused)
    {
        glColor3f(1.0f, 0.85f, 0.2f);

        drawText(
            390, 370,
            "PAUSED"
        );

        glColor3f(1.0f, 1.0f, 1.0f);

        drawText(
            325, 340,
            "PRESS P TO CONTINUE"
        );
    }

    if (gameOver)
{
    glColor3f(1.0f, 0.3f, 0.4f);

    drawText(350, 420, "GAME OVER");

    glColor3f(1.0f, 1.0f, 1.0f);

    sprintf(text, "FINAL SCORE: %d", score);
    drawText(350, 385, text);

    sprintf(text, "FINAL LEVEL: %d", level);
    drawText(350, 355, text);

    sprintf(text, "BEST SCORE: %d", bestScore);
    drawText(350, 325, text);

    drawText(320, 275, "PRESS R TO RESTART");
}

    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

// =====================================
// DISPLAY
// =====================================


void drawGuideLines()
{
    if (tower.empty())
        return;

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    const Block& base = tower.back();

    float y = base.y + base.height / 2.0f + 0.015f;

    glColor3f(0.35f, 0.65f, 0.95f);
    glLineWidth(2.0f);

    glBegin(GL_LINE_LOOP);

    glVertex3f(
        base.x - base.width / 2.0f, y,
        base.z - base.depth / 2.0f
    );

    glVertex3f(
        base.x + base.width / 2.0f, y,
        base.z - base.depth / 2.0f
    );

    glVertex3f(
        base.x + base.width / 2.0f, y,
        base.z + base.depth / 2.0f
    );

    glVertex3f(
        base.x - base.width / 2.0f, y,
        base.z + base.depth / 2.0f
    );

    glEnd();

    glLineWidth(1.0f);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

void display()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    gluLookAt(
        cameraDistance * 0.65f,
        cameraY,
        cameraDistance * 0.65f,
        0.0f,
        cameraY - 4.0f,
        0.0f,
        0.0f,
        1.0f,
        0.0f
    );

drawGhostTower();
drawTower();
drawGuideLines();
drawFragments();
drawMovingBlock();
drawMovementArrows();
drawHUD();
    glutSwapBuffers();
}


// =====================================
// ANIMATION
// =====================================

void update(int value)
{
    if (!paused)
    {
        updateCamera();
        updateDifficulty();
        updateSpeed();
        updateFragments();
        updateTowerPhysics();
        updateWind();

        if (perfectFlashFrames > 0)
        {
            perfectFlashFrames--;
        }

        if (!gameOver && !towerUnstable)
        {
           
if (movingOnX)
{
    float limitX = placementLimit;
    movingX += movingSpeed * direction;

    if (movingX >= limitX)
    {
        movingX = limitX;
        direction = -1;
    }

    if (movingX <= -limitX)
    {
        movingX = -limitX;
        direction = 1;
    }
}
else
{
    float limitZ = placementLimit;

    movingZ += movingSpeed * direction;

    if (movingZ >= limitZ)
    {
        movingZ = limitZ;
        direction = -1;
    }

    if (movingZ <= -limitZ)
    {
        movingZ = -limitZ;
        direction = 1;
    }
}

        }
    }

    glutPostRedisplay();

    glutTimerFunc(16, update, 0);
}

// =====================================
// KEYBOARD
// =====================================

void keyboard(unsigned char key, int x, int y)
{
    // PAUSE / RESUME
    if (key == 'p' || key == 'P')
    {
        if (!gameOver)
        {
            paused = !paused;
        }
    }

    // DROP BLOCK
    if (key == ' ')
    {
        if (!paused)
        {
            dropBlock();
        }
    }

    // RESTART
    if (key == 'r' || key == 'R')
{
    saveBestScore();
    initializeTower();
}
    // EXIT
    if (key == 27)
    {
        exit(0);
    }

    glutPostRedisplay();
}

// =====================================
// MAIN
// =====================================

int main(int argc, char** argv)
{
    glutInit(&argc, argv);

    glutInitDisplayMode(
        GLUT_DOUBLE |
        GLUT_RGB |
        GLUT_DEPTH
    );

    glutInitWindowSize(
        WINDOW_WIDTH,
        WINDOW_HEIGHT
    );

    glutInitWindowPosition(150, 50);

    glutCreateWindow(
        "STACK TOWER - 3D GAME"
    );

    init();

 loadBestScore();

   initializeTower();

    glutDisplayFunc(display);

    glutKeyboardFunc(keyboard);

    glutTimerFunc(16, update, 0);

    glutMainLoop();

    return 0;
}