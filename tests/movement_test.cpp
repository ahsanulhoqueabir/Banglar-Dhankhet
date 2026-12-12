// Headless checks for first-person movement and collision. No window or
// OpenGL context is needed: the player is driven with scripted input.
//
//   cmake -B build -DDHANKHET_BUILD_TESTS=ON && cmake --build build
//   ctest --test-dir build --output-on-failure

#include "core/MathUtil.h"
#include "gameplay/Collision.h"
#include "gameplay/Player.h"
#include "world/FieldLayout.h"
#include "world/World.h"

#include <cstdio>
#include <functional>

using namespace dk;

namespace {

int g_failed = 0;

void check(bool ok, const char *what) {
    std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) ++g_failed;
}

struct Rig {
    World world;
    Collision collision;
    Player player;
    Rig() {
        world.clock.paused = true;
        world.clock.hour = 3.0f;          // farmer at home, out of the way
        world.update(0.0f, true);
        collision.build();
    }
    // Walk with fixed input for a number of seconds at 60 frames per second.
    void walk(float seconds, PlayerInput in, int *steps = nullptr) {
        for (int i = 0; i < static_cast<int>(seconds * 60.0f); ++i) {
            player.update(in, 1.0f / 60.0f, world, collision);
            int n = static_cast<int>(player.takeFootsteps().size());
            if (steps) *steps += n;
        }
    }
};

PlayerInput forward(bool run = false) {
    PlayerInput in;
    in.forward = 1.0f;
    in.run = run;
    return in;
}

} // namespace

