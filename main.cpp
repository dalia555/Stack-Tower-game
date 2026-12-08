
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

// =====================================
// CAMERA VARIABLES
// =====================================

float cameraY = 8.0f;
float targetCameraY = 8.0f;

float cameraDistance = 18.0f;
float targetCameraDistance = 18.0f;

float cameraSmoothness = 0.06f;

// =====================================
// BLOCK STRUCTURE
// =====================================

struct Block
{
    float x, y, z;

    float width;
    float height;
    float depth;

    float r, g, b;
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

    float velocityY;
    float rotation;
    float rotationSpeed;

    bool active;
};

// =====================================
// GAME ARRAYS
// =====================================

std::vector<Block> tower;
std::vector<Fragment> fragments;

// =====================================
// FUNCTION DECLARATIONS
// =====================================

void updateFragments();
void updateCamera();
void dropBlock();
void drawHUD();
void initializeTower();
void drawBlock(
    float x, float y, float z,
    float width, float height, float depth,
    float r, float g, float b
);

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

    glScalef(width, height, depth);

    glColor3f(r, g, b);

    glutSolidCube(1.0f);

    glPopMatrix();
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
    float t = std::min(layer / 12.0f, 1.0f);

    r = 0.10f + t * 0.85f;
    g = 0.25f - t * 0.05f;
    b = 0.85f - t * 0.15f;
}

// =====================================
// INITIALIZE TOWER
// =====================================

void initializeTower()
{
    tower.clear();
    fragments.clear();

    tower.push_back({
        0.0f, 0.5f, 0.0f,
        4.0f, 1.0f, 4.0f,
        0.09f, 0.20f, 0.65f
    });

    level = 1;
    score = 0;

    movingWidth = 4.0f;
    movingDepth = 4.0f;

    movingX = -3.0f;
    movingZ = 0.0f;

    movingOnX = true;
    direction = 1;

    movingSpeed = 0.04f;

    gameOver = false;
    paused = false;

    combo = 0;
    perfectFlashFrames = 0;

    cameraY = 8.0f;
    targetCameraY = 8.0f;

    cameraDistance = 18.0f;
    targetCameraDistance = 18.0f;
}

// =====================================
// UPDATE CAMERA
// =====================================

void updateCamera()
{
    targetCameraY = level + 7.0f;

    targetCameraDistance = 18.0f + level * 0.18f;

    cameraY +=
        (targetCameraY - cameraY)
        * cameraSmoothness;

    cameraDistance +=
        (targetCameraDistance - cameraDistance)
        * cameraSmoothness;
}

// =====================================
// DRAW TOWER
// =====================================

void drawTower()
{
    for (const Block& block : tower)
    {
        drawBlock(
            block.x, block.y, block.z,
            block.width, block.height, block.depth,
            block.r, block.g, block.b
        );
    }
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
    if (gameOver)
        return;

    drawBlock(
        movingX,
        level + 0.5f,
        movingZ,
        movingWidth,
        blockHeight,
        movingDepth,
        1.0f,
        0.85f,
        0.12f
    );

    if (perfectFlashFrames > 0)
    {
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

        glColor3f(1.0f, 1.0f, 0.65f);

        glLineWidth(3.0f);

        glutWireCube(1.0f);

        glLineWidth(1.0f);

        glPopMatrix();
    }
}

// =====================================
// CREATE FALLING FRAGMENT
// =====================================

void createFragment(
    float x, float y, float z,
    float width, float height, float depth,
    float rotationSpeed
)
{
    if (width <= 0.001f || depth <= 0.001f)
        return;

    fragments.push_back({
        x, y, z,
        width, height, depth,
        1.0f, 0.85f, 0.12f,
        0.0f,
        0.0f,
        rotationSpeed,
        true
    });
}

// =====================================
// DROP BLOCK
// =====================================

void dropBlock()
{
    if (gameOver || paused || tower.empty())
        return;

    Block previous = tower.back();

    float overlap;
    bool perfectPlacement = false;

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

        if (overlap <= 0.0f)
        {
            gameOver = true;
            combo = 0;
            return;
        }

        perfectPlacement =
            std::fabs(movingX - previous.x)
                <= PERFECT_TOLERANCE
            && movingWidth <= previous.width;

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
                3.0f
            );

            createFragment(
                (right + oldRight) / 2.0f,
                level + 0.5f,
                movingZ,
                oldRight - right,
                blockHeight,
                movingDepth,
                -3.0f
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

        if (overlap <= 0.0f)
        {
            gameOver = true;
            combo = 0;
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
                3.0f
            );

            createFragment(
                movingX,
                level + 0.5f,
                (back + oldBack) / 2.0f,
                movingWidth,
                blockHeight,
                oldBack - back,
                -3.0f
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

    float r, g, b;

    getLayerColor(level, r, g, b);

    tower.push_back({
        movingX,
        level + 0.5f,
        movingZ,
        movingWidth,
        blockHeight,
        movingDepth,
        r, g, b
    });

    score++;
    level++;

    movingSpeed += 0.005f;

    // =================================
    // ALTERNATE X AND Z
    // =================================

    movingOnX = !movingOnX;

    if (movingOnX)
    {
        movingX = -3.0f;
        movingZ = tower.back().z;
    }
    else
    {
        movingZ = -3.0f;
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

        f.velocityY -= gravity;

        f.y += f.velocityY;

        f.rotation += f.rotationSpeed;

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

    glColor3f(1.0f, 0.85f, 0.3f);

    sprintf(
        text,
        "LEVEL: %d   SCORE: %d   COMBO: %d",
        level,
        score,
        combo
    );

    drawText(25, 670, text);

    glColor3f(0.75f, 0.82f, 0.95f);

    drawText(
        25, 640,
        "SPACE: DROP    P: PAUSE    R: RESTART"
    );

    if (combo >= 3)
    {
        glColor3f(1.0f, 0.6f, 0.85f);

        drawText(
            25, 605,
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

        drawText(
            280, 370,
            "GAME OVER"
        );

        glColor3f(1.0f, 1.0f, 1.0f);

        drawText(
            260, 335,
            "PRESS R TO RESTART"
        );
    }

    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_DEPTH_TEST);
}

// =====================================
// DISPLAY
// =====================================

void display()
{
    glClear(
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT
    );

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Dynamic camera
    gluLookAt(
        cameraDistance * 0.45f,
        cameraY,
        cameraDistance * 0.65f,

        0.0,
        level + 0.5f,
        0.0,

        0.0,
        1.0,
        0.0
    );

    drawTower();

    drawFragments();

    drawMovingBlock();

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

        updateFragments();

        if (perfectFlashFrames > 0)
        {
            perfectFlashFrames--;
        }

        if (!gameOver)
        {
            if (movingOnX)
            {
                movingX += movingSpeed * direction;

                if (movingX >= 3.0f)
                {
                    movingX = 3.0f;
                    direction = -1;
                }

                if (movingX <= -3.0f)
                {
                    movingX = -3.0f;
                    direction = 1;
                }
            }
            else
            {
                movingZ += movingSpeed * direction;

                if (movingZ >= 3.0f)
                {
                    movingZ = 3.0f;
                    direction = -1;
                }

                if (movingZ <= -3.0f)
                {
                    movingZ = -3.0f;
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

    initializeTower();

    glutDisplayFunc(display);

    glutKeyboardFunc(keyboard);

    glutTimerFunc(16, update, 0);

    glutMainLoop();

    return 0;
}
