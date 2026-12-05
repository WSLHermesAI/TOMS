// gltf_physics.h -- rigid-body simulation of a glTF model's KHR_physics_rigid_bodies + KHR_implicit_shapes
// (read by gltf_model into Model::physics), on Jolt Physics. docs/engine/08_GLTF.md §7.
//
//   PhysicsWorld world;
//   pose.updateWorld();
//   world.build(model, pose);         // bodies, colliders, triggers and joints where the pose puts them
//   every frame: pose.apply(...)       (animations, if any; an animated body follows them, as a kinematic body)
//                world.step(dt, pose); // fixed 1/60 s steps; the moving bodies are written into the pose
//
// What the file's data becomes:
//   * a node with `motion` is one rigid body: its own collider plus the colliders of its descendants that have no
//     `motion` of their own (a compound). isKinematic, or a mass of 0, makes it kinematic: it moves at its own
//     velocity and is not pushed. A node with a collider and no `motion` in its ancestry is a static collider.
//   * an animated node (an animation channel on it or an ancestor) is moved by the animation, never by physics.
//   * a `trigger` is a sensor: takeEvents() reports what enters and leaves it (a compound trigger reports its own
//     node). It follows the body it sits in.
//   * a `joint` constrains the body of its node to the body of `connectedNode`; the two nodes are the joint frames.
//     Limits and drives map to a six-degrees-of-freedom constraint, one axis at a time.
// Approximations (Jolt has no direct equivalent): one friction value per body (dynamicFriction), and the
// material / filter of a compound's first collider for the whole body; a limit on 2 or 3 linear axes is a box, not a
// circle / sphere; angular limits are hard (no spring); a dynamic triangle-mesh collider becomes its convex hull; an
// inertia component of 0 ("infinite") becomes a very large one.
#pragma once
#include "gltf_model.h"

#include <glm/glm.hpp>

#include <memory>
#include <string>
#include <vector>

namespace toms::gltf {

// Something entered (enter) or left a trigger. Node indices: the trigger (the compound trigger's node, if it is part
// of one) and the body (the node with `motion`, or the static collider's node).
struct sTriggerEvent {
    int m_iTrigger = -1;
    int m_iOther = -1;
    bool m_bEnter = true;
};

// A box around one body's collision shape, for drawing (PhysicsWorld::debugBoxes).
struct sPhysicsDebugBox {
    glm::mat4 m_mat4World{1.0f};               // the box's centre and rotation
    glm::vec3 m_v3HalfExtents{0.5f};
    enum class eKind { Static, Kinematic, Dynamic, Trigger } m_eKind = eKind::Static;
    bool m_bSleeping = false;
    int m_iNode = -1;
};

class cPhysicsWorld {
public:
    static constexpr float m_fStep = 1.0f / 60.0f;   // the simulation's fixed time step, seconds

    struct sStats {
        int m_iDynamic = 0, m_iKinematic = 0, m_iStatics = 0, m_iTriggers = 0, m_iJoints = 0;
        int m_iAwake = 0;                     // dynamic bodies not asleep
    };

    cPhysicsWorld();
    ~cPhysicsWorld();
    cPhysicsWorld(const cPhysicsWorld&) = delete;
    cPhysicsWorld& operator=(const cPhysicsWorld&) = delete;

    // Creates everything from model.physics at the pose's current world transforms (call pose.updateWorld() first).
    // False (+ error) when the model has no physics. The model must outlive the world.
    bool f_Build(const sModel& l_oModel, const cPose& l_oPose, std::string* l_pError = nullptr);
    void f_Clear();
    bool f_Built() const;

    // Advances by dt seconds in fixed kStep steps (the remainder carries over to the next call), at most maxSteps
    // of them (0 = no limit). Writes every moving body into the pose (local transforms) and updates its world.
    void f_Step(float l_fDt, cPose& l_oPose, int l_iMaxSteps = 8);
    // Writes every moving body into the pose (local transforms + world), without stepping: after something reset the
    // pose (an animation applied from the rest pose), so the bodies stay where the simulation has them.
    void f_WritePose(cPose& l_oPose) const;
    // Simulates from the current time up to `seconds` (no step limit): a frozen time for tests and screenshots.
    void f_SimulateTo(double l_dSeconds, cPose& l_oPose);
    double f_Time() const;                   // simulated seconds since build()
    int f_Steps() const;

    void f_SetGravity(const glm::vec3& l_v3G);   // default (0, -9.81, 0): glTF is metres, +Y up
    glm::vec3 f_Gravity() const;

    std::vector<sTriggerEvent> f_TakeEvents();          // since the last call
    std::vector<int> f_Inside(int l_iTriggerNode) const;  // the bodies (nodes) inside a trigger now

    bool f_IsSleeping(int l_iNode) const;                 // a body node that has come to rest
    glm::vec3 f_LinearVelocity(int l_iNode) const;        // world space, m/s (0 for a node without a body)

    sStats f_Stats() const;
    const std::vector<std::string>& f_Warnings() const;   // what was approximated or skipped when building
    void f_DebugBoxes(std::vector<sPhysicsDebugBox>& l_vOut) const;

private:
    struct sImpl;
    std::unique_ptr<sImpl> m_upImpl;
};

}  // namespace toms::gltf
