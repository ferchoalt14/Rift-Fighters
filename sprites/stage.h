#ifndef STAGE_H
#define STAGE_H
#include <array>
#include <algorithm>

struct StageDefinition {
    const char *name;
    const char *partA;
    const char *partB;
    int widthA, heightA, widthB, heightB;
    double groundFraction;
    const char *panorama = nullptr;
    int panoramaWidth = 0, panoramaHeight = 0;
    double displayWidthA(double h) const { return h*widthA/double(heightA); }
    double displayWidthB(double h) const { return h*widthB/double(heightB); }
    double worldWidth(double h) const { return panorama ? h*panoramaWidth/double(panoramaHeight) : displayWidthA(h)+displayWidthB(h); }
};
inline constexpr std::array<StageDefinition,13> stages{{
    {"Castillo Dimitrescu","castleDemitrescuA.jpg","castleDemitrescuB.jpg",1536,658,1600,684,0.86,"castleDemitrescuPanorama.jpg",2563,658},
    {"Palacio de Fuego","firepalaceA.jpg","firepalaceB.jpg",1536,655,1600,682,0.88,"firepalacePanorama.jpg",2570,655},
    {"Funfair","funfairA.jpg","funfairB.jpg",1600,682,1600,682,0.89,"funfairPanorama.jpg",2938,682},
    {"Haddonfield","haddonfieldA.jpg","haddonfieldB.jpg",1536,655,1600,682,0.87,"haddonfieldPanorama.jpg",2837,655},
    {"Hell","hellA.jpg","hellB.jpg",1600,682,1600,682,0.89,"hellPanorama.jpg",3031,682},
    {"Lugunica","luginicaA.jpg","lugunicaA.jpg",1536,655,1600,682,0.89,"luginicaPanorama.jpg",2741,655},
    {"Manor","manorA.jpg","manorB.jpg",1536,658,1600,686,0.89},
    {"Night City","nightCityA.jpg","nightCityB.jpg",1600,686,1600,684,0.87,"nightCityPanorama.jpg",2555,686},
    {"Raccoon City","racoonCityA.jpg","racooncityB.jpg",1536,657,1536,655,0.87,"racoonCityPanorama.jpg",2569,657},
    {"Seattle Downtown","seattleDowntownA.jpg","seattleDowntownB.jpg",1600,682,1600,714,0.89,"seattleDowntownPanorama.jpg",2483,682},
    {"Shibuya","shibuyaA.jpg","shibuyaB.jpg",1536,658,1536,658,0.90,"shibuyaPanorama.jpg",2025,658},
    {"Vought","voughtA.jpg","voughtB.jpg",1600,682,1600,684,0.88,"voughtPanorama.jpg",2530,682},
    {"Wall Maria","wallmariaA.jpg","wallmariaB.jpg",1536,655,1600,682,0.89,"wallmariaPanorama.jpg",2587,655}
}};
#endif
