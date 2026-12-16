// particle_play.cpp -- a playing effect: its emitters spawn and its particles move, in fixed steps (on the CPU, or recorded
// for the GPU).
#include "particle_fx.h"
#include "particle_math.h"
#include "perf.h"   // toms::perf: the performance checker (F4)

#include <algorithm>
#include <chrono>
#include <cmath>

namespace toms::fx {

void cEffectInstance::sPool::f_Reserve(int l_iN) {
    m_vPos.resize((size_t)l_iN); m_vVel.resize((size_t)l_iN);
    m_vAge.resize((size_t)l_iN); m_vLife.resize((size_t)l_iN); m_vSize.resize((size_t)l_iN); m_vRot.resize((size_t)l_iN); m_vSpin.resize((size_t)l_iN);
    m_vRadial.resize((size_t)l_iN); m_vTangential.resize((size_t)l_iN);
    m_vColor.resize((size_t)l_iN); m_vFrame.resize((size_t)l_iN);
}

uint32_t cEffectInstance::f_Next() {   // splitmix32
    uint32_t l_uZ = (m_uRng += 0x9E3779B9u);
    l_uZ = (l_uZ ^ (l_uZ >> 16)) * 0x85EBCA6Bu;
    l_uZ = (l_uZ ^ (l_uZ >> 13)) * 0xC2B2AE35u;
    return l_uZ ^ (l_uZ >> 16);
}

float cEffectInstance::f_Rand01() { return float(f_Next() >> 8) * (1.0f / 16777216.0f); }

void cEffectInstance::f_Play(const sEffect* l_pEffect, uint32_t l_uSeed) {
    m_pEffect = l_pEffect;
    m_vPools.clear();
    m_vDrawOrder.clear();
    m_vGpu.clear();   // the previous play's GPU buffers go now (also for play(nullptr))
    m_fTime = 0;
    m_fCarry = 0;
    m_bStopped = false;
    if (!l_pEffect) return;
    if (l_uSeed == 0) l_uSeed = l_pEffect->m_uSeed;
    if (l_uSeed == 0) {
        static uint32_t l_uCounter = 0;
        l_uSeed = uint32_t(std::chrono::steady_clock::now().time_since_epoch().count()) ^ (++l_uCounter * 0x9E3779B9u);
        if (l_uSeed == 0) l_uSeed = 1;
    }
    m_uSeed = l_uSeed;
    m_uRng = l_uSeed;
    m_i64StepIndex = 0;
    m_vPools.resize(l_pEffect->m_vEmitters.size());
    m_vGpu.assign(l_pEffect->m_vEmitters.size(), nullptr);
    for (size_t l_nI = 0; l_nI < m_vPools.size(); l_nI++) {
        const sEmitter& l_oEm = l_pEffect->m_vEmitters[l_nI];
        m_vPools[l_nI].m_vBurstsDone.assign(l_oEm.m_vBursts.size(), 0);
        m_vDrawOrder.push_back(l_nI);
        using Sim = sEmitter::eSimulation;
        const bool l_bWantGpu = l_oEm.m_eSimulation == Sim::Gpu ||
                             (l_oEm.m_eSimulation == Sim::Auto && m_iGpuThreshold > 0 && l_oEm.m_iMaxParticles > m_iGpuThreshold);
        if (l_bWantGpu && m_pGpuRen && m_pGpuRen->f_SupportsGpuParticles()) f_StartGpu(l_nI);   // else (no compute) the CPU
        if (!m_vGpu[l_nI]) m_vPools[l_nI].f_Reserve(std::max(1, l_oEm.m_iMaxParticles));   // a GPU emitter's particles live on the GPU
    }
    std::stable_sort(m_vDrawOrder.begin(), m_vDrawOrder.end(),
                     [&](size_t l_nA, size_t l_nB) { return l_pEffect->m_vEmitters[l_nA].m_iOrder < l_pEffect->m_vEmitters[l_nB].m_iOrder; });
    for (int l_iN = (int)std::lround(l_pEffect->m_fPrewarm / m_fStep); l_iN > 0; l_iN--) f_Step(m_fStep);
}

void cEffectInstance::f_StartGpu(size_t l_nEi) {
    const sEmitter& l_oEm = m_pEffect->m_vEmitters[l_nEi];
    auto l_spG = std::make_shared<sGpu>();
    l_spG->m_pRen = m_pGpuRen;
    l_spG->m_iCapacity = std::max(1, l_oEm.m_iMaxParticles);
    l_spG->m_uId = m_pGpuRen->f_CreateGpuParticles(uint32_t(l_spG->m_iCapacity));
    if (!l_spG->m_uId) {   // no buffers: this emitter stays on the CPU
        l_spG->m_pRen = nullptr;
        m_vGpu[l_nEi] = nullptr;
        return;
    }
    l_spG->m_vFreeSlots.resize(size_t(l_spG->m_iCapacity));
    for (int l_iS = 0; l_iS < l_spG->m_iCapacity; l_iS++) l_spG->m_vFreeSlots[size_t(l_iS)] = l_spG->m_iCapacity - 1 - l_iS;   // slot 0 first
    // The curves as tables over the life (the GPU interpolates between entries).
    constexpr uint32_t l_uN = sGpuParticleFrame::m_uLut;
    l_spG->m_vColorLut.resize(l_uN * 4);
    l_spG->m_vScalarLut.resize(l_uN * 4);
    for (uint32_t l_uI = 0; l_uI < l_uN; l_uI++) {
        const float l_fU = float(l_uI) / float(l_uN - 1);
        const glm::vec4 l_v4Col = l_oEm.m_oColorOverLife.f_At(l_fU, glm::vec4(1.0f));
        for (int l_iK = 0; l_iK < 4; l_iK++) l_spG->m_vColorLut[l_uI * 4 + l_iK] = l_v4Col[l_iK];
        l_spG->m_vScalarLut[l_uI * 4 + 0] = l_oEm.m_oSizeOverLife.f_At(l_fU, 1.0f);
        l_spG->m_vScalarLut[l_uI * 4 + 1] = l_oEm.m_oSpeedOverLife.f_At(l_fU, 1.0f);
        l_spG->m_vScalarLut[l_uI * 4 + 2] = l_oEm.m_oSpinOverLife.f_At(l_fU, 1.0f);
        l_spG->m_vScalarLut[l_uI * 4 + 3] = 0;
    }
    m_vGpu[l_nEi] = l_spG;
}

int cEffectInstance::f_GpuEmitters() const {
    int l_iN = 0;
    for (const auto& l_spG : m_vGpu) l_iN += l_spG != nullptr;
    return l_iN;
}

void cEffectInstance::f_Stop(bool l_bClear) {
    m_bStopped = true;
    if (l_bClear) {
        for (sPool& l_oP : m_vPools) l_oP.m_iCount = 0;
        for (size_t l_nI = 0; l_nI < m_vGpu.size(); l_nI++)
            if (m_vGpu[l_nI]) f_StartGpu(l_nI);   // fresh, empty buffers
    }
}

void cEffectInstance::f_Update(float l_fDt) {
    if (!m_pEffect || l_fDt <= 0) return;
    toms::perf::cScope l_oPerf(toms::perf::section::g_pszUpdateParticles);
    m_fCarry += l_fDt;
    int l_iSteps = int(m_fCarry / m_fStep + 1e-3f);   // 60 x (1/60) is 60 steps despite float error
    if (l_iSteps > m_iMaxSteps) {   // a long hitch: simulate a little, drop the rest
        l_iSteps = m_iMaxSteps;
        m_fCarry = 0;
    } else {
        m_fCarry -= l_iSteps * m_fStep;
    }
    while (l_iSteps-- > 0) f_Step(m_fStep);
}

void cEffectInstance::f_Seek(float l_fT) {
    const sEffect* l_pE = m_pEffect;
    const uint32_t l_uS = m_uSeed;
    const glm::mat3 l_mat3M = m_mat3Transform;
    m_mat3Transform = l_mat3M;
    f_Play(l_pE, l_uS);   // starts at the prewarm time
    for (int l_iN = (int)std::lround((l_fT - m_fTime) / m_fStep); l_iN > 0; l_iN--) f_Step(m_fStep);
}

bool cEffectInstance::f_Emitting() const {
    if (!m_pEffect || m_bStopped) return false;
    if (m_pEffect->m_fDuration <= 0 || m_pEffect->m_bLoop) return true;
    return m_fTime < m_pEffect->m_fDuration;
}

bool cEffectInstance::f_Finished() const { return !f_Emitting() && f_LiveCount() == 0; }

int cEffectInstance::f_LiveCount() const {
    int l_iN = 0;
    for (size_t l_nI = 0; l_nI < m_vPools.size(); l_nI++) l_iN += f_LiveCount(l_nI);
    return l_iN;
}

int cEffectInstance::f_LiveCount(size_t l_nEmitter) const {
    if (l_nEmitter >= m_vPools.size()) return 0;
    if (const sGpu* l_pG = m_vGpu[l_nEmitter].get()) return l_pG->m_iCapacity - int(l_pG->m_vFreeSlots.size());
    return m_vPools[l_nEmitter].m_iCount;
}

namespace {

glm::vec2 f_Rotate(const glm::vec2& l_v2V, float l_fDegrees) {
    const float l_fR = glm::radians(l_fDegrees), l_fC = std::cos(l_fR), l_fS = std::sin(l_fR);
    return {l_v2V.x * l_fC - l_v2V.y * l_fS, l_v2V.x * l_fS + l_v2V.y * l_fC};
}
glm::vec2 f_ApplyLinear(const glm::mat3& l_mat3M, const glm::vec2& l_v2D) { const glm::vec3 l_v3V = l_mat3M * glm::vec3(l_v2D, 0); return {l_v3V.x, l_v3V.y}; }

}  // namespace

void cEffectInstance::f_Spawn(size_t l_nEi, int l_iN) {
    const sEmitter& l_oEm = m_pEffect->m_vEmitters[l_nEi];
    sPool& l_oP = m_vPools[l_nEi];
    sGpu* l_pGpu = m_vGpu[l_nEi].get();
    l_iN = std::min(l_iN, l_pGpu ? int(l_pGpu->m_vFreeSlots.size()) : std::max(1, l_oEm.m_iMaxParticles) - l_oP.m_iCount);
    const sShape& l_oSh = l_oEm.m_oShape;
    for (; l_iN > 0; l_iN--) {
        // Where on the shape, and the direction it leaves in.
        glm::vec2 l_v2At{0, 0};
        float l_fOutAngle = 0;
        bool l_bHasOut = false;
        switch (l_oSh.m_eType) {
        case sShape::Point:
            break;
        case sShape::Line:
            l_v2At = f_Rotate({(f_Rand01() - 0.5f) * l_oSh.m_fLength, 0}, l_oSh.m_fAngle);
            break;
        case sShape::Box:
            if (l_oSh.m_bEdge) {
                const float l_fPer = 2 * (l_oSh.m_fWidth + l_oSh.m_fHeight);
                float l_fD = f_Rand01() * l_fPer;
                if (l_fD < l_oSh.m_fWidth) l_v2At = {l_fD - l_oSh.m_fWidth / 2, -l_oSh.m_fHeight / 2};
                else if ((l_fD -= l_oSh.m_fWidth) < l_oSh.m_fHeight) l_v2At = {l_oSh.m_fWidth / 2, l_fD - l_oSh.m_fHeight / 2};
                else if ((l_fD -= l_oSh.m_fHeight) < l_oSh.m_fWidth) l_v2At = {l_oSh.m_fWidth / 2 - l_fD, l_oSh.m_fHeight / 2};
                else l_v2At = {-l_oSh.m_fWidth / 2, l_oSh.m_fHeight / 2 - (l_fD - l_oSh.m_fWidth)};
            } else {
                l_v2At = {(f_Rand01() - 0.5f) * l_oSh.m_fWidth, (f_Rand01() - 0.5f) * l_oSh.m_fHeight};
            }
            break;
        case sShape::Circle:
        case sShape::Ring: {
            const float l_fA = l_oSh.m_fArcFrom + (l_oSh.m_fArcTo - l_oSh.m_fArcFrom) * f_Rand01();
            const float l_fR = l_oSh.m_eType == sShape::Ring ? l_oSh.m_fRadius - l_oSh.m_fThickness * f_Rand01()
                          : l_oSh.m_bEdge             ? l_oSh.m_fRadius
                                                : l_oSh.m_fRadius * std::sqrt(f_Rand01());
            l_v2At = f_Rotate({l_fR, 0}, l_fA);
            l_fOutAngle = l_fA;
            l_bHasOut = true;
            break;
        }
        }
        float l_fAngle = l_oEm.m_fDirection;
        if (l_oSh.m_bOutward) {
            if (l_bHasOut) l_fAngle = l_fOutAngle;
            else if (l_v2At != glm::vec2(0)) l_fAngle = glm::degrees(std::atan2(l_v2At.y, l_v2At.x));
            else l_fAngle = f_Rand01() * 360.0f;   // a point: every direction
        }
        if (l_oEm.m_fSpread != 0) l_fAngle += l_oEm.m_fSpread * (f_Rand01() * 2 - 1);
        glm::vec2 l_v2Vel = f_Rotate({f_Pick(l_oEm.m_oSpeed), 0}, l_fAngle);
        glm::vec2 l_v2Pos = l_oEm.m_v2Offset + l_v2At;
        if (!l_oEm.m_bLocalSpace) {   // born into the world where the effect is now
            l_v2Pos = f_Apply(m_mat3Transform, l_v2Pos);
            l_v2Vel = f_ApplyLinear(m_mat3Transform, l_v2Vel);
        }
        // The same random values in the same order on both paths: a GPU emitter's particles are
        // the ones the CPU would have made.
        const float l_fLife = std::max(0.001f, f_Pick(l_oEm.m_oLife));
        const float l_fSize = f_Pick(l_oEm.m_oSize), l_fRot = f_Pick(l_oEm.m_oRotation), l_fSpin = f_Pick(l_oEm.m_oSpin);
        const float l_fRadial = f_Pick(l_oEm.m_oRadial), l_fTangential = f_Pick(l_oEm.m_oTangential);
        const glm::vec4 l_v4Color = l_oEm.m_v4Color == l_oEm.m_v4Color2 ? l_oEm.m_v4Color : l_oEm.m_v4Color + (l_oEm.m_v4Color2 - l_oEm.m_v4Color) * f_Rand01();
        const int l_iFrame = l_oEm.m_bRandomFrame && !l_oEm.m_vFrames.empty() ? int(f_Next() % (uint32_t)l_oEm.m_vFrames.size()) : 0;
        if (l_pGpu) {   // a record for the GPU, into a free slot
            const int l_iSlot = l_pGpu->m_vFreeSlots.back();
            l_pGpu->m_vFreeSlots.pop_back();
            // Born in this step, after the steps already waiting for the next draw: it skips those.
            const float l_fAge = -float(l_pGpu->m_uPendingSteps) * m_fStep;
            const float l_arrRec[20] = {l_v2Pos.x, l_v2Pos.y, l_v2Vel.x, l_v2Vel.y, l_fAge, l_fLife, l_fSize, l_fRot, l_fSpin, l_fRadial, l_fTangential, float(l_iFrame),
                                   l_v4Color.r, l_v4Color.g, l_v4Color.b, l_v4Color.a, float(l_iSlot), 0, 0, 0};
            l_pGpu->m_vSpawn.insert(l_pGpu->m_vSpawn.end(), l_arrRec, l_arrRec + 20);
            // It dies in the step where its age reaches its life: the k-th step of its life, k = ceil(life / dt).
            const long long l_i64K = std::max(1LL, (long long)std::ceil(l_fLife / m_fStep - 1e-4));
            l_pGpu->m_oFrees.push({m_i64StepIndex + l_i64K - 1, l_iSlot});
            continue;
        }
        const int l_iI = l_oP.m_iCount++;
        l_oP.m_vPos[(size_t)l_iI] = l_v2Pos;
        l_oP.m_vVel[(size_t)l_iI] = l_v2Vel;
        l_oP.m_vAge[(size_t)l_iI] = 0;
        l_oP.m_vLife[(size_t)l_iI] = l_fLife;
        l_oP.m_vSize[(size_t)l_iI] = l_fSize;
        l_oP.m_vRot[(size_t)l_iI] = l_fRot;
        l_oP.m_vSpin[(size_t)l_iI] = l_fSpin;
        l_oP.m_vRadial[(size_t)l_iI] = l_fRadial;
        l_oP.m_vTangential[(size_t)l_iI] = l_fTangential;
        l_oP.m_vColor[(size_t)l_iI] = l_v4Color;
        l_oP.m_vFrame[(size_t)l_iI] = l_iFrame;
    }
}

void cEffectInstance::f_Step(float l_fDt) {
    const sEffect& l_oFx = *m_pEffect;
    const float l_fT0 = m_fTime, l_fT1 = m_fTime + l_fDt;
    const float l_fEffectEnd = l_oFx.m_fDuration > 0 ? l_oFx.m_fDuration : 1e30f;
    for (size_t l_nEi = 0; l_nEi < l_oFx.m_vEmitters.size(); l_nEi++) {
        const sEmitter& l_oEm = l_oFx.m_vEmitters[l_nEi];
        sPool& l_oP = m_vPools[l_nEi];
        sGpu* l_pGpu = m_vGpu[l_nEi].get();
        if (l_pGpu)   // the slots of particles that die in this step take newborns again
            while (!l_pGpu->m_oFrees.empty() && l_pGpu->m_oFrees.top().first <= m_i64StepIndex) {
                l_pGpu->m_vFreeSlots.push_back(l_pGpu->m_oFrees.top().second);
                l_pGpu->m_oFrees.pop();
            }
        // Emission within the emitter's active window [start, end).
        if (!m_bStopped) {
            const float l_fEnd = std::min(l_fEffectEnd, l_oEm.m_fStop > 0 ? l_oEm.m_fStop : 1e30f);
            const float l_fA = std::max(l_fT0, l_oEm.m_fStart), l_fB = std::min(l_fT1, l_fEnd);
            if (l_fB > l_fA && l_oEm.m_fRate > 0) {
                // The step's length, trimmed only at the window's edges (t1 - t0 drifts with the clock).
                double l_dInside = l_fDt;
                if (l_oEm.m_fStart > l_fT0) l_dInside -= l_oEm.m_fStart - l_fT0;
                if (l_fEnd < l_fT1) l_dInside -= l_fT1 - l_fEnd;
                l_oP.m_dSpawnCarry += double(l_oEm.m_fRate) * l_dInside;
                const int l_iN = int(l_oP.m_dSpawnCarry + 1e-6);   // 60 x (10/60) must give 10, not 9.9999
                l_oP.m_dSpawnCarry -= l_iN;
                f_Spawn(l_nEi, l_iN);
            }
            for (size_t l_nBi = 0; l_nBi < l_oEm.m_vBursts.size(); l_nBi++) {
                const sBurst& l_oBu = l_oEm.m_vBursts[l_nBi];
                const bool l_bRepeats = l_oBu.m_iRepeat != 0 && l_oBu.m_fInterval > 0;
                for (;;) {
                    const int l_iK = l_oP.m_vBurstsDone[l_nBi];
                    if (l_iK > 0 && (!l_bRepeats || (l_oBu.m_iRepeat > 0 && l_iK > l_oBu.m_iRepeat))) break;
                    const float l_fAt = l_oEm.m_fStart + l_oBu.m_fT + (l_bRepeats ? l_iK * l_oBu.m_fInterval : 0.0f);
                    if (l_fAt >= l_fT1 || l_fAt >= l_fEnd) break;
                    l_oP.m_vBurstsDone[l_nBi]++;
                    if (l_fAt >= l_fT0 || l_iK == 0) f_Spawn(l_nEi, (int)std::lround(f_Pick(l_oBu.m_oCount)));
                }
            }
        }
        if (l_pGpu) {   // the GPU simulates it, at the next draw
            l_pGpu->m_uPendingSteps++;
            continue;
        }
        // Simulation; dead particles leave, the rest keep their birth order.
        const glm::vec2 l_v2Origin = l_oEm.m_bLocalSpace ? l_oEm.m_v2Offset : f_Apply(m_mat3Transform, l_oEm.m_v2Offset);
        const float l_fDragMul = l_oEm.m_fDrag > 0 ? std::exp(-l_oEm.m_fDrag * l_fDt) : 1.0f;
        int l_iW = 0;
        for (int l_iI = 0; l_iI < l_oP.m_iCount; l_iI++) {
            const size_t l_nS = (size_t)l_iI;
            const float l_fAge = l_oP.m_vAge[l_nS] + l_fDt;
            if (l_fAge >= l_oP.m_vLife[l_nS]) continue;
            const float l_fU = l_fAge / l_oP.m_vLife[l_nS];
            glm::vec2 l_v2V = l_oP.m_vVel[l_nS] + l_oEm.m_v2Gravity * l_fDt;
            if (l_oP.m_vRadial[l_nS] != 0 || l_oP.m_vTangential[l_nS] != 0) {
                const glm::vec2 l_v2D = l_oP.m_vPos[l_nS] - l_v2Origin;
                const float l_fLen = std::sqrt(l_v2D.x * l_v2D.x + l_v2D.y * l_v2D.y);
                if (l_fLen > 1e-4f) {
                    const glm::vec2 l_v2N = l_v2D / l_fLen;
                    l_v2V += (l_v2N * l_oP.m_vRadial[l_nS] + glm::vec2(-l_v2N.y, l_v2N.x) * l_oP.m_vTangential[l_nS]) * l_fDt;   // (-y, x): clockwise, y down
                }
            }
            l_v2V *= l_fDragMul;
            const size_t l_nO = (size_t)l_iW++;
            l_oP.m_vVel[l_nO] = l_v2V;
            l_oP.m_vPos[l_nO] = l_oP.m_vPos[l_nS] + l_v2V * l_oEm.m_oSpeedOverLife.f_At(l_fU, 1.0f) * l_fDt;
            l_oP.m_vRot[l_nO] = l_oP.m_vRot[l_nS] + l_oP.m_vSpin[l_nS] * l_oEm.m_oSpinOverLife.f_At(l_fU, 1.0f) * l_fDt;
            l_oP.m_vAge[l_nO] = l_fAge;
            if (l_nO != l_nS) {
                l_oP.m_vLife[l_nO] = l_oP.m_vLife[l_nS]; l_oP.m_vSize[l_nO] = l_oP.m_vSize[l_nS]; l_oP.m_vSpin[l_nO] = l_oP.m_vSpin[l_nS];
                l_oP.m_vRadial[l_nO] = l_oP.m_vRadial[l_nS]; l_oP.m_vTangential[l_nO] = l_oP.m_vTangential[l_nS]; l_oP.m_vColor[l_nO] = l_oP.m_vColor[l_nS]; l_oP.m_vFrame[l_nO] = l_oP.m_vFrame[l_nS];
            }
        }
        l_oP.m_iCount = l_iW;
    }
    m_fTime = l_fT1;
    m_i64StepIndex++;
    if (l_oFx.m_bLoop && l_oFx.m_fDuration > 0 && m_fTime >= l_oFx.m_fDuration) {   // start over: bursts fire again
        m_fTime -= l_oFx.m_fDuration;
        for (sPool& l_oP : m_vPools) std::fill(l_oP.m_vBurstsDone.begin(), l_oP.m_vBurstsDone.end(), 0);
    }
}

}  // namespace toms::fx
