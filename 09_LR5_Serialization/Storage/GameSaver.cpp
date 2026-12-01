#include "GameSaver.h"
#include "FileValidator.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <cstdio>
#include <limits>
#ifdef _WIN32
#include <windows.h>
#endif
static std::string bodyOf(const GameMemento& m) {
    std::ostringstream o;
    o << "PROGRESS " << std::quoted(m.gameProgressData.currentResearch) << ' '
      << m.gameProgressData.researchProgress << ' ' << m.gameProgressData.turnNumber << ' ' << m.gameProgressData.rngSeed << '\n';
    o << "MAP " << m.mapData.width << ' ' << m.mapData.height << '\n';
    for (size_t i=0;i<m.mapData.terrainRows.size();++i) o << "TERRAIN " << std::quoted(m.mapData.terrainRows[i]) << '\n';
    for (size_t i=0;i<m.baseData.size();++i) {
        const BaseData& b=m.baseData[i];
        o << "BASE " << std::quoted(b.name) << ' ' << b.symbol << ' ' << b.health << ' ' << b.maxHealth << ' ' << b.defenseLevel
          << ' ' << b.maxUnits << ' ' << b.x << ' ' << b.y << ' ' << b.gold << ' ' << b.wood << ' '
          << b.metal << ' ' << b.energy << ' ' << b.healedThisTurn << ' ' << b.activeBuildingProcess << '\n';
        for(size_t j=0;j<b.buildings.size();++j) {
            const BuildingData& x=b.buildings[j];
            o << "BUILDING " << std::quoted(x.type) << ' ' << x.health << ' ' << x.x << ' ' << x.y
              << ' ' << x.level << ' ' << x.buildProgress << ' ' << x.upgradeProgress << '\n';
        }
        for(size_t j=0;j<b.buildingQueue.size();++j) {
            const BuildingData& x=b.buildingQueue[j];
            o << "BUILDQUEUE " << std::quoted(x.type) << ' ' << x.level << ' ' << x.buildProgress << ' ' << x.upgradeProgress << '\n';
        }
    }
    for(size_t i=0;i<m.unitsData.size();++i) {
        const UnitData& u=m.unitsData[i];
        o << "UNIT " << u.id << ' ' << u.type << ' ' << u.health << ' ' << u.maxHealth << ' '
          << u.attack << ' ' << u.armor << ' ' << u.x << ' ' << u.y << ' ' << u.actionPoints << ' ' << u.ownerSymbol << ' '
          << std::quoted(u.order) << ' ' << std::quoted(u.state) << ' '
          << std::setprecision(17) << u.movePoints << ' ' << u.speed << ' ' << u.range << ' '
          << u.attackBuffValue << ' ' << u.attackBuffTurns << ' ' << u.speedBuffValue << ' '
          << u.speedBuffTurns << ' ' << u.rangeBuffValue << ' ' << u.rangeBuffTurns << ' ' << u.stuckTurns << '\n';
    }
    for(size_t i=0;i<m.neutralObjectsData.size();++i) {
        const NeutralObjectData& n=m.neutralObjectsData[i];
        o << "OBJECT " << std::quoted(n.type) << ' ' << n.x << ' ' << n.y << ' ' << n.usesLeft
          << ' ' << n.charges << ' ' << n.used << ' ' << n.damage << ' ' << n.lootGold << ' '
          << n.lootWood << ' ' << n.lootMetal << ' ' << n.lootEnergy << ' ' << n.oncePerUnit << '\n';
        for(size_t j=0;j<n.visitors.size();++j) o << "VISITOR " << n.x << ' ' << n.y << ' ' << n.visitors[j] << '\n';
    }
    for(size_t i=0;i<m.gameProgressData.productionQueue.size();++i)
        o << "QUEUE " << std::quoted(m.gameProgressData.productionQueue[i]) << '\n';
    for(size_t i=0;i<m.gameProgressData.activeMissions.size();++i)
        o << "MISSION " << std::quoted(m.gameProgressData.activeMissions[i]) << '\n';
    return o.str();
}
void GameSaver::save(const GameMemento& m, const std::string& filename) const {
    if (m.mapData.width <= 0 || m.mapData.height <= 0 ||
        m.mapData.terrainRows.size() != static_cast<size_t>(m.mapData.height))
        throw std::invalid_argument("Некорректный снимок: размеры карты и число строк не совпадают");
    for (size_t i = 0; i < m.mapData.terrainRows.size(); ++i)
        if (m.mapData.terrainRows[i].size() != static_cast<size_t>(m.mapData.width))
            throw std::invalid_argument("Некорректный снимок: длина строки карты не совпадает с шириной");

    const std::string body = bodyOf(m);
    const std::string temporary = filename + ".tmp";
    {
        std::ofstream out(temporary.c_str(), std::ios::binary | std::ios::trunc);
        if (!out) throw std::runtime_error("Не удалось создать временный файл сохранения");
        out << FileValidator::signature() << '\n' << 1 << '\n'
            << std::hex << std::setw(8) << std::setfill('0') << FileValidator::crc32(body) << '\n';
        out.write(body.data(), static_cast<std::streamsize>(body.size()));
        out.flush();
        if (!out) {
            out.close();
            std::remove(temporary.c_str());
            throw std::runtime_error("Ошибка записи временного файла сохранения");
        }
    }
#ifdef _WIN32
    if (!MoveFileExA(temporary.c_str(), filename.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        std::remove(temporary.c_str());
        throw std::runtime_error("Не удалось атомарно заменить файл сохранения");
    }
#else
    if (std::rename(temporary.c_str(), filename.c_str()) != 0) {
        std::remove(temporary.c_str());
        throw std::runtime_error("Не удалось атомарно заменить файл сохранения");
    }
#endif
}