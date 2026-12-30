// view_cull_test.cpp -- view_cull.h: a box in or out of a camera's view, a rectangle past the fog (docs/gameplay/24 §8).
// Exits 0 on success.
#include "view_cull.h"

#include <cstdio>
#include <string>

#include <glm/gtc/matrix_transform.hpp>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    // A first-person camera at (5, 1.6, 5) looking north (-z), 62 degrees high, 4:3, 0.1 .. 100 m
    const glm::mat4 l_mat4Proj = glm::perspective(glm::radians(62.0f), 4.0f / 3.0f, 0.1f, 100.0f);
    const glm::mat4 l_mat4View = glm::lookAt(glm::vec3(5.0f, 1.6f, 5.0f), glm::vec3(5.0f, 1.6f, 4.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::mat4 l_mat4Vp = l_mat4Proj * l_mat4View;
    auto l_fnTile = [&](float l_fX, float l_fZ) {   // a one-tile object, 1.2 m tall, standing at (x, z)
        return toms::f_BoxInView(l_mat4Vp, glm::vec3(l_fX, 0.0f, l_fZ), glm::vec3(l_fX + 1.0f, 1.2f, l_fZ + 1.0f));
    };
    CHECK(l_fnTile(4.5f, 1.0f), "a tile straight ahead is in view");
    CHECK(l_fnTile(4.5f, 4.2f), "the tile he stands on, round the eye, is in view");
    CHECK(!l_fnTile(4.5f, 8.0f), "a tile behind him is out");
    CHECK(!l_fnTile(-6.0f, 3.0f), "a tile far to the left, beside him, is out");
    CHECK(!l_fnTile(16.0f, 3.0f), "a tile far to the right, beside him, is out");
    CHECK(!l_fnTile(4.5f, -150.0f), "a tile past the far plane is out");
    CHECK(l_fnTile(-2.0f, -8.0f), "a tile ahead and to the left, inside the side of the view, is in");
    CHECK(toms::f_BoxInView(l_mat4Vp, glm::vec3(-50.0f, 0.0f, -50.0f), glm::vec3(50.0f, 3.0f, 50.0f)),
          "a box round the camera (every corner outside a different side) is kept");

    // From above (the follow camera): south of the hero and up, looking down at 55 degrees
    const glm::mat4 l_mat4Above = l_mat4Proj * glm::lookAt(glm::vec3(5.5f, 9.0f, 11.5f), glm::vec3(5.5f, 0.6f, 5.5f), glm::vec3(0.0f, 1.0f, 0.0f));
    {   // a box moved: a quarter turn round y, twice the size, 10 to the right
        glm::mat4 l_mat4M(0.0f);
        l_mat4M[0] = glm::vec4(0, 0, -2, 0); l_mat4M[1] = glm::vec4(0, 2, 0, 0); l_mat4M[2] = glm::vec4(2, 0, 0, 0); l_mat4M[3] = glm::vec4(10, 0, 0, 1);
        glm::vec3 l_v3Lo, l_v3Hi;
        toms::f_MoveBox(l_mat4M, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(1.0f, 2.0f, 3.0f), l_v3Lo, l_v3Hi);
        CHECK(glm::length(l_v3Lo - glm::vec3(10.0f, 0.0f, -2.0f)) < 1e-4f && glm::length(l_v3Hi - glm::vec3(16.0f, 4.0f, 0.0f)) < 1e-4f, "a box turned, scaled and moved");
    }
    CHECK(toms::f_BoxInView(l_mat4Above, glm::vec3(5.0f, 0.0f, 5.0f), glm::vec3(6.0f, 1.2f, 6.0f)), "from above: the hero's tile is in view");
    CHECK(!toms::f_BoxInView(l_mat4Above, glm::vec3(5.0f, 0.0f, -30.0f), glm::vec3(6.0f, 1.2f, -29.0f)), "from above: 35 tiles north is out");
    CHECK(!toms::f_BoxInView(l_mat4Above, glm::vec3(40.0f, 0.0f, 5.0f), glm::vec3(41.0f, 1.2f, 6.0f)), "from above: 35 tiles east is out");

    // The fog: faded out 6 m from (5.5, 5.5)
    const glm::vec2 l_v2Fog(5.5f, 5.5f);
    CHECK(!toms::f_RectBeyondFog(l_v2Fog, 6.0f, 5.0f, 5.0f, 6.0f, 6.0f), "the hero's tile is in the fog's clear");
    CHECK(!toms::f_RectBeyondFog(l_v2Fog, 6.0f, 11.0f, 5.0f, 12.0f, 6.0f), "a tile whose near edge is 5.5 m away still shows a little");
    CHECK(toms::f_RectBeyondFog(l_v2Fog, 6.0f, 12.0f, 5.0f, 13.0f, 6.0f), "a tile whose near edge is 6.5 m away is past the fog");
    CHECK(toms::f_RectBeyondFog(l_v2Fog, 6.0f, 10.0f, 10.0f, 11.0f, 11.0f), "the diagonal: 4.5 x 4.5 m off (6.4 m) is past");
    CHECK(!toms::f_RectBeyondFog(l_v2Fog, 6.0f, 0.0f, 0.0f, 20.0f, 20.0f), "a big box round the centre is never past");
    CHECK(!toms::f_RectBeyondFog(l_v2Fog, 0.0f, 50.0f, 50.0f, 51.0f, 51.0f), "no fog: nothing is past it");

    if (g_iFail == 0) std::printf("view_cull_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
