// Bird Racer by Syed Musab | MIT License
#include "Track.hpp"
#include "Config.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <random>

Vector3 Sample::offset(float side, float height) const {
    Vector3 p = Vector3Add(position, Vector3Scale(right, side));
    p.y += height;
    return p;
}

namespace {
float cubic(float a, float b, float c, float d, float t) {
    return b + 0.5f * t * (c - a + t * (2*a - 5*b + 4*c - d
        + t * (3*b - a - 3*c + d)));
}
}

Track::Track(int course, bool trial, int difficulty) : route(std::clamp(course,0,int(Count)-1)) {
    const std::vector<Vector2> river{
        {0,12},{0,13},{55,16},{85,12},{-12,10},{-62,14},{5,18},
        {45,15},{0,11},{-80,13},{-58,17},{35,14},{70,11},
        {15,12},{-45,16},{0,13},{0,12}
    };
    const std::vector<Vector2> ice{
        {0,14},{-42,18},{-90,12},{5,10},{44,17},{-10,19},
        {-72,12},{-20,11},{75,17},{100,14},{25,10},{-38,15},
        {15,19},{84,13},{20,10},{-55,15},{-20,16},{0,13}
    };
    const std::vector<Vector2> town{
        {0,7},{10,8},{-36,7},{-85,10},{-16,8},{40,6},{94,9},{40,12},{-45,8},
        {-74,7},{-12,10},{30,7},{-29,8},{-68,12},{0,9},{86,8},{60,7},{0,8},{-8,7}
    };
    const std::vector<Vector2> ridge{
        {0,26},{0,33},{-65,25},{-105,11},{-40,13},{37,31},{96,33},{29,16},
        {-60,8},{-80,18},{-5,34},{82,26},{52,10},{-43,16},{-20,32},{40,24},{0,12}
    };
    const std::vector<Vector2> tunnels{
        {0,9},{0,8},{38,10},{101,7},{84,12},{-10,15},{-56,9},{9,8},{80,10},
        {52,13},{-30,10},{-98,7},{-44,9},{32,16},{90,11},{39,7},{-55,8},{-15,11},{34,7},{4,9}
    };
    const std::vector<Vector2> jungle{
        {0,10},{0,9},{42,7},{-25,13},{-85,11},{-20,7},{67,12},{42,17},{-36,10},
        {-73,8},{19,14},{82,9},{35,8},{-44,15},{-64,8},{0,10},{39,7},{0,10}
    };
    const std::vector<Vector2> polar{
        {0,9},{0,8},{-58,14},{-36,9},{41,8},{88,15},{22,12},{-78,7},{-15,10},
        {62,16},{45,9},{-51,8},{-68,15},{0,11},{94,8},{51,12},{-32,8},{0,9}
    };
    const std::vector<Vector2> lava{
        {0,14},{0,12},{69,23},{82,11},{-22,8},{-72,14},{9,24},{66,12},{-26,10},
        {-92,21},{-24,11},{75,9},{42,18},{-48,24},{-86,10},{0,8},{53,17},{0,12}
    };
    const std::vector<Vector2> bay{
        {0,8},{0,7},{-30,9},{-87,13},{-47,8},{29,7},{53,10},{-9,8},{-40,12},
        {0,15},{77,7},{41,8},{-46,11},{-80,7},{-14,9},{55,14},{18,8},{0,8}
    };
    const std::vector<Vector2> dunes{
        {0,13},{0,10},{80,9},{24,17},{-76,23},{-25,11},{52,8},{99,19},{11,11},
        {-86,8},{-46,14},{34,22},{79,8},{25,12},{-55,17},{-90,8},{-15,14},{0,10}
    };
    const auto& points=route==Jungle ? jungle : route==Antarctica ? polar :
                       route==Lava ? lava : route==Sakura ? bay : route==Dunes ? dunes :
                       route==Village ? town : route==Ridge ? ridge :
                       route==Aurora ? ice : route==Cavern ? tunnels : river;
    path.push_back({0, {points[0].x, points[0].y*(route==Aurora?.65f:1.f), 0}});
    for (int i = 0; i < static_cast<int>(points.size()) - 1; ++i) {
        auto a = points[std::max(0, i - 1)];
        auto b = points[i];
        auto c = points[i + 1];
        auto d = points[std::min(i + 2, static_cast<int>(points.size()) - 1)];
        for (int j = 1; j <= 180; ++j) {
            float t = j / 180.0f;
            Vector3 p{cubic(a.x,b.x,c.x,d.x,t), cubic(a.y,b.y,c.y,d.y,t)*(route==Aurora?.65f:1.f),
                      -150.0f * (i + t)};
            float s = path.back().distance + Vector3Distance(path.back().position, p);
            path.push_back({s, p});
        }
    }

    // Follow the old elevation profile out and back, turning in the horizontal plane.
    auto hills=std::move(path);
    float total=hills.back().distance*2;
    path.reserve(hills.size()*2);
    path.push_back(hills.front());
    for (int leg=0;leg<2;++leg) {
        for (int i=1;i<int(hills.size());++i) {
            int j=leg ? int(hills.size())-1-i : i;
            float d=leg ? total-hills[j].distance : hills[j].distance;
            float u=d/total;
            float a=.22f+.015f*(route%4);
            float b=.63f+.014f*(route%5);
            float turn=std::clamp((u-a)/.115f,0.f,1.f)-std::clamp((u-b)/.115f,0.f,1.f);
            float bend=.51f*std::sin(u*PI*(8+route%3)+route)*std::sin(u*PI);
            for (float start : {.055f+.008f*(route%5),.415f+.015f*(route%4),.82f}) {
                float t=(u-start)/.104f;
                if (t>0 && t<1) bend+=.68f*std::sin(2*PI*t)*std::sin(PI*t);
            }
            float heading=(route%2 ? -1 : 1)*(PI*turn+bend);
            auto pos=path.back().position;
            float dy=hills[j].position.y-pos.y;
            float ds=d-path.back().distance;
            float run=std::sqrt(std::max(0.f,ds*ds-dy*dy));
            pos.x+=run*std::sin(heading);
            pos.z-=run*std::cos(heading);
            pos.y=hills[j].position.y;
            path.push_back({d,pos});
        }
    }

    constexpr Color colors[]{BLUE,GREEN,PURPLE,ORANGE,PINK,YELLOW};
    Powerup bag[]{Powerup::Shield,Powerup::Boost,Powerup::Magnet,
                  Powerup::Dirt,Powerup::Teleport,Powerup::Pulse};
    int remaining=0;
    std::mt19937 layout(782+route);
    float gap=42.f+12*std::clamp(difficulty,0,2);
    std::mt19937 loot(5819+route);
    auto lane=[&](float n) {
        float x=std::fmod(n+route%3,20.f);
        return (route%2 ? -4.f : 4.f)*(5-std::abs(x-10));
    };
    float height=0;
    int pattern=route%6;
    for (int slot=0;60+slot*gap<length()-40;++slot) {
        float d=60+slot*gap;
        if (slot%2==0) {
            float side=lane(slot*.5f);
            float y=(int(layout()%65)-32)*.1f;
            height+=std::clamp(y-height,-2.6f,2.6f);
            if (night()) height=std::min(height,.7f);
            int n=slot/2;
            int group=n%8==4 ? 2+(n/8+route)%2 : 1;
            for (int j=0;j<group;++j) {
                float at=d+(j-(group-1)*.5f)*8;
                int end=group==1 ? 0 : j+1==group ? group : -1;
                objects.push_back({Kind::Ring,at,side,height,config::rings.innerRadius,
                                   colors[ringCount%6],Powerup::None,ringCount+1,end});
                ++ringCount;
            }
        } else if (slot%4==1) {
            if (!remaining) {
                remaining=trial ? 3 : 6;
                for (int i=remaining-1;i>0;--i) std::swap(bag[i],bag[loot()%(i+1)]);
            }
            Powerup type=bag[--remaining];
            objects.push_back({Kind::Pickup,d,lane(slot*.5f)+(int(layout()%41)-20)*.1f,
                               1.2f*std::sin(d*.022f),3.4f,itemColor(type),type});
        } else if (slot%20==11) {
            objects.push_back({Kind::Gate,d,lane(slot*.5f),0,7});
        } else {
            float pathSide=lane(slot*.5f);
            auto post=[&](float side) {
                objects.push_back({Kind::Obstacle,d,side,0,2.15f});
            };
            if (std::abs(pathSide)>=10) {
                post(0);
                if (pattern%2) post(pathSide>0 ? -19 : 19);
            } else if (pattern%3==0) {
                post(pathSide-11);
                post(pathSide+11);
            } else {
                post(pathSide+(pattern%2 ? 11 : -11));
            }
            ++pattern;
        }
    }

    std::mt19937 rng(3141+route*521);
    auto random = [&] { return (rng() % 10000) * 0.0001f; };
    for (float s = 0; s < length(); s += 8) {
        for (float sign : {-1.0f, 1.0f}) {
            objects.push_back({Kind::Cliff, s, sign * (width + 6), 0, 24 + 22*random()});
            if (random() < (night() ? .72f : .85f)) continue;
            bool tree = random() < (night() ? .13f : .36f);
            objects.push_back({tree ? Kind::Tree : Kind::Rock, s,
                sign * (width + 4*random()), 0, tree ? 2.6f : 3.8f});
        }
    }
    objects.push_back({Kind::Finish, length(), 0, 0, width});
    std::sort(objects.begin(), objects.end(), [](const Feature& a, const Feature& b) {
        return a.distance < b.distance;
    });
    auto point=[&](float distance) {
        auto p=sample(distance).position;
        return Vector2{p.x,p.z};
    };
    for (int i=0;i<=120;++i) {
        auto p=point(length()*i/120);
        map[i]=p;
        mapMin={std::min(mapMin.x,p.x),std::min(mapMin.y,p.y)};
        mapMax={std::max(mapMax.x,p.x),std::max(mapMax.y,p.y)};
    }
    for (const auto& f:objects) {
        if (f.kind==Kind::Ring) mapRings.push_back(point(f.distance));
        if (f.kind==Kind::Gate) checkpoints.push_back(point(f.distance));
    }
}

Sample Track::sample(float distance) const {
    float s = std::clamp(distance, 0.0f, length());
    auto it = std::lower_bound(path.begin() + 1, path.end(), s,
        [](const Node& n, float value) { return n.distance < value; });
    const Node& a = *(it - 1);
    const Node& b = *it;
    float t = (s - a.distance) / (b.distance - a.distance);
    Vector3 forward = Vector3Normalize(Vector3Subtract(b.position, a.position));
    Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, {0,1,0}));
    return {Vector3Lerp(a.position, b.position, t), forward, right};
}
