#include "world/InfoPoints.h"

#include <cmath>

#include "core/MathUtil.h"
#include "world/FieldLayout.h"

namespace dk {

namespace {
constexpr float RAD = 3.14159265f / 180.0f;
// Yaw (degrees) that looks from a to b; forward is (-sin yaw, -cos yaw).
float yawTo(glm::vec2 a, glm::vec2 b) {
    glm::vec2 d = b - a;
    return std::atan2(-d.x, -d.y) / RAD;
}
InfoPoint make(const char *title, const char *text, glm::vec2 pos, glm::vec2 stand, float radius = 7.0f) {
    InfoPoint p;
    p.title = title; p.text = text; p.pos = pos; p.stand = stand;
    p.yawDeg = yawTo(stand, pos); p.radius = radius;
    return p;
}
}

std::vector<InfoPoint> makeInfoPoints(int cropStage) {
    const FieldLayout &L = layout();
    std::vector<InfoPoint> v;

    glm::vec2 h = L.homesteadCenter();
    v.push_back(make("The farmer's homestead",
        "Families in the delta build on raised earth mounds so the house stays dry when the monsoon floods the fields. "
        "The mound is made from soil dug out of the pond beside it. The tin-roofed hut, the kitchen shed and the "
        "haystacks are all within a few steps of the field.", h, h + glm::vec2(-14.0f, 2.0f), 17.0f));

    glm::vec2 pc = L.pondCenter();
    v.push_back(make("The village pond",
        "Every homestead has a pond. It gives water for washing, bathing and the ducks, holds fish for the table, and "
        "its soil raised the mound. Brick steps lead down to the water, and water hyacinth floats on the surface.",
        pc, glm::vec2(pc.x, pc.y - 12.0f), 15.0f));

    float cz = -14.0f;
    glm::vec2 cp(L.canalX(cz), cz);
    v.push_back(make("The irrigation canal",
        "Canals carry water to the fields in the dry season and drain them in the wet one. Farmers open and close "
        "small cuts in the bank to feed each plot in turn. Reeds along the edge hold the soil in place.",
        cp, cp + glm::vec2(-7.0f, 0.0f), 8.0f));

    const char *riceText = "";
    const char *riceTitle = "The paddy fields";
    switch (cropStage) {
        case 0: riceText = "The seedlings were raised in a seedbed and transplanted by hand into soft, flooded mud. "
                           "The shallow water keeps weeds down and lets the young plants establish."; break;
        case 1: riceText = "The rice is tillering: each plant sends up new shoots from the base. The fields keep a few "
                           "centimetres of standing water, and the farmer walks the ridges to check the water level."; break;
        default: riceText = "The grain has filled and turned gold, and the fields are drained. Harvest is by sickle; the "
                            "bundles are carried home and stacked as haystacks beside the house."; break;
    }
    glm::vec2 fp(34.0f, 14.0f);
    v.push_back(make(riceTitle, riceText, fp, fp + glm::vec2(-6.0f, 0.0f), 9.0f));

    float rz = 20.0f;
    glm::vec2 rp(L.roadX(rz), rz);
    v.push_back(make("The village road",
        "A packed-earth road links the homesteads to the market and the next village. Rickshaws, bicycles and "
        "carts use it, and in the rains it turns to mud.", rp, rp + glm::vec2(-8.0f, 0.0f), 11.0f));
    return v;
}

} // namespace dk
