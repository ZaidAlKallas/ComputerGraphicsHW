#include "window.h"
#include "utilities.h"
#include "sound.h"
#include "Player.h"
#include "Model_3DS.h"

// ===================================================================
//  ثوابت المشهد (مشتركة بينك وبين رفيقك للدمج بسهولة)
// ===================================================================
const float FLOOR_Y = 0.0f;
const float STREET_HALF = 4.5f;    // عرض الشارع الكلي = 9 وحدات
const float WALL_HEIGHT = 4.5f;
const float Z_NEAR = 10.0f;   // خلف الكاميرا
const float Z_FAR = -55.0f;  // نهاية الشارع داخل الضباب
const float LANE_X[3] = { -2.2f, 0.0f, 2.2f };

// أنواع العوائق الثلاثة
const int OBS_CRATE = 0;     // صندوق خشبي (يقفز فوقه)
const int OBS_WALL = 1;     // جدار حجري عالٍ (يغيّر المسار)
const int OBS_CLOTH = 2;     // قماشة شفافة بين عمودين (ينزلق تحتها)

// ===================================================================
//  حالة اللعبة ومتغيرات السرعة (المحاضرة 2)
// ===================================================================
bool  worldReady = false;   // لتهيئة العوائق مرة واحدة في أول فريم
bool  isGameOver = false;   // تصبح true عند انتهاء الأرواح
bool  prevR = false;        // لمنع تكرار صوت البداية أثناء إبقاء R مضغوطاً
int   whooshCooldown = 0;   // فاصل زمني بسيط بين أصوات المرور السريع

const float startSpeed = 0.14f;   // السرعة الابتدائية
float streetSpeed = 0.14f;   // السرعة الحالية للشارع والعوائق والأشجار
const float minSpeed = 0.05f;   // أقل سرعة مسموحة
const float maxSpeed = 1.0f;   // أقصى سرعة مسموحة
float speedStep = 0.005f;  // مقدار التغيير اليدوي بـ W و S
float autoAccel = 0.0001f; // التسارع التلقائي التدريجي
bool  autoSpeed = true;

float floorOffset = 0.0f;
float wallOffset = 0.0f;

// ===================================================================
//  Player status and constants
// ===================================================================
Player player;

// ===================================================================
//  متغيرات الأشجار الحقيقية (المحاضرة 6)
// ===================================================================
Model_3DS* tree = NULL;
GLTexture BARK, Leaf;

const int NUM_TREES = 12;
float treeX[NUM_TREES] = {
    -3.7f, 3.7f, -3.7f, 3.7f, -3.7f, 3.7f,
    -3.7f, 3.7f, -3.7f, 3.7f, -3.7f, 3.7f
};
float treeZ[NUM_TREES] = {
      0.0f,   0.0f, -10.0f, -10.0f, -20.0f, -20.0f,
    -30.0f, -30.0f, -40.0f, -40.0f, -50.0f, -50.0f
};
float treeSpan = 60.0f;

// ===================================================================
//  متغيرات العوائق والعملات
// ===================================================================
const int NUM_OBS = 5;       // عدد العوائق النشطة على طول الشارع
const float obsSpacing = 13.0f;   // المسافة بين كل عائق والذي يليه
int   obsLane[NUM_OBS];        // مسار العائق: 0 (يسار)، 1 (وسط)، 2 (يمين)
int   obsType[NUM_OBS];        // نوع العائق: OBS_CRATE أو OBS_WALL أو OBS_CLOTH
float obsZ[NUM_OBS];           // موقع العائق على محور Z

const int NUM_COINS = 8;
const float coinSpacing = 16.0f;
int coinLane[NUM_COINS];
float coinY[NUM_COINS];
float coinZ[NUM_COINS];
bool coinCollected[NUM_COINS];

// لون السماء والضباب (المحاضرة 7)
const GLfloat skyColor[] = { 0.78f, 0.74f, 0.64f, 1.0f };

// إعدادات الإضاءة (المحاضرة 4)
const GLfloat lightPos[] = { 6.0f, 14.0f, 6.0f, 0.0f };
const GLfloat lightAmb[] = { 0.45f, 0.45f, 0.45f, 1.0f };
const GLfloat lightDiff[] = { 0.85f, 0.82f, 0.75f, 1.0f };

