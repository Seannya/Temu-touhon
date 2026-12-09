#pragma once

// 所有游戏场景的基类：每帧执行 Update（处理输入/逻辑）与 Draw（渲染）
class Scene {
public:
    virtual ~Scene() = default;

    virtual void Update() = 0;
    virtual void Draw() = 0;
};
