// tests/test_core.cpp
// Standalone tests: smoke test + FixedPool / BulletPool memory-pool unit tests.
//
// This file deliberately does not require a third-party test framework and does
// not modify CMakeLists.txt. To run it, build it as a separate executable and
// link it with src/bullet_pool.cpp and raylib, for example:
//
//   add_executable(test_core tests/test_core.cpp src/bullet_pool.cpp)
//   target_include_directories(test_core PRIVATE include)
//   target_link_libraries(test_core PRIVATE raylib)
//
// Return code 0 means all checks passed.

#include <cmath>
#include <cstdio>

#include "bullet_pool.h"
#include "play_constants.h"
#include "raylib.h"

namespace {

int g_checks = 0;
int g_failures = 0;
const char* g_currentTest = "";

void Check(bool condition, const char* expression, const char* file, int line) {
    ++g_checks;
    if (!condition) {
        ++g_failures;
        std::printf("  [FAIL] %s\n         %s:%d: %s\n", g_currentTest, file, line,
                    expression);
    }
}

bool NearlyEqual(float actual, float expected, float eps) {
    return std::fabs(actual - expected) <= eps;
}

void CheckNear(float actual, float expected, float eps, const char* actualExpression,
               const char* expectedExpression, const char* file, int line) {
    ++g_checks;
    if (!NearlyEqual(actual, expected, eps)) {
        ++g_failures;
        std::printf("  [FAIL] %s\n         %s:%d: %s = %.6f, expected %s = %.6f (eps %.6f)\n",
                    g_currentTest, file, line, actualExpression, actual, expectedExpression,
                    expected, eps);
    }
}

#define CHECK(expression) Check((expression), #expression, __FILE__, __LINE__)
#define CHECK_NEAR(actual, expected, eps) \
    CheckNear((actual), (expected), (eps), #actual, #expected, __FILE__, __LINE__)

void BeginTest(const char* name) {
    g_currentTest = name;
    std::printf("[ TEST ] %s\n", name);
}

struct TestValue {
    int value = 0;
};

// ============================================================
// FixedPool tests
// ============================================================

void TestFixedPoolAddAndFull() {
    BeginTest("FixedPool: add items and report full");

    FixedPool<TestValue> pool(2);
    CHECK(pool.Count() == 0);
    CHECK(pool.Capacity() == 2);
    CHECK(!pool.Full());

    pool.Add().value = 10;
    pool.Add().value = 20;

    CHECK(pool.Count() == 2);
    CHECK(pool.Full());
    CHECK(pool.At(0).value == 10);
    CHECK(pool.At(1).value == 20);
}

void TestFixedPoolGrowPreservesItems() {
    BeginTest("FixedPool: growth preserves existing items");

    FixedPool<TestValue> pool(2);
    for (int i = 0; i < 5; ++i) {
        pool.Add().value = i;
    }

    CHECK(pool.Count() == 5);
    CHECK(pool.Capacity() >= 8);
    CHECK(!pool.Full());

    for (int i = 0; i < 5; ++i) {
        CHECK(pool.At(i).value == i);
    }
}

void TestFixedPoolRemoveAtSwapsLast() {
    BeginTest("FixedPool: RemoveAt swaps in the last item");

    FixedPool<TestValue> pool(4);
    pool.Add().value = 1;
    pool.Add().value = 2;
    pool.Add().value = 3;

    pool.RemoveAt(1);

    CHECK(pool.Count() == 2);
    CHECK(pool.At(0).value == 1);
    CHECK(pool.At(1).value == 3);  // last item moved into the removed slot

    pool.RemoveAt(1);  // removing the current last slot must not corrupt the pool

    CHECK(pool.Count() == 1);
    CHECK(pool.At(0).value == 1);
}

void TestFixedPoolClearAndReuse() {
    BeginTest("FixedPool: Clear resets count and allows reuse");

    FixedPool<TestValue> pool(2);
    pool.Add().value = 1;
    pool.Add().value = 2;
    const int oldCapacity = pool.Capacity();

    pool.Clear();

    CHECK(pool.Count() == 0);
    CHECK(pool.Capacity() == oldCapacity);
    CHECK(!pool.Full());

    pool.Add().value = 42;
    pool.Add().value = 43;

    CHECK(pool.Count() == 2);
    CHECK(pool.At(0).value == 42);
    CHECK(pool.At(1).value == 43);
}

// ============================================================
// BulletPool memory-pool tests
// ============================================================

void TestBulletPoolInitialState() {
    BeginTest("BulletPool: initial empty state and capacities");

    BulletPool pool;
    CHECK(pool.PlayerCount() == 0);
    CHECK(pool.EnemyCount() == 0);
    CHECK(pool.PlayerCapacity() == BulletPool::kPlayerInitialCapacity);
    CHECK(pool.EnemyCapacity() == BulletPool::kEnemyInitialCapacity);
}

void TestBulletPoolPlayerMoveAndCull() {
    BeginTest("BulletPool: player bullet movement and out-of-bounds reclaim");

    BulletPool pool;
    pool.SpawnPlayer(Vector2{kPlayX + 100.0f, kPlayY + 100.0f}, Vector2{120.0f, -80.0f});

    CHECK(pool.PlayerCount() == 1);

    pool.UpdatePlayer(0.5f);

    CHECK(pool.PlayerCount() == 1);
    CHECK_NEAR(pool.PlayerAt(0).position.x, kPlayX + 160.0f, 1e-3f);
    CHECK_NEAR(pool.PlayerAt(0).position.y, kPlayY + 60.0f, 1e-3f);

    // Remove an out-of-bounds bullet at index 0 while an in-bounds bullet follows it.
    // This also checks that swap-delete does not skip the item moved into index 0.
    BulletPool culling;
    culling.SpawnPlayer(Vector2{kPlayX - 30.0f, kPlayY + 100.0f}, Vector2{0.0f, 0.0f});
    culling.SpawnPlayer(Vector2{kPlayX + 100.0f, kPlayY + 100.0f}, Vector2{0.0f, 0.0f});

    CHECK(culling.PlayerCount() == 2);

    culling.UpdatePlayer(0.0f);

    CHECK(culling.PlayerCount() == 1);
    if (culling.PlayerCount() == 1) {
        CHECK_NEAR(culling.PlayerAt(0).position.x, kPlayX + 100.0f, 1e-3f);
        CHECK_NEAR(culling.PlayerAt(0).position.y, kPlayY + 100.0f, 1e-3f);
    }
}

void TestBulletPoolPlayerGrowth() {
    BeginTest("BulletPool: player pool grows beyond initial capacity");

    BulletPool pool;
    const int required = BulletPool::kPlayerInitialCapacity + 1;

    for (int i = 0; i < required; ++i) {
        pool.SpawnPlayer(Vector2{kPlayX + 100.0f, kPlayY + 100.0f}, Vector2{0.0f, 0.0f});
    }

    CHECK(pool.PlayerCount() == required);
    CHECK(pool.PlayerCapacity() == BulletPool::kPlayerInitialCapacity * 2);
    CHECK(pool.PlayerCapacity() >= required);
    CHECK_NEAR(pool.PlayerAt(0).position.x, kPlayX + 100.0f, 1e-3f);
    CHECK_NEAR(pool.PlayerAt(required - 1).position.y, kPlayY + 100.0f, 1e-3f);
}

void TestBulletPoolEnemyMoveAndCull() {
    BeginTest("BulletPool: enemy bullet movement and out-of-bounds reclaim");

    BulletPool pool;
    EnemyBullet bullet{};
    bullet.position = Vector2{kPlayX + 100.0f, kPlayY + 100.0f};
    bullet.direction = Vector2{1.0f, 0.0f};
    bullet.speed = 120.0f;
    bullet.constantSpeed = true;
    bullet.ownerId = 7;
    pool.SpawnEnemy(bullet);

    CHECK(pool.EnemyCount() == 1);

    pool.UpdateEnemy(0.5f);

    CHECK(pool.EnemyCount() == 1);
    CHECK_NEAR(pool.EnemyAt(0).age, 0.5f, 1e-3f);
    CHECK_NEAR(pool.EnemyAt(0).position.x, kPlayX + 160.0f, 1e-3f);

    EnemyBullet outside{};
    outside.position = Vector2{kPlayX - 30.0f, kPlayY + 100.0f};
    outside.direction = Vector2{0.0f, 0.0f};
    outside.speed = 0.0f;
    outside.constantSpeed = true;
    pool.SpawnEnemy(outside);

    CHECK(pool.EnemyCount() == 2);

    pool.UpdateEnemy(0.0f);

    CHECK(pool.EnemyCount() == 1);
    if (pool.EnemyCount() == 1) {
        CHECK(pool.EnemyAt(0).ownerId == 7);
    }
}

void TestBulletPoolOwnerExpiry() {
    BeginTest("BulletPool: owner bullets expire while other bullets survive");

    BulletPool pool;

    EnemyBullet ownerOne{};
    ownerOne.position = Vector2{kPlayX + 100.0f, kPlayY + 100.0f};
    ownerOne.direction = Vector2{0.0f, 0.0f};
    ownerOne.speed = 0.0f;
    ownerOne.constantSpeed = true;
    ownerOne.ownerId = 1;

    EnemyBullet ownerTwo{};
    ownerTwo.position = Vector2{kPlayX + 140.0f, kPlayY + 100.0f};
    ownerTwo.direction = Vector2{0.0f, 0.0f};
    ownerTwo.speed = 0.0f;
    ownerTwo.constantSpeed = true;
    ownerTwo.ownerId = 2;

    pool.SpawnEnemy(ownerOne);
    pool.SpawnEnemy(ownerTwo);
    pool.ExpireOwnerBullets(1, 1.0f);

    CHECK(pool.EnemyCount() == 2);
    CHECK(pool.EnemyAt(0).expiring);
    CHECK(!pool.EnemyAt(1).expiring);

    pool.UpdateEnemy(0.5f);

    CHECK(pool.EnemyCount() == 2);
    CHECK_NEAR(pool.EnemyAt(0).expireTimer, 0.5f, 1e-3f);
    CHECK_NEAR(pool.EnemyAt(1).expireTimer, 0.0f, 1e-3f);

    pool.UpdateEnemy(0.6f);

    CHECK(pool.EnemyCount() == 1);
    if (pool.EnemyCount() == 1) {
        CHECK(pool.EnemyAt(0).ownerId == 2);
        CHECK(!pool.EnemyAt(0).expiring);
        CHECK_NEAR(pool.EnemyAt(0).expireTimer, 0.0f, 1e-3f);
    }

    pool.ClearEnemy();
    CHECK(pool.EnemyCount() == 0);
}

// ============================================================
// Smoke test
// ============================================================

void TestSmokeWindowAndRenderTexture() {
    BeginTest("Smoke: raylib hidden window and render texture");

    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(160, 120, "temu-touhon smoke test");

    if (!IsWindowReady()) {
        CHECK(IsWindowReady());
        return;
    }

    CHECK(GetScreenWidth() == 160);
    CHECK(GetScreenHeight() == 120);

    RenderTexture2D canvas = LoadRenderTexture(160, 120);
    CHECK(canvas.id > 0);
    CHECK(canvas.texture.id > 0);

    if (canvas.id > 0) {
        BeginTextureMode(canvas);
        ClearBackground(BLACK);
        EndTextureMode();
        UnloadRenderTexture(canvas);
    }

    BeginDrawing();
    ClearBackground(BLACK);
    EndDrawing();

    CloseWindow();
}

}  // namespace

int main() {
    TestFixedPoolAddAndFull();
    TestFixedPoolGrowPreservesItems();
    TestFixedPoolRemoveAtSwapsLast();
    TestFixedPoolClearAndReuse();

    TestBulletPoolInitialState();
    TestBulletPoolPlayerMoveAndCull();
    TestBulletPoolPlayerGrowth();
    TestBulletPoolEnemyMoveAndCull();
    TestBulletPoolOwnerExpiry();

    TestSmokeWindowAndRenderTexture();

    std::printf("\n%d checks run, %d failed\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
