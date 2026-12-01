#include "GameLoader.h"
#include "FileValidator.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <set>
#include <utility>
GameMemento GameLoader::load(const std::string& filename) const {
    std::ifstream in(filename.c_str(), std::ios::binary);
    if(!in) throw std::runtime_error("Не удалось открыть файл сохранения");
    if(!FileValidator::validateSignature(in)) throw std::runtime_error("Неверная сигнатура GAME_SAVE_V1");
    if(!FileValidator::validateVersion(in,1)) throw std::runtime_error("Неподдерживаемая версия сохранения");
    std::string checksum, body, line;
    if(!std::getline(in,checksum)) throw std::runtime_error("Отсутствует контрольная сумма");
    std::ostringstream all;
    while(std::getline(in,line)) { all<<line; if(!in.eof()) all<<'\n'; }
    body=all.str();
    std::istringstream cs(checksum); unsigned int expected=0; char extra;
    cs>>std::hex>>expected;
    if(!cs || (cs>>extra) || expected!=FileValidator::crc32(body))
        throw std::runtime_error("Контрольная сумма не совпадает");
    // Полный разбор выполняется во временный объект; наружу он возвращается только при успехе.
    GameMemento m;
    std::istringstream data(body);
    bool hasProgress = false, hasMap = false;
    std::set<int> unitIds;
    while(std::getline(data,line)) {
        if(line.empty()) continue;
        std::istringstream s(line); std::string tag; s>>tag;
        if(tag=="PROGRESS") {
            if (hasProgress) throw std::runtime_error("Повторная запись PROGRESS");
            s>>std::quoted(m.gameProgressData.currentResearch)>>m.gameProgressData.researchProgress>>m.gameProgressData.turnNumber>>m.gameProgressData.rngSeed;
            hasProgress = true;
            if (m.gameProgressData.researchProgress < 0 || m.gameProgressData.turnNumber < 0)
                throw std::runtime_error("Некорректный прогресс игры");
        } else if(tag=="MAP") {
            if (hasMap) throw std::runtime_error("Повторная запись MAP");
            s>>m.mapData.width>>m.mapData.height;
            hasMap = true;
            if(!s || m.mapData.width<=0 || m.mapData.height<=0 || m.mapData.width>1000 || m.mapData.height>1000)
                throw std::runtime_error("Некорректные размеры карты");
        } else if(tag=="TERRAIN") {
            std::string row; s>>std::quoted(row);
            if(!s || (m.mapData.width && static_cast<int>(row.size())!=m.mapData.width))
                throw std::runtime_error("Некорректная строка ландшафта");
            m.mapData.terrainRows.push_back(row);
        } else if(tag=="BASE") {
            BaseData b; s>>std::quoted(b.name)>>b.symbol>>b.health>>b.maxHealth>>b.defenseLevel>>b.maxUnits>>b.x>>b.y
                >>b.gold>>b.wood>>b.metal>>b.energy>>b.healedThisTurn>>b.activeBuildingProcess;
            if(!s || b.health<0 || b.maxHealth<b.health || b.maxUnits<0) throw std::runtime_error("Некорректные данные базы");
            m.baseData.push_back(b);
        } else if(tag=="BUILDING") {
            if(m.baseData.empty()) throw std::runtime_error("Здание без базы");
            BuildingData b; s>>std::quoted(b.type)>>b.health>>b.x>>b.y>>b.level>>b.buildProgress>>b.upgradeProgress;
            if(!s || b.level<1 || b.buildProgress<0) throw std::runtime_error("Некорректные данные здания");
            m.baseData.back().buildings.push_back(b);
        } else if(tag=="BUILDQUEUE") {
            if(m.baseData.empty()) throw std::runtime_error("Очередь строительства без базы");
            BuildingData b; s>>std::quoted(b.type)>>b.level>>b.buildProgress>>b.upgradeProgress;
            if(!s || b.level<1 || b.buildProgress<0 || b.upgradeProgress<0) throw std::runtime_error("Некорректная очередь строительства");
            m.baseData.back().buildingQueue.push_back(b);
        } else if(tag=="UNIT") {
            UnitData u; s>>u.id>>u.type>>u.health>>u.maxHealth>>u.attack>>u.armor>>u.x>>u.y>>u.actionPoints>>u.ownerSymbol
                >>std::quoted(u.order)>>std::quoted(u.state)>>u.movePoints>>u.speed>>u.range
                >>u.attackBuffValue>>u.attackBuffTurns>>u.speedBuffValue>>u.speedBuffTurns
                >>u.rangeBuffValue>>u.rangeBuffTurns>>u.stuckTurns;
            if(!s || u.id<=0 || u.health<0 || u.maxHealth<u.health || u.actionPoints < 0 ||
               u.movePoints<0 || u.speed<0 || u.range<1 || u.attackBuffTurns<0 ||
               u.speedBuffTurns<0 || u.rangeBuffTurns<0 || u.stuckTurns<0 ||
               !unitIds.insert(u.id).second)
                throw std::runtime_error("Некорректные или повторяющиеся данные юнита");
            m.unitsData.push_back(u);
        } else if(tag=="OBJECT") {
            NeutralObjectData n; s>>std::quoted(n.type)>>n.x>>n.y>>n.usesLeft>>n.charges>>n.used
                >>n.damage>>n.lootGold>>n.lootWood>>n.lootMetal>>n.lootEnergy>>n.oncePerUnit;
            if(!s || n.usesLeft < -1 || n.charges<0) throw std::runtime_error("Некорректный нейтральный объект");
            m.neutralObjectsData.push_back(n);
        } else if(tag=="VISITOR") {
            int x,y,id; s>>x>>y>>id;
            bool found=false; for(auto& n:m.neutralObjectsData) if(n.x==x && n.y==y) { n.visitors.push_back(id); found=true; break; }
            if(!found || id<=0) throw std::runtime_error("Посетитель не связан с нейтральным объектом");
        } else if(tag=="QUEUE") {
            std::string v; s>>std::quoted(v); if(!s) throw std::runtime_error("Некорректная очередь"); m.gameProgressData.productionQueue.push_back(v);
        } else if(tag=="MISSION") {
            std::string v; s>>std::quoted(v); if(!s) throw std::runtime_error("Некорректная миссия"); m.gameProgressData.activeMissions.push_back(v);
        } else throw std::runtime_error("Неизвестная запись сохранения: "+tag);
        if(!s) throw std::runtime_error("Ошибка структуры сохранения");
        std::string extra;
        if (s >> extra) throw std::runtime_error("Лишние данные в записи: " + tag);
    }
    if (!hasProgress || !hasMap) throw std::runtime_error("В сохранении отсутствует обязательная секция");
    if(m.mapData.terrainRows.size()!=static_cast<size_t>(m.mapData.height))
        throw std::runtime_error("Количество строк карты не совпадает с высотой");
    std::set<char> symbols;
    for(const auto& b:m.baseData) if(!symbols.insert(b.symbol).second)
        throw std::runtime_error("Повторяется символ базы");
    std::set<std::pair<int,int> > objectCells;
    for(const auto& n:m.neutralObjectsData) {
        if(n.x<0 || n.y<0 || n.x>=m.mapData.width || n.y>=m.mapData.height ||
           !objectCells.insert(std::make_pair(n.x,n.y)).second)
            throw std::runtime_error("Некорректные координаты нейтрального объекта");
        if(n.type!="Trap" && n.type!="TreasureChest" && n.type!="Altar" && n.type!="EnergySource")
            throw std::runtime_error("Неизвестный тип нейтрального объекта");
    }
    for(const auto& row:m.mapData.terrainRows)
        for(char c:row) if(c!='.' && c!='*' && c!='~' && c!='^')
            throw std::runtime_error("Неизвестный тип ландшафта");
    return m;
}