// ===================================================================
//  دالة مساعدة: رسم متوازي مستطيلات قاعدته على y = 0 مع نواظم وإكساء
// ===================================================================
static void DrawBox(float w, float h, float d, float repX, float repY, float repZ)
{
    float x = w / 2.0f;
    float z = d / 2.0f;

    glBegin(GL_QUADS);
    // الوجه الأمامي (+Z)
    glNormal3f(0, 0, 1);
    glTexCoord2f(0, 0);    glVertex3f(-x, 0, z);
    glTexCoord2f(repX, 0);    glVertex3f(x, 0, z);
    glTexCoord2f(repX, repY); glVertex3f(x, h, z);
    glTexCoord2f(0, repY); glVertex3f(-x, h, z);

    // الوجه الخلفي (-Z)
    glNormal3f(0, 0, -1);
    glTexCoord2f(0, 0);    glVertex3f(x, 0, -z);
    glTexCoord2f(repX, 0);    glVertex3f(-x, 0, -z);
    glTexCoord2f(repX, repY); glVertex3f(-x, h, -z);
    glTexCoord2f(0, repY); glVertex3f(x, h, -z);

    // الوجه الأيمن (+X)
    glNormal3f(1, 0, 0);
    glTexCoord2f(0, 0);    glVertex3f(x, 0, z);
    glTexCoord2f(repZ, 0);    glVertex3f(x, 0, -z);
    glTexCoord2f(repZ, repY); glVertex3f(x, h, -z);
    glTexCoord2f(0, repY); glVertex3f(x, h, z);

    // الوجه الأيسر (-X)
    glNormal3f(-1, 0, 0);
    glTexCoord2f(0, 0);    glVertex3f(-x, 0, -z);
    glTexCoord2f(repZ, 0);    glVertex3f(-x, 0, z);
    glTexCoord2f(repZ, repY); glVertex3f(-x, h, z);
    glTexCoord2f(0, repY); glVertex3f(-x, h, -z);

    // الوجه العلوي (+Y)
    glNormal3f(0, 1, 0);
    glTexCoord2f(0, 0);    glVertex3f(-x, h, z);
    glTexCoord2f(repX, 0);    glVertex3f(x, h, z);
    glTexCoord2f(repX, repZ); glVertex3f(x, h, -z);
    glTexCoord2f(0, repZ); glVertex3f(-x, h, -z);

    // الوجه السفلي (-Y)
    glNormal3f(0, -1, 0);
    glTexCoord2f(0, 0);    glVertex3f(-x, 0, -z);
    glTexCoord2f(repX, 0);    glVertex3f(x, 0, -z);
    glTexCoord2f(repX, repZ); glVertex3f(x, 0, z);
    glTexCoord2f(0, repZ); glVertex3f(-x, 0, z);
    glEnd();
}

// ===================================================================
//  تهيئة / إعادة ضبط البيئة والعوائق (عند البداية أو الضغط على R)
// ===================================================================
static void ResetWorld()
{
    streetSpeed = startSpeed;
    floorOffset = 0.0f;
    wallOffset = 0.0f;
    isGameOver = false;
    whooshCooldown = 0;

    for (int i = 0; i < NUM_OBS; i++)
    {
        obsZ[i] = -20.0f - i * obsSpacing; // تبدأ بعيداً أمام اللاعب
        obsLane[i] = rand() % 3;              // مسار عشوائي (0 أو 1 أو 2)
        obsType[i] = rand() % 3;              // نوع عشوائي (صندوق، جدار، قماشة)
    }

    for (int i = 0; i < NUM_COINS; i++)
    {
        coinZ[i] = -12.0f - i * coinSpacing;
        coinLane[i] = i % 3;
        coinY[i] = (i % 4 == 0) ? 2.7f : 1.15f;
        coinCollected[i] = false;
    }

    playSound(SFX_START);
    worldReady = true;
}

// ===================================================================
//  1) الإضاءة والضباب (المحاضرة 4 و المحاضرة 7)
// ===================================================================
static void SetupLightingAndFog()
{
    glClearColor(skyColor[0], skyColor[1], skyColor[2], 1.0f);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiff);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_NORMALIZE);

    glEnable(GL_FOG);
    glFogfv(GL_FOG_COLOR, skyColor);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, 18.0f);
    glFogf(GL_FOG_END, 54.0f);
    glHint(GL_FOG_HINT, GL_NICEST);
}

