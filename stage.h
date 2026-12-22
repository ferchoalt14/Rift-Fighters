#ifndef STAGE_H
#define STAGE_H
#include <array>

// Cada mapa es una sola imagen ya unida.
struct StageDefinition {
    const char *name;
    const char *image;
    int width, height;
    double groundFraction;
    double worldWidth(double h) const { return h * width / static_cast<double>(height); }
};
inline constexpr std::array<StageDefinition,13> stages{{
    {"Castillo Dimitrescu","castleDemitrescuPanorama.jpg",2563,658,0.86},
    {"Palacio de Fuego","firepalacePanorama.jpg",2570,655,0.88},
    {"Funfair","funfairPanorama.jpg",2938,682,0.89},
    {"Haddonfield","haddonfieldPanorama.jpg",2837,655,0.87},
    {"Hell","hellPanorama.jpg",3031,682,0.89},
    {"Lugunica","luginicaPanorama.jpg",2741,655,0.89},
    {"Manor","manorPanorama.jpg",3071,658,0.89},
    {"Night City","nightCityPanorama.jpg",2555,686,0.87},
    {"Raccoon City","racoonCityPanorama.jpg",2569,657,0.87},
    {"Seattle Downtown","seattleDowntownPanorama.jpg",2483,682,0.89},
    {"Shibuya","shibuyaPanorama.jpg",2025,658,0.90},
    {"Vought","voughtPanorama.jpg",2530,682,0.88},
    {"Wall Maria","wallmariaPanorama.jpg",2587,655,0.89}
}};
#endif