int main() {
    const FieldLayout &L = layout();

    {   // Walking speed on the walkway, and footsteps.
        Rig r;
        float z = L.walkwayZ(10.0f);
        r.player.place(10.0f, z, -90.0f, 0.0f, r.world, r.collision);   // facing east
        int steps = 0;
        r.walk(5.0f, forward(), &steps);
        float d = r.player.feet().x - 10.0f;
        std::printf("      walked %.2f m in 5 s, %d footsteps, on %s\n", d, steps,
                    surfaceName(r.player.ground().surface));
        check(d > 6.0f && d < 7.2f, "walking speed is about 1.4 m/s");
        check(steps >= 8 && steps <= 12, "a footstep about every 0.7 m");
        check(r.player.ground().surface == Surface::Soil, "the walkway is dry earth");
        check(std::fabs(r.player.feet().y - L.groundHeight(r.player.feet().x, r.player.feet().z)) < 0.01f,
              "feet follow the ridge top");
    }
    {   // Running is faster.
        Rig r;
        float z = L.walkwayZ(10.0f);
        r.player.place(10.0f, z, -90.0f, 0.0f, r.world, r.collision);
        r.walk(4.0f, forward(true));
        float d = r.player.feet().x - 10.0f;
        std::printf("      ran %.2f m in 4 s\n", d);
        check(d > 12.0f && d < 14.5f, "running speed is about 3.5 m/s");
    }
    {   // Paddy water slows the visitor down.
        Rig r;
        const Plot &p = L.plots()[L.plotAt(36.0f, L.walkwayZ(36.0f) + 6.0f)];
        r.player.place(p.center.x, p.center.y, 0.0f, 0.0f, r.world, r.collision);
        check(r.player.ground().surface == Surface::ShallowWater, "a growing paddy has standing water");
        glm::vec3 a = r.player.feet();
        r.walk(2.0f, forward());
        float d = glm::length(glm::vec2(r.player.feet().x - a.x, r.player.feet().z - a.z));
        std::printf("      waded %.2f m in 2 s\n", d);
        check(d < 1.6f, "wading is at most half walking speed");
    }
    {   // The hut is solid.
        Rig r;
        r.player.place(HOUSE_X - 8.0f, HOUSE_Z, -90.0f, 0.0f, r.world, r.collision);   // west of it, facing east
        r.walk(10.0f, forward());
        float x = r.player.feet().x;
        std::printf("      stopped at x = %.2f (hut wall near x = %.2f)\n", x, HOUSE_X - 2.0f);
        check(x < HOUSE_X - 2.0f, "cannot walk through the hut");
    }
    {   // The canal is too deep to enter, except on the bridge.
        Rig r;
        float z = L.walkwayZ(0.0f) + 20.0f;     // well away from the bridge
        r.player.place(L.canalX(z) + 5.0f, z, 90.0f, 0.0f, r.world, r.collision);     // facing west
        r.walk(8.0f, forward());
        float dx = r.player.feet().x - L.canalX(r.player.feet().z);
        std::printf("      stopped %.2f m from the canal centre\n", dx);
        check(dx > 1.7f, "cannot wade into the deep canal");

        Rig b;
        float bz = L.walkwayZ(L.canalX(0.0f));
        float bx = L.canalX(bz);
        b.player.place(bx + 6.0f, L.walkwayZ(bx + 6.0f), 90.0f, 0.0f, b.world, b.collision);
        bool onDeck = false;
        for (int i = 0; i < 12 * 60; ++i) {
            b.player.update(forward(), 1.0f / 60.0f, b.world, b.collision);
            if (b.player.ground().surface == Surface::Wood) onDeck = true;
        }
        std::printf("      crossed to x = %.2f (canal at %.2f)\n", b.player.feet().x, bx);
        check(onDeck, "the footbridge has a wooden surface");
        check(b.player.feet().x < bx - 3.0f, "the footbridge crosses the canal");
    }
    {   // Palm trunks are solid: walk straight at one and get pushed round it.
        Rig r;
        const glm::vec2 t(L.pondCenter().x + 11.5f * std::cos(0.3f), L.pondCenter().y + 8.5f * std::sin(0.3f));
        r.player.place(t.x, t.y - 4.0f, 180.0f, 0.0f, r.world, r.collision);   // facing south, at the palm
        float closest = 1e9f;
        for (int i = 0; i < 6 * 60; ++i) {
            r.player.update(forward(), 1.0f / 60.0f, r.world, r.collision);
            closest = std::min(closest, glm::length(glm::vec2(r.player.feet().x, r.player.feet().z) - t));
        }
        std::printf("      closest approach to the trunk centre %.2f m\n", closest);
        check(closest >= Player::RADIUS + 0.15f, "cannot walk through a palm trunk");
    }
    {   // Jump and land.
        Rig r;
        float z = L.walkwayZ(10.0f);
        r.player.place(10.0f, z, -90.0f, 0.0f, r.world, r.collision);
        const float ground = r.player.feet().y;
        PlayerInput in;
        in.jump = true;
        r.player.update(in, 1.0f / 60.0f, r.world, r.collision);
        in.jump = false;
        float top = 0.0f;
        int landings = 0;
        for (int i = 0; i < 90; ++i) {
            r.player.update(in, 1.0f / 60.0f, r.world, r.collision);
            top = std::max(top, r.player.feet().y - ground);
            landings += static_cast<int>(r.player.takeFootsteps().size());
        }
        std::printf("      jumped %.2f m, %d landing sounds, %.3f m off the ground\n", top, landings, r.player.feet().y - ground);
        check(top > 0.4f && top < 0.7f, "a jump is about half a metre");
        check(landings == 1 && std::fabs(r.player.feet().y - ground) < 0.01f, "lands once, back on the ground");
    }
    {   // The edge of the land.
        Rig r;
        r.player.place(140.0f, -60.0f, -90.0f, 0.0f, r.world, r.collision);
        r.walk(20.0f, forward(true));
        std::printf("      stopped at x = %.2f\n", r.player.feet().x);
        check(r.player.feet().x <= Collision::WORLD_LIMIT, "cannot leave the walkable land");
    }

    std::printf("\n%s (%d failed)\n", g_failed ? "SOME CHECKS FAILED" : "ALL CHECKS PASSED", g_failed);
    return g_failed ? 1 : 0;
}
