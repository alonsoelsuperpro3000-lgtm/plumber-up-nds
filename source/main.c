#include <nds.h>
#include <stdio.h>

// Fixed-point conversion helpers (f32 format: 12 bits of fraction)
#define FIXED_ONE (1 << 12)
#define TO_FIXED(x) ((int32_t)((x) * FIXED_ONE))
#define TO_FLOAT(x) ((float)(x) / (float)FIXED_ONE)

typedef struct {
    int32_t x, y, z;
} Vec3;

typedef struct {
    Vec3 min;
    Vec3 max;
    uint16_t color;
} Platform;

// World platforms (Vertical course)
#define NUM_PLATFORMS 6
Platform platforms[NUM_PLATFORMS] = {
    // Ground
    { { TO_FIXED(-10), TO_FIXED(-1), TO_FIXED(-10) }, { TO_FIXED(10), TO_FIXED(0), TO_FIXED(10) }, RGB15(10, 25, 10) },
    // Step 1: Low brick block
    { { TO_FIXED(-2), TO_FIXED(2), TO_FIXED(-2) }, { TO_FIXED(2), TO_FIXED(3), TO_FIXED(2) }, RGB15(28, 12, 4) },
    // Step 2: Pipe platform
    { { TO_FIXED(3), TO_FIXED(5), TO_FIXED(-2) }, { TO_FIXED(6), TO_FIXED(6), TO_FIXED(2) }, RGB15(4, 28, 4) },
    // Step 3: Narrow girder
    { { TO_FIXED(1), TO_FIXED(8), TO_FIXED(-7) }, { TO_FIXED(3), TO_FIXED(9), TO_FIXED(-1) }, RGB15(18, 18, 20) },
    // Step 4: High pipe ledge
    { { TO_FIXED(-4), TO_FIXED(11), TO_FIXED(-6) }, { TO_FIXED(-1), TO_FIXED(12), TO_FIXED(-3) }, RGB15(4, 28, 4) },
    // Step 5: High peak platform
    { { TO_FIXED(-2), TO_FIXED(14), TO_FIXED(-2) }, { TO_FIXED(2), TO_FIXED(15), TO_FIXED(2) }, RGB15(31, 28, 0) }
};

// Player State
Vec3 playerPos;
Vec3 playerVel;
bool isGrounded = false;

// Draw a simple 3D colored box
void DrawBox(Vec3 min, Vec3 max, uint16_t color) {
    glColor3f(
        (float)(color & 0x1F) / 31.0f,
        (float)((color >> 5) & 0x1F) / 31.0f,
        (float)((color >> 10) & 0x1F) / 31.0f
    );

    glBegin(GL_QUADS);
        // Top Face
        glVertex3v16(min.x, max.y, min.z);
        glVertex3v16(min.x, max.y, max.z);
        glVertex3v16(max.x, max.y, max.z);
        glVertex3v16(max.x, max.y, min.z);

        // Bottom Face
        glVertex3v16(min.x, min.y, min.z);
        glVertex3v16(max.x, min.y, min.z);
        glVertex3v16(max.x, min.y, max.z);
        glVertex3v16(min.x, min.y, max.z);

        // Front Face
        glVertex3v16(min.x, min.y, max.z);
        glVertex3v16(max.x, min.y, max.z);
        glVertex3v16(max.x, max.y, max.z);
        glVertex3v16(min.x, max.y, max.z);

        // Back Face
        glVertex3v16(min.x, min.y, min.z);
        glVertex3v16(min.x, max.y, min.z);
        glVertex3v16(max.x, max.y, min.z);
        glVertex3v16(max.x, min.y, min.z);

        // Left Face
        glVertex3v16(min.x, min.y, min.z);
        glVertex3v16(min.x, min.y, max.z);
        glVertex3v16(min.x, max.y, max.z);
        glVertex3v16(min.x, max.y, min.z);

        // Right Face
        glVertex3v16(max.x, min.y, min.z);
        glVertex3v16(max.x, max.y, min.z);
        glVertex3v16(max.x, max.y, max.z);
        glVertex3v16(max.x, min.y, max.z);
    glEnd();
}

