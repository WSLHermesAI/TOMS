// particle_json.cpp -- a .particle file read from JSON (a field it does not know is an error) and written back.
#include "particle_fx.h"

#include <json.hpp>

#include <stdexcept>

using nlohmann::json;

namespace toms::fx {

namespace {

[[noreturn]] void f_Fail(const std::string& l_strWhere, const std::string& l_strWhat) { throw std::runtime_error(l_strWhere + ": " + l_strWhat); }

// Unknown fields are errors: a typo ("colour") would otherwise silently do nothing.
void f_OnlyKnown(const json& l_jJ, std::initializer_list<const char*> l_oKnown, const std::string& l_strWhere) {
    if (!l_jJ.is_object()) f_Fail(l_strWhere, "must be an object");
    for (auto l_oIt = l_jJ.begin(); l_oIt != l_jJ.end(); ++l_oIt) {
        bool l_bOk = false;
        for (const char* l_pszK : l_oKnown) l_bOk |= l_oIt.key() == l_pszK;
        if (!l_bOk) f_Fail(l_strWhere, "unknown field '" + l_oIt.key() + "'");
    }
}

float f_Num(const json& l_jJ, const std::string& l_strWhere) {
    if (!l_jJ.is_number()) f_Fail(l_strWhere, "must be a number");
    return l_jJ.get<float>();
}

sRange f_RangeFrom(const json& l_jJ, const std::string& l_strWhere) {
    if (l_jJ.is_number()) return sRange(l_jJ.get<float>());
    if (l_jJ.is_array() && l_jJ.size() == 2 && l_jJ[0].is_number() && l_jJ[1].is_number()) return sRange(l_jJ[0].get<float>(), l_jJ[1].get<float>());
    f_Fail(l_strWhere, "must be a number or [min, max]");
}

glm::vec2 f_Vec2From(const json& l_jJ, const std::string& l_strWhere) {
    if (!l_jJ.is_array() || l_jJ.size() != 2) f_Fail(l_strWhere, "must be [x, y]");
    return {f_Num(l_jJ[0], l_strWhere), f_Num(l_jJ[1], l_strWhere)};
}

glm::vec4 f_ColorFrom(const json& l_jJ, const std::string& l_strWhere) {
    if (!l_jJ.is_array() || l_jJ.size() != 4) f_Fail(l_strWhere, "must be [r, g, b, a] (0..1)");
    return {f_Num(l_jJ[0], l_strWhere), f_Num(l_jJ[1], l_strWhere), f_Num(l_jJ[2], l_strWhere), f_Num(l_jJ[3], l_strWhere)};
}

void f_EaseFrom(const json& l_jJ, sEase& l_oE, const std::string& l_strWhere) {
    if (l_jJ.is_string()) {
        if (!toms::anim::f_ParseEase(l_jJ.get<std::string>(), l_oE)) f_Fail(l_strWhere, "unknown ease '" + l_jJ.get<std::string>() + "'");
    } else if (l_jJ.is_array() && l_jJ.size() == 4) {
        l_oE.m_iKind = sEase::m_iBezier;
        for (int l_iI = 0; l_iI < 4; l_iI++) l_oE.m_arrBezier[l_iI] = f_Num(l_jJ[l_iI], l_strWhere);
    } else {
        f_Fail(l_strWhere, "ease must be a name or [x1, y1, x2, y2]");
    }
}

template <class T, class F> void f_CurveFrom(const json& l_jJ, sCurve<T>& l_oC, F l_oValue, const std::string& l_strWhere) {
    if (!l_jJ.is_array()) f_Fail(l_strWhere, "must be a list of {\"t\", \"v\"} keys");
    for (const json& l_jK : l_jJ) {
        f_OnlyKnown(l_jK, {"t", "v", "ease"}, l_strWhere);
        if (!l_jK.contains("t") || !l_jK.contains("v")) f_Fail(l_strWhere, "a key needs \"t\" and \"v\"");
        sCurveKey<T> l_oKey;
        l_oKey.m_fT = f_Num(l_jK["t"], l_strWhere);
        l_oKey.m_oV = l_oValue(l_jK["v"], l_strWhere);
        if (l_jK.contains("ease")) f_EaseFrom(l_jK["ease"], l_oKey.m_oEase, l_strWhere);
        l_oC.m_vKeys.push_back(l_oKey);
    }
    std::stable_sort(l_oC.m_vKeys.begin(), l_oC.m_vKeys.end(), [](const sCurveKey<T>& l_oA, const sCurveKey<T>& l_oB) { return l_oA.m_fT < l_oB.m_fT; });
}

void f_EmitterFrom(const json& l_jJ, sEmitter& l_oE, const std::string& l_strEffectName) {
    f_OnlyKnown(l_jJ, {"name", "offset", "start", "stop", "space", "maxParticles", "emission", "shape", "life", "direction",
                  "spread", "speed", "size", "rotation", "spin", "color", "sprite", "overLife", "forces", "flipbook",
                  "render", "simulation"},
              l_strEffectName + "/?");
    l_oE.m_strName = l_jJ.value("name", std::string());
    const std::string l_strW = l_strEffectName + "/" + l_oE.m_strName;
    if (l_jJ.contains("offset")) l_oE.m_v2Offset = f_Vec2From(l_jJ["offset"], l_strW + ".offset");
    if (l_jJ.contains("start")) l_oE.m_fStart = f_Num(l_jJ["start"], l_strW + ".start");
    if (l_jJ.contains("stop")) l_oE.m_fStop = f_Num(l_jJ["stop"], l_strW + ".stop");
    if (l_jJ.contains("space")) {
        const std::string l_strS = l_jJ["space"].is_string() ? l_jJ["space"].get<std::string>() : std::string();
        if (l_strS != "world" && l_strS != "local") f_Fail(l_strW + ".space", "must be \"world\" or \"local\"");
        l_oE.m_bLocalSpace = l_strS == "local";
    }
    if (l_jJ.contains("maxParticles")) l_oE.m_iMaxParticles = (int)f_Num(l_jJ["maxParticles"], l_strW + ".maxParticles");
    if (l_jJ.contains("simulation")) {
        const std::string l_strS = l_jJ["simulation"].is_string() ? l_jJ["simulation"].get<std::string>() : std::string();
        if (l_strS != "auto" && l_strS != "cpu" && l_strS != "gpu") f_Fail(l_strW + ".simulation", "must be \"auto\", \"cpu\" or \"gpu\"");
        l_oE.m_eSimulation = l_strS == "gpu" ? sEmitter::eSimulation::Gpu : l_strS == "cpu" ? sEmitter::eSimulation::Cpu : sEmitter::eSimulation::Auto;
    }
    if (l_jJ.contains("emission")) {
        const json& l_jEm = l_jJ["emission"];
        f_OnlyKnown(l_jEm, {"rate", "bursts"}, l_strW + ".emission");
        if (l_jEm.contains("rate")) l_oE.m_fRate = f_Num(l_jEm["rate"], l_strW + ".emission.rate");
        for (const json& l_jB : l_jEm.value("bursts", json::array())) {
            f_OnlyKnown(l_jB, {"t", "count", "repeat", "interval"}, l_strW + ".emission.bursts");
            sBurst l_oBurst;
            if (l_jB.contains("t")) l_oBurst.m_fT = f_Num(l_jB["t"], l_strW + ".bursts.t");
            if (l_jB.contains("count")) l_oBurst.m_oCount = f_RangeFrom(l_jB["count"], l_strW + ".bursts.count");
            if (l_jB.contains("repeat")) l_oBurst.m_iRepeat = (int)f_Num(l_jB["repeat"], l_strW + ".bursts.repeat");
            if (l_jB.contains("interval")) l_oBurst.m_fInterval = f_Num(l_jB["interval"], l_strW + ".bursts.interval");
            l_oE.m_vBursts.push_back(l_oBurst);
        }
    }
    if (l_jJ.contains("shape")) {
        const json& l_jS = l_jJ["shape"];
        const std::string l_strSw = l_strW + ".shape";
        f_OnlyKnown(l_jS, {"type", "length", "angle", "size", "radius", "thickness", "arc", "edge", "outward"}, l_strSw);
        const std::string l_strType = l_jS.value("type", std::string("point"));
        int l_iT = -1;
        for (int l_iI = 0; l_iI < 5; l_iI++)
            if (l_strType == f_ShapeName(sShape::eType(l_iI))) l_iT = l_iI;
        if (l_iT < 0) f_Fail(l_strSw, "type must be point, line, box, circle or ring");
        l_oE.m_oShape.m_eType = sShape::eType(l_iT);
        if (l_jS.contains("length")) l_oE.m_oShape.m_fLength = f_Num(l_jS["length"], l_strSw);
        if (l_jS.contains("angle")) l_oE.m_oShape.m_fAngle = f_Num(l_jS["angle"], l_strSw);
        if (l_jS.contains("size")) { const glm::vec2 l_v2V = f_Vec2From(l_jS["size"], l_strSw + ".size"); l_oE.m_oShape.m_fWidth = l_v2V.x; l_oE.m_oShape.m_fHeight = l_v2V.y; }
        if (l_jS.contains("radius")) l_oE.m_oShape.m_fRadius = f_Num(l_jS["radius"], l_strSw);
        if (l_jS.contains("thickness")) l_oE.m_oShape.m_fThickness = f_Num(l_jS["thickness"], l_strSw);
        if (l_jS.contains("arc")) { const glm::vec2 l_v2V = f_Vec2From(l_jS["arc"], l_strSw + ".arc"); l_oE.m_oShape.m_fArcFrom = l_v2V.x; l_oE.m_oShape.m_fArcTo = l_v2V.y; }
        if (l_jS.contains("edge")) l_oE.m_oShape.m_bEdge = l_jS["edge"].get<bool>();
        if (l_jS.contains("outward")) l_oE.m_oShape.m_bOutward = l_jS["outward"].get<bool>();
    }
    if (l_jJ.contains("life")) l_oE.m_oLife = f_RangeFrom(l_jJ["life"], l_strW + ".life");
    if (l_jJ.contains("direction")) l_oE.m_fDirection = f_Num(l_jJ["direction"], l_strW + ".direction");
    if (l_jJ.contains("spread")) l_oE.m_fSpread = f_Num(l_jJ["spread"], l_strW + ".spread");
    if (l_jJ.contains("speed")) l_oE.m_oSpeed = f_RangeFrom(l_jJ["speed"], l_strW + ".speed");
    if (l_jJ.contains("size")) l_oE.m_oSize = f_RangeFrom(l_jJ["size"], l_strW + ".size");
    if (l_jJ.contains("rotation")) l_oE.m_oRotation = f_RangeFrom(l_jJ["rotation"], l_strW + ".rotation");
    if (l_jJ.contains("spin")) l_oE.m_oSpin = f_RangeFrom(l_jJ["spin"], l_strW + ".spin");
    if (l_jJ.contains("color")) {   // one colour, or two to pick between
        const json& l_jC = l_jJ["color"];
        if (l_jC.is_array() && l_jC.size() == 2 && l_jC[0].is_array()) {
            l_oE.m_v4Color = f_ColorFrom(l_jC[0], l_strW + ".color");
            l_oE.m_v4Color2 = f_ColorFrom(l_jC[1], l_strW + ".color");
        } else {
            l_oE.m_v4Color = l_oE.m_v4Color2 = f_ColorFrom(l_jC, l_strW + ".color");
        }
    }
    if (l_jJ.contains("sprite")) l_oE.m_strSprite = l_jJ["sprite"].get<std::string>();
    if (l_jJ.contains("overLife")) {
        const json& l_jO = l_jJ["overLife"];
        f_OnlyKnown(l_jO, {"color", "size", "speed", "spin"}, l_strW + ".overLife");
        auto l_fnF = [](const json& l_jV, const std::string& l_strWhere) { return f_Num(l_jV, l_strWhere); };
        if (l_jO.contains("color")) f_CurveFrom(l_jO["color"], l_oE.m_oColorOverLife, f_ColorFrom, l_strW + ".overLife.color");
        if (l_jO.contains("size")) f_CurveFrom(l_jO["size"], l_oE.m_oSizeOverLife, l_fnF, l_strW + ".overLife.size");
        if (l_jO.contains("speed")) f_CurveFrom(l_jO["speed"], l_oE.m_oSpeedOverLife, l_fnF, l_strW + ".overLife.speed");
        if (l_jO.contains("spin")) f_CurveFrom(l_jO["spin"], l_oE.m_oSpinOverLife, l_fnF, l_strW + ".overLife.spin");
    }
    if (l_jJ.contains("forces")) {
        const json& l_jF = l_jJ["forces"];
        f_OnlyKnown(l_jF, {"gravity", "drag", "radial", "tangential"}, l_strW + ".forces");
        if (l_jF.contains("gravity")) l_oE.m_v2Gravity = f_Vec2From(l_jF["gravity"], l_strW + ".forces.gravity");
        if (l_jF.contains("drag")) l_oE.m_fDrag = f_Num(l_jF["drag"], l_strW + ".forces.drag");
        if (l_jF.contains("radial")) l_oE.m_oRadial = f_RangeFrom(l_jF["radial"], l_strW + ".forces.radial");
        if (l_jF.contains("tangential")) l_oE.m_oTangential = f_RangeFrom(l_jF["tangential"], l_strW + ".forces.tangential");
    }
    if (l_jJ.contains("flipbook")) {
        const json& l_jF = l_jJ["flipbook"];
        f_OnlyKnown(l_jF, {"frames", "mode", "fps", "randomStart"}, l_strW + ".flipbook");
        for (const json& l_jFr : l_jF.value("frames", json::array())) l_oE.m_vFrames.push_back(l_jFr.get<std::string>());
        const std::string l_strMode = l_jF.value("mode", std::string("overLife"));
        if (l_strMode != "overLife" && l_strMode != "fps") f_Fail(l_strW + ".flipbook.mode", "must be \"overLife\" or \"fps\"");
        l_oE.m_bFramesByFps = l_strMode == "fps";
        if (l_jF.contains("fps")) l_oE.m_fFps = f_Num(l_jF["fps"], l_strW + ".flipbook.fps");
        l_oE.m_bRandomFrame = l_jF.value("randomStart", false);
    }
    if (l_jJ.contains("render")) {
        const json& l_jR = l_jJ["render"];
        f_OnlyKnown(l_jR, {"blend", "order", "alignToVelocity", "oldestOnTop"}, l_strW + ".render");
        if (l_jR.contains("blend")) {
            const json& l_jB = l_jR["blend"];
            if (l_jB.is_string()) {
                if (!sBlend::f_FromPreset(l_jB.get<std::string>(), l_oE.m_oBlend))
                    f_Fail(l_strW + ".render.blend", "unknown preset '" + l_jB.get<std::string>() + "' (normal, add, multiply, screen)");
            } else {
                f_OnlyKnown(l_jB, {"src", "dst"}, l_strW + ".render.blend");
                if (!l_jB.contains("src") || !l_jB.contains("dst") ||
                    !sBlend::f_FactorFromName(l_jB["src"].get<std::string>(), l_oE.m_oBlend.m_eSrc) ||
                    !sBlend::f_FactorFromName(l_jB["dst"].get<std::string>(), l_oE.m_oBlend.m_eDst))
                    f_Fail(l_strW + ".render.blend", "needs \"src\" and \"dst\" factors (zero, one, srcColor, invSrcColor, srcAlpha, "
                                              "invSrcAlpha, dstColor, invDstColor, dstAlpha, invDstAlpha)");
            }
        }
        if (l_jR.contains("order")) l_oE.m_iOrder = (int)f_Num(l_jR["order"], l_strW + ".render.order");
        l_oE.m_bAlignToVelocity = l_jR.value("alignToVelocity", false);
        l_oE.m_bOldestOnTop = l_jR.value("oldestOnTop", false);
    }
}

json f_RangeJson(const sRange& l_oR) { return l_oR.f_Fixed() ? json(l_oR.m_fMin) : json::array({l_oR.m_fMin, l_oR.m_fMax}); }
json f_VecJson(const glm::vec2& l_v2V) { return json::array({l_v2V.x, l_v2V.y}); }
json f_VecJson(const glm::vec4& l_v4V) { return json::array({l_v4V.x, l_v4V.y, l_v4V.z, l_v4V.w}); }
json f_VecOrNum(float l_fV) { return json(l_fV); }
json f_VecOrNum(const glm::vec4& l_v4V) { return f_VecJson(l_v4V); }

template <class T> json f_CurveJson(const sCurve<T>& l_oC) {
    json l_jA = json::array();
    for (const sCurveKey<T>& l_oK : l_oC.m_vKeys) {
        json l_jO{{"t", l_oK.m_fT}, {"v", f_VecOrNum(l_oK.m_oV)}};
        if (!l_oK.m_oEase.f_IsLinear()) {
            if (l_oK.m_oEase.m_iKind == sEase::m_iBezier)
                l_jO["ease"] = json::array({l_oK.m_oEase.m_arrBezier[0], l_oK.m_oEase.m_arrBezier[1], l_oK.m_oEase.m_arrBezier[2], l_oK.m_oEase.m_arrBezier[3]});
            else
                l_jO["ease"] = toms::anim::f_EaseName(l_oK.m_oEase);
        }
        l_jA.push_back(l_jO);
    }
    return l_jA;
}

json f_EmitterJson(const sEmitter& l_oE) {
    const sEmitter l_oD;   // defaults are left out
    json l_jJ;
    l_jJ["name"] = l_oE.m_strName;
    if (l_oE.m_v2Offset != l_oD.m_v2Offset) l_jJ["offset"] = f_VecJson(l_oE.m_v2Offset);
    if (l_oE.m_fStart != l_oD.m_fStart) l_jJ["start"] = l_oE.m_fStart;
    if (l_oE.m_fStop != l_oD.m_fStop) l_jJ["stop"] = l_oE.m_fStop;
    if (l_oE.m_bLocalSpace) l_jJ["space"] = "local";
    if (l_oE.m_iMaxParticles != l_oD.m_iMaxParticles) l_jJ["maxParticles"] = l_oE.m_iMaxParticles;
    if (l_oE.m_eSimulation != l_oD.m_eSimulation) l_jJ["simulation"] = f_SimulationName(l_oE.m_eSimulation);
    json l_jEm = json::object();
    if (l_oE.m_fRate != l_oD.m_fRate) l_jEm["rate"] = l_oE.m_fRate;
    if (!l_oE.m_vBursts.empty()) {
        l_jEm["bursts"] = json::array();
        for (const sBurst& l_oB : l_oE.m_vBursts) {
            json l_jBj{{"t", l_oB.m_fT}, {"count", f_RangeJson(l_oB.m_oCount)}};
            if (l_oB.m_iRepeat != 0) { l_jBj["repeat"] = l_oB.m_iRepeat; l_jBj["interval"] = l_oB.m_fInterval; }
            l_jEm["bursts"].push_back(l_jBj);
        }
    }
    if (!l_jEm.empty()) l_jJ["emission"] = l_jEm;
    if (l_oE.m_oShape.m_eType != sShape::Point || l_oE.m_oShape.m_bOutward) {
        const sShape& l_oS = l_oE.m_oShape;
        json l_jSj{{"type", f_ShapeName(l_oS.m_eType)}};
        if (l_oS.m_eType == sShape::Line) { l_jSj["length"] = l_oS.m_fLength; if (l_oS.m_fAngle != 0) l_jSj["angle"] = l_oS.m_fAngle; }
        if (l_oS.m_eType == sShape::Box) l_jSj["size"] = json::array({l_oS.m_fWidth, l_oS.m_fHeight});
        if (l_oS.m_eType == sShape::Circle || l_oS.m_eType == sShape::Ring) {
            l_jSj["radius"] = l_oS.m_fRadius;
            if (l_oS.m_eType == sShape::Ring) l_jSj["thickness"] = l_oS.m_fThickness;
            if (l_oS.m_fArcFrom != 0 || l_oS.m_fArcTo != 360) l_jSj["arc"] = json::array({l_oS.m_fArcFrom, l_oS.m_fArcTo});
        }
        if (l_oS.m_bEdge) l_jSj["edge"] = true;
        if (l_oS.m_bOutward) l_jSj["outward"] = true;
        l_jJ["shape"] = l_jSj;
    }
    if (!(l_oE.m_oLife == l_oD.m_oLife)) l_jJ["life"] = f_RangeJson(l_oE.m_oLife);
    if (l_oE.m_fDirection != l_oD.m_fDirection) l_jJ["direction"] = l_oE.m_fDirection;
    if (l_oE.m_fSpread != l_oD.m_fSpread) l_jJ["spread"] = l_oE.m_fSpread;
    if (!(l_oE.m_oSpeed == l_oD.m_oSpeed)) l_jJ["speed"] = f_RangeJson(l_oE.m_oSpeed);
    if (!(l_oE.m_oSize == l_oD.m_oSize)) l_jJ["size"] = f_RangeJson(l_oE.m_oSize);
    if (!(l_oE.m_oRotation == l_oD.m_oRotation)) l_jJ["rotation"] = f_RangeJson(l_oE.m_oRotation);
    if (!(l_oE.m_oSpin == l_oD.m_oSpin)) l_jJ["spin"] = f_RangeJson(l_oE.m_oSpin);
    if (l_oE.m_v4Color != l_oE.m_v4Color2) l_jJ["color"] = json::array({f_VecJson(l_oE.m_v4Color), f_VecJson(l_oE.m_v4Color2)});
    else if (l_oE.m_v4Color != l_oD.m_v4Color) l_jJ["color"] = f_VecJson(l_oE.m_v4Color);
    if (!l_oE.m_strSprite.empty()) l_jJ["sprite"] = l_oE.m_strSprite;
    json l_jO = json::object();
    if (!l_oE.m_oColorOverLife.f_Empty()) l_jO["color"] = f_CurveJson(l_oE.m_oColorOverLife);
    if (!l_oE.m_oSizeOverLife.f_Empty()) l_jO["size"] = f_CurveJson(l_oE.m_oSizeOverLife);
    if (!l_oE.m_oSpeedOverLife.f_Empty()) l_jO["speed"] = f_CurveJson(l_oE.m_oSpeedOverLife);
    if (!l_oE.m_oSpinOverLife.f_Empty()) l_jO["spin"] = f_CurveJson(l_oE.m_oSpinOverLife);
    if (!l_jO.empty()) l_jJ["overLife"] = l_jO;
    json l_jF = json::object();
    if (l_oE.m_v2Gravity != l_oD.m_v2Gravity) l_jF["gravity"] = f_VecJson(l_oE.m_v2Gravity);
    if (l_oE.m_fDrag != l_oD.m_fDrag) l_jF["drag"] = l_oE.m_fDrag;
    if (!(l_oE.m_oRadial == l_oD.m_oRadial)) l_jF["radial"] = f_RangeJson(l_oE.m_oRadial);
    if (!(l_oE.m_oTangential == l_oD.m_oTangential)) l_jF["tangential"] = f_RangeJson(l_oE.m_oTangential);
    if (!l_jF.empty()) l_jJ["forces"] = l_jF;
    if (!l_oE.m_vFrames.empty()) {
        json l_jFb{{"frames", l_oE.m_vFrames}};
        if (l_oE.m_bFramesByFps) { l_jFb["mode"] = "fps"; l_jFb["fps"] = l_oE.m_fFps; }
        if (l_oE.m_bRandomFrame) l_jFb["randomStart"] = true;
        l_jJ["flipbook"] = l_jFb;
    }
    json l_jR = json::object();
    if (l_oE.m_oBlend != l_oD.m_oBlend) {
        const std::string l_strPreset = l_oE.m_oBlend.f_PresetName();
        l_jR["blend"] = l_strPreset.empty() ? json{{"src", sBlend::f_FactorName(l_oE.m_oBlend.m_eSrc)}, {"dst", sBlend::f_FactorName(l_oE.m_oBlend.m_eDst)}}
                                    : json(l_strPreset);
    }
    if (l_oE.m_iOrder != l_oD.m_iOrder) l_jR["order"] = l_oE.m_iOrder;
    if (l_oE.m_bAlignToVelocity) l_jR["alignToVelocity"] = true;
    if (l_oE.m_bOldestOnTop) l_jR["oldestOnTop"] = true;
    if (!l_jR.empty()) l_jJ["render"] = l_jR;
    return l_jJ;
}

}  // namespace

bool f_ParseParticles(const std::string& l_strText, sParticleFile& l_oOut, std::string* l_pErr) {
    try {
        const json l_jJ = json::parse(l_strText);
        f_OnlyKnown(l_jJ, {"version", "atlases", "effects"}, "file");
        sParticleFile l_oF;
        l_oF.m_iVersion = l_jJ.value("version", 1);
        for (const json& l_jA : l_jJ.value("atlases", json::array())) {
            toms::anim::sAtlasRef l_oR;
            if (l_jA.is_string()) l_oR.m_strPath = l_jA.get<std::string>();
            else { l_oR.m_strPath = l_jA.at("path").get<std::string>(); l_oR.m_strId = l_jA.value("id", std::string()); }
            if (l_oR.m_strId.empty()) l_oR.m_strId = toms::anim::f_DefaultAtlasId(l_oR.m_strPath);
            for (const toms::anim::sAtlasRef& l_oO : l_oF.m_vAtlases)
                if (l_oO.m_strId == l_oR.m_strId) f_Fail("atlases", "two atlases have the id '" + l_oR.m_strId + "': give one an \"id\"");
            l_oF.m_vAtlases.push_back(l_oR);
        }
        for (const json& l_jEj : l_jJ.value("effects", json::array())) {
            f_OnlyKnown(l_jEj, {"name", "duration", "loop", "prewarm", "seed", "emitters"}, "effect");
            sEffect l_oE;
            l_oE.m_strName = l_jEj.value("name", std::string());
            if (l_jEj.contains("duration")) l_oE.m_fDuration = f_Num(l_jEj["duration"], l_oE.m_strName + ".duration");
            l_oE.m_bLoop = l_jEj.value("loop", false);
            if (l_jEj.contains("prewarm")) l_oE.m_fPrewarm = f_Num(l_jEj["prewarm"], l_oE.m_strName + ".prewarm");
            l_oE.m_uSeed = l_jEj.value("seed", 0u);
            for (const json& l_jEm : l_jEj.value("emitters", json::array())) {
                l_oE.m_vEmitters.emplace_back();
                f_EmitterFrom(l_jEm, l_oE.m_vEmitters.back(), l_oE.m_strName);
            }
            l_oF.m_vEffects.push_back(std::move(l_oE));
        }
        l_oOut = std::move(l_oF);
        return true;
    } catch (const std::exception& l_oE) {
        if (l_pErr) *l_pErr = l_oE.what();
        return false;
    }
}

std::string f_ParticlesToJson(const sParticleFile& l_oF) {
    // One emitter a line, no other spaces: a line for every number made battle.particle 1.1 MB (docs/engine/07 §3). The tools
    // write the same (tools/particle/particle_file.py).
    std::string l_strOut = "{\n \"version\":" + std::to_string(l_oF.m_iVersion) + ",\n";
    if (!l_oF.m_vAtlases.empty()) {
        json l_jA = json::array();
        for (const toms::anim::sAtlasRef& l_oR : l_oF.m_vAtlases) {
            if (l_oR.m_strId == toms::anim::f_DefaultAtlasId(l_oR.m_strPath)) l_jA.push_back(l_oR.m_strPath);
            else l_jA.push_back({{"id", l_oR.m_strId}, {"path", l_oR.m_strPath}});
        }
        l_strOut += " \"atlases\":" + l_jA.dump() + ",\n";
    }
    l_strOut += " \"effects\":[";
    const char* l_pszBefore = "\n";
    for (const sEffect& l_oE : l_oF.m_vEffects) {
        json l_jEj{{"name", l_oE.m_strName}};
        if (l_oE.m_fDuration != 0) l_jEj["duration"] = l_oE.m_fDuration;
        if (l_oE.m_bLoop) l_jEj["loop"] = true;
        if (l_oE.m_fPrewarm != 0) l_jEj["prewarm"] = l_oE.m_fPrewarm;
        if (l_oE.m_uSeed != 0) l_jEj["seed"] = l_oE.m_uSeed;
        std::string l_strHead = l_jEj.dump();
        l_strHead.pop_back();   // its "}": the emitters go in before it
        l_strOut += l_pszBefore + ("  " + l_strHead) + ",\"emitters\":[";
        for (size_t l_nI = 0; l_nI < l_oE.m_vEmitters.size(); l_nI++) l_strOut += (l_nI ? ",\n   " : "\n   ") + f_EmitterJson(l_oE.m_vEmitters[l_nI]).dump();
        l_strOut += l_oE.m_vEmitters.empty() ? "]}" : "\n  ]}";
        l_pszBefore = ",\n";
    }
    return l_strOut + (l_oF.m_vEffects.empty() ? "]\n}\n" : "\n ]\n}\n");
}

}  // namespace toms::fx