// ===================================================================
//  2) تحديث حركة الشارع والأشجار والعوائق (المحاضرة 2)
// ===================================================================
static void UpdateWorld()
{
    if (!worldReady) ResetWorld();

    // مفتاح R يبدأ لعبة جديدة (مرة واحدة لكل ضغطة)
    if (keys['R'] && !prevR)
    {
        prevR = true;
        ResetWorld();
        player.Reset();
        return;
    }
    prevR = keys['R'];

    // في حال انتهاء اللعبة تتوقف حركة الشارع
    if (isGameOver) return;

    if (whooshCooldown > 0) whooshCooldown--;

    // التحكم اليدوي بالسرعة
    if (keys['W'] && keys[VK_UP] && streetSpeed < maxSpeed) streetSpeed += speedStep;
    if (keys['S'] && keys[VK_DOWN] && streetSpeed > minSpeed) streetSpeed -= speedStep;

    // التسارع التدريجي التلقائي
    if (autoSpeed && streetSpeed < maxSpeed) streetSpeed += autoAccel;

    // تحريك صور الأرضية والجدران
    floorOffset += streetSpeed / 2.0f;
    wallOffset += streetSpeed / 2.5f;
    if (floorOffset >= 1.0f) floorOffset -= 1.0f;
    if (wallOffset >= 1.0f) wallOffset -= 1.0f;

    // تحريك الأشجار وتكرارها
    for (int i = 0; i < NUM_TREES; i++)
    {
        //float prevZ = treeZ[i];
        treeZ[i] += streetSpeed;

        //if (i % 2 == 0 && prevZ < 0.0f && treeZ[i] >= 0.0f && streetSpeed > 0.22f && whooshCooldown == 0)
        //{
        //    playSound(SFX_WHOOSH);
        //    whooshCooldown = 14;
        //}

        if (treeZ[i] > Z_NEAR)
            treeZ[i] -= treeSpan;
    }

    // تحريك العوائق واختبار الاصطدام 
    for (int i = 0; i < NUM_OBS; i++)
    {
        float prevZ = obsZ[i];
        obsZ[i] += streetSpeed;

        if (obsZ[i] > 7.5f)
        {
            obsZ[i] -= NUM_OBS * obsSpacing; // يعود لمسافة ~ -57.5 (خلف الضباب تماماً)
            obsLane[i] = rand() % 3;
            obsType[i] = rand() % 3;
        }

        if (fabsf(obsZ[i]) < 0.75f &&
            fabsf(LANE_X[obsLane[i]] - player.GetX()) < 0.8f)
        {
            bool x = obsType[i] == OBS_CRATE && player.GetJumpY() < 0.7f;
            bool y = obsType[i] == OBS_CLOTH && !player.IsCrouching();
            if (x || y || obsType[i] == OBS_WALL) {
                player.DecreaseLives();
                if (!isGameOver && player.GetLives() <= 0) {
                    isGameOver = true;
                    playSound(SFX_GAMEOVER);
                }
            }
        }

        //if (!isGameOver && prevZ < 0.0f && obsZ[i] >= 0.0f && whooshCooldown == 0)
        //{
        //    playSound(SFX_WHOOSH);
        //    whooshCooldown = 12;
        //}
    }

    // تحريك العملات واختبار التقاطها
    for (int i = 0; i < NUM_COINS; i++)
    {
        coinZ[i] += streetSpeed;
        if (coinZ[i] > 7.5f)
        {
            coinZ[i] -= NUM_COINS * coinSpacing;
            coinLane[i] = rand() % 3;
            coinY[i] = (rand() % 4 == 0) ? 2.7f : 1.15f;
            coinCollected[i] = false;
        }

        if (!coinCollected[i] && fabsf(coinZ[i]) < 0.75f &&
            fabsf(LANE_X[coinLane[i]] - player.GetX()) < 0.8f &&
            fabsf(coinY[i] - (1.15f + player.GetJumpY())) < 0.7f)
        {
            coinCollected[i] = true;
            player.IncreaseScore();
            playSound(SFX_COIN);
        }
    }
}