int main(void) {
    // Top screen = 3D Engine, Bottom screen = Text Console
    videoSetMode(MODE_0_3D);
    videoSetModeSub(MODE_0_2D);

    vramSetBankA(VRAM_A_TEXTURE);
    vramSetBankC(VRAM_C_SUB_BG);

    consoleInit(NULL, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);

    // Initialize OpenGL state on ARM9
    glInit();
    glEnable(GL_ANTIALIAS);
    glClearColor(10, 18, 28, 31); // Sky blue
    glClearPolyID(63);
    glClearDepth(0x7FFF);
    glViewport(0, 0, 255, 191);

    // Player initial position
    playerPos.x = 0;
    playerPos.y = TO_FIXED(1);
    playerPos.z = 0;
    playerVel.x = 0;
    playerVel.y = 0;
    playerVel.z = 0;

    int32_t speed = TO_FIXED(0.12f);
    int32_t gravity = TO_FIXED(-0.02f);
    int32_t jumpForce = TO_FIXED(0.35f);

    while (1) {
        scanKeys();
        uint32_t keysHeld = keysHeld();
        uint32_t keysDown = keysDown();

        // D-Pad movement
        int32_t moveX = 0;
        int32_t moveZ = 0;

        if (keysHeld & KEY_UP)    moveZ -= speed;
        if (keysHeld & KEY_DOWN)  moveZ += speed;
        if (keysHeld & KEY_LEFT)  moveX -= speed;
        if (keysHeld & KEY_RIGHT) moveX += speed;

        playerPos.x += moveX;
        playerPos.z += moveZ;

        // Jump
        if ((keysDown & KEY_A) && isGrounded) {
            playerVel.y = jumpForce;
            isGrounded = false;
        }

        // Apply Gravity
        playerVel.y += gravity;
        playerPos.y += playerVel.y;

        // Platform collision detection (AABB vs point foot check)
        isGrounded = false;
        for (int i = 0; i < NUM_PLATFORMS; i++) {
            Platform p = platforms[i];
            if (playerPos.x >= p.min.x && playerPos.x <= p.max.x &&
                playerPos.z >= p.min.z && playerPos.z <= p.max.z) {
                // Check if feet are resting on or penetrating platform top
                if (playerPos.y <= p.max.y && playerPos.y >= p.max.y - TO_FIXED(0.5f) && playerVel.y <= 0) {
                    playerPos.y = p.max.y;
                    playerVel.y = 0;
                    isGrounded = true;
                    break;
                }
            }
        }

        // Kill plane / Respawn
        if (playerPos.y < TO_FIXED(-15)) {
            playerPos.x = 0;
            playerPos.y = TO_FIXED(2);
            playerPos.z = 0;
            playerVel.y = 0;
        }

        // Update Bottom Screen Altimeter
        iprintf("\x1b[2J");
        iprintf("\x1b[2;4H=== PLUMBER UP! (NDS) ===");
        iprintf("\x1b[5;2HHeight: %.2f m", TO_FLOAT(playerPos.y));
        iprintf("\x1b[7;2HState:  %s", isGrounded ? "Grounded" : "Falling/Air");
        iprintf("\x1b[10;2HControls:");
        iprintf("\x1b[11;4H- D-Pad: Move Plumber");
        iprintf("\x1b[12;4H- A: Jump");
        iprintf("\x1b[14;2HWatch your footing!");

        // 3D Rendering Pass
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        gluPerspective(60.0f, 256.0f / 192.0f, 0.1f, 100.0f);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        // Third-person camera tracking player
        float px = TO_FLOAT(playerPos.x);
        float py = TO_FLOAT(playerPos.y);
        float pz = TO_FLOAT(playerPos.z);
        gluLookAt(
            px, py + 3.5f, pz + 7.0f,  // Eye position (behind & above)
            px, py + 1.0f, pz,         // Look-at target
            0.0f, 1.0f, 0.0f           // Up vector
        );

        // Draw Environment Platforms
        for (int i = 0; i < NUM_PLATFORMS; i++) {
            DrawBox(platforms[i].min, platforms[i].max, platforms[i].color);
        }

        // Draw Plumber (Red character box)
        Vec3 plumberMin = { playerPos.x - TO_FIXED(0.25f), playerPos.y, playerPos.z - TO_FIXED(0.25f) };
        Vec3 plumberMax = { playerPos.x + TO_FIXED(0.25f), playerPos.y + TO_FIXED(1.0f), playerPos.z + TO_FIXED(0.25f) };
        DrawBox(plumberMin, plumberMax, RGB15(31, 3, 3));

        glFlush(0);
        swiWaitForVBlank();
    }

    return 0;
}
