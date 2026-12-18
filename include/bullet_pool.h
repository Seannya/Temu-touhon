#pragma once

#include <memory>

#include "raylib.h"

// 玩家子弹：直线匀速运动
struct PlayerBullet {
    Vector2 position;
    Vector2 velocity;
};

// 敌方魔法弹：支持匀速（constantSpeed）与减速（Nemuno 扇形弹）两种弹道，
// 带主人编号（Nemuno 死亡后其弹幕可定时销毁）与擦弹标记。
struct EnemyBullet {
    Vector2 position;
    Vector2 direction;   // 单位方向
    float age = 0.0f;    // 用于速度衰减
    int ownerId = -1;    // 所属 Nemuno
    bool expiring = false;      // 主人死亡后进入销毁倒计时
    float expireTimer = 0.0f;   // 销毁倒计时（仅 expiring 为 true 时生效）
    float speed = 0.0f;         // 恒定速度弹幕的速度（constantSpeed 为 true 时使用）
    bool constantSpeed = false; // true：不随 age 衰减
    bool grazed = false;        // 是否已计入擦弹（每发弹只计一次）
};

// 固定容量对象池：启动时一次性分配 initialCapacity 个连续槽位，运行期零动态分配；
// 若活动对象超过容量则容量翻倍（重新分配并搬移现有对象）。
// 删除采用交换删除：把最后一个活动对象换到被删位置再让 count 减一，O(1) 且无需搬移其余元素。
template <typename T>
class FixedPool {
public:
    explicit FixedPool(int initialCapacity)
        : capacity_(initialCapacity), count_(0), items_(new T[initialCapacity]) {}

    int Count() const { return count_; }
    int Capacity() const { return capacity_; }
    bool Full() const { return count_ >= capacity_; }

    // 取一个空槽位并登记为活动（超出容量时自动倍增）
    T& Add() {
        if (count_ >= capacity_) Grow();
        return items_[count_++];
    }

    // 交换删除：用最后一个活动对象覆盖 index 位置（顺序无关的弹幕适用）
    void RemoveAt(int index) {
        items_[index] = items_[count_ - 1];
        --count_;
    }

    void Clear() { count_ = 0; }

    T& At(int index) { return items_[index]; }
    const T& At(int index) const { return items_[index]; }

private:
    void Grow() {
        const int newCapacity = capacity_ * 2;
        std::unique_ptr<T[]> newItems(new T[newCapacity]);
        for (int i = 0; i < count_; ++i) {
            newItems[i] = items_[i];
        }
        items_ = std::move(newItems);
        capacity_ = newCapacity;
        TraceLog(LOG_INFO, "BulletPool: 容量不足，容量扩展到 %d", newCapacity);
    }

    int capacity_;
    int count_;
    std::unique_ptr<T[]> items_;
};

// 子弹池：统一管理玩家弹与敌弹的生成、运动、出界/过期回收与绘制
class BulletPool {
public:
    static constexpr int kPlayerInitialCapacity = 1024;  // 玩家弹初始容量
    static constexpr int kEnemyInitialCapacity = 8192;   // 敌方弹初始容量（压测目标 1000+ 的余量）

    BulletPool();

    // ---- 玩家子弹 ----
    void SpawnPlayer(Vector2 position, Vector2 velocity);
    void UpdatePlayer(float dt);
    void DrawPlayer() const;
    int  PlayerCount() const { return playerPool_.Count(); }
    int  PlayerCapacity() const { return playerPool_.Capacity(); }
    PlayerBullet& PlayerAt(int index) { return playerPool_.At(index); }
    const PlayerBullet& PlayerAt(int index) const { return playerPool_.At(index); }
    void RemovePlayerAt(int index) { playerPool_.RemoveAt(index); }

    // ---- 敌方子弹 ----
    void SpawnEnemy(const EnemyBullet& bullet);
    void UpdateEnemy(float dt);
    void DrawEnemy() const;
    void ClearEnemy() { enemyPool_.Clear(); }
    // 主人（Nemuno）死亡：其弹幕进入 linger 秒销毁倒计时
    void ExpireOwnerBullets(int ownerId, float linger);
    int  EnemyCount() const { return enemyPool_.Count(); }
    int  EnemyCapacity() const { return enemyPool_.Capacity(); }
    EnemyBullet& EnemyAt(int index) { return enemyPool_.At(index); }
    const EnemyBullet& EnemyAt(int index) const { return enemyPool_.At(index); }
    void RemoveEnemyAt(int index) { enemyPool_.RemoveAt(index); }

private:
    FixedPool<PlayerBullet> playerPool_;
    FixedPool<EnemyBullet> enemyPool_;
};