// ===================================================================
//  3) رسم الشارع (الأرضية + الجدران الجانبية)
// ===================================================================
static void DrawStreet()
{
    float length = Z_NEAR - Z_FAR;
    float tileSize = 2.0f;
    float brickSize = 2.5f;

    float floorRepX = (STREET_HALF * 2.0f) / tileSize;
    float floorRepZ = length / tileSize;
    float wallRepZ = length / brickSize;
    float wallRepY = WALL_HEIGHT / brickSize;

    setColor(WHITE);

    bindTexture(TILE);
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f + floorOffset); glVertex3f(-STREET_HALF, FLOOR_Y, Z_NEAR);
    glTexCoord2f(floorRepX, 0.0f + floorOffset); glVertex3f(STREET_HALF, FLOOR_Y, Z_NEAR);
    glTexCoord2f(floorRepX, floorRepZ + floorOffset); glVertex3f(STREET_HALF, FLOOR_Y, Z_FAR);
    glTexCoord2f(0.0f, floorRepZ + floorOffset); glVertex3f(-STREET_HALF, FLOOR_Y, Z_FAR);
    glEnd();

    bindTexture(BRICK);
    glBegin(GL_QUADS);
    // الجدار الأيسر
    glNormal3f(1.0f, 0.0f, 0.0f);
    glTexCoord2f(0.0f + wallOffset, 0.0f);     glVertex3f(-STREET_HALF, FLOOR_Y, Z_NEAR);
    glTexCoord2f(wallRepZ + wallOffset, 0.0f);     glVertex3f(-STREET_HALF, FLOOR_Y, Z_FAR);
    glTexCoord2f(wallRepZ + wallOffset, wallRepY); glVertex3f(-STREET_HALF, WALL_HEIGHT, Z_FAR);
    glTexCoord2f(0.0f + wallOffset, wallRepY); glVertex3f(-STREET_HALF, WALL_HEIGHT, Z_NEAR);

    // الجدار الأيمن
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glTexCoord2f(wallRepZ + wallOffset, 0.0f);     glVertex3f(STREET_HALF, FLOOR_Y, Z_FAR);
    glTexCoord2f(0.0f + wallOffset, 0.0f);     glVertex3f(STREET_HALF, FLOOR_Y, Z_NEAR);
    glTexCoord2f(0.0f + wallOffset, wallRepY); glVertex3f(STREET_HALF, WALL_HEIGHT, Z_NEAR);
    glTexCoord2f(wallRepZ + wallOffset, wallRepY); glVertex3f(STREET_HALF, WALL_HEIGHT, Z_FAR);
    glEnd();

    glDisable(GL_TEXTURE_2D);
}

// ===================================================================
//  4) رسم الأشجار الحقيقية (المحاضرة 6)
// ===================================================================
static void DrawTrees()
{
    if (tree == NULL)
    {
        tree = new Model_3DS();
        tree->Load("M_TREE5.3DS");
        BARK.LoadBMP("BARK.bmp");
        Leaf.LoadBMP("Leaf.bmp");
        tree->Materials[0].tex = BARK;
        tree->Materials[1].tex = Leaf;
    }

    setColor(WHITE);
    tree->scale = 0.04f;

    for (int i = 0; i < NUM_TREES; i++)
    {
        tree->pos.x = treeX[i];
        tree->pos.y = FLOOR_Y;
        tree->pos.z = treeZ[i];
        tree->Draw();
    }

    glDisable(GL_TEXTURE_2D);
}

// ===================================================================
//  5) رسم العوائق المعتمة أولاً (صندوق + جدار + أعمدة القماشة)
// ===================================================================
static void DrawObstaclesOpaque()
{
    for (int i = 0; i < NUM_OBS; i++)
    {
        glPushMatrix();
        glTranslatef(LANE_X[obsLane[i]], FLOOR_Y, obsZ[i]);

        if (obsType[i] == OBS_CRATE)
        {
            // صندوق خشبي منخفض (يقفز اللاعب فوقه)
            setColor(WHITE);
            bindTexture(CRATE);
            DrawBox(1.5f, 1.1f, 1.5f, 1.0f, 1.0f, 1.0f);
            glDisable(GL_TEXTURE_2D);
        }
        else if (obsType[i] == OBS_WALL)
        {
            // جدار حجري عالٍ (يغيّر اللاعب المسار)
            setColor(WHITE);
            bindTexture(BRICK);
            DrawBox(1.8f, 2.8f, 0.9f, 1.2f, 1.8f, 0.6f);
            glDisable(GL_TEXTURE_2D);
        }
        else if (obsType[i] == OBS_CLOTH)
        {
            // العمودان الخشبيان والعارضة العلوية لحمل القماشة
            glDisable(GL_TEXTURE_2D);
            setColor(BROWN);

            // العمود الأيسر
            glPushMatrix();
            glTranslatef(-0.95f, 0.0f, 0.0f);
            DrawBox(0.14f, 2.6f, 0.14f, 1.0f, 1.0f, 1.0f);
            glPopMatrix();

            // العمود الأيمن
            glPushMatrix();
            glTranslatef(0.95f, 0.0f, 0.0f);
            DrawBox(0.14f, 2.6f, 0.14f, 1.0f, 1.0f, 1.0f);
            glPopMatrix();

            // العارضة العلوية
            glPushMatrix();
            glTranslatef(0.0f, 2.48f, 0.0f);
            DrawBox(2.04f, 0.12f, 0.14f, 1.0f, 1.0f, 1.0f);
            glPopMatrix();
        }
        glPopMatrix();
    }
}

// ===================================================================
//  6) رسم العوائق الشفافة أخيراً (القماشة المعلقة - المحاضرة 6)
// ===================================================================
static void DrawObstaclesTransparent()
{
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING); // لضمان ظهور لون القماشة وشفافيتها بوضوح

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for (int i = 0; i < NUM_OBS; i++)
    {
        if (obsType[i] != OBS_CLOTH) continue;

        glPushMatrix();
        glTranslatef(LANE_X[obsLane[i]], FLOOR_Y, obsZ[i]);

        // القماشة الشفافة (مرفوعة عن الأرض 1.15 وحدة لينزلق اللاعب تحتها)
        glColor4f(0.85f, 0.18f, 0.35f, 0.55f);
        glBegin(GL_QUADS);
        glVertex3f(-0.90f, 1.15f, 0.0f);
        glVertex3f(0.90f, 1.15f, 0.0f);
        glVertex3f(0.90f, 2.48f, 0.0f);
        glVertex3f(-0.90f, 2.48f, 0.0f);
        glEnd();
        glPopMatrix();
    }

    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

static void DrawCoins()
{
    glEnable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    setColor(GOLD);

    for (int i = 0; i < NUM_COINS; i++)
    {
        if (coinCollected[i]) continue;

        glPushMatrix();
        glTranslatef(LANE_X[coinLane[i]], coinY[i], coinZ[i]);
        glRotatef(angle * 2.0f, 0.0f, 1.0f, 0.0f);
        glScalef(0.28f, 0.28f, 0.10f);
        DrawSphere(1.0f);
        glPopMatrix();
    }
}

// ===================================================================
//  دالة الرسم الرئيسية
// ===================================================================
static void DrawGLScene()
{
    player.Draw_UI();

    // 1) الكاميرا الثابتة (المحاضرة 3)
    glLoadIdentity();
    gluLookAt(0.0f, 3.0f, 6.5f,
        0.0f, 1.0f, -15.0f,
        0.0f, 1.0f, 0.0f);

    // 2) الإضاءة والضباب (المحاضرتان 4 و 7)
    SetupLightingAndFog();

    // 3) تحديث حركة العالم
    player.Update();
    UpdateWorld();

    // 4) رسم كل الأجسام المعتمة أولاً
    DrawStreet();
    DrawTrees();
    DrawObstaclesOpaque();
    DrawCoins();
    player.Draw_Player(lightPos);

    // 5) رسم الأجسام الشفافة أخيراً (القماشة الشفافة)
    DrawObstaclesTransparent();

    glDisable(GL_FOG);
    glDisable(GL_LIGHTING);

    if (isGameOver)
    {
        glPushMatrix();
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);   // the blend function
        glEnable(GL_BLEND);
        glTranslated(0, 0, 1);
        glColor4f(1.0f, 0.0f, 0.0f, 0.4f);   // alpha = 0.5
        glScalef(15.0f, 15.0f, 15.0f);
        DrawSquare();
        glDisable(GL_BLEND);
        glPopMatrix();
    }
}