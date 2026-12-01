#include <iostream>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif
#include "GameController.h"
#include "GameMediator.h"
#include "GameFacade.h"
#include "NeutralOperators.h"
#include "Logger.h"

static std::vector<std::string> makeMap() {
    std::vector<std::string> rows;
    rows.push_back("....................");
    rows.push_back("....***.............");
    rows.push_back("....***......^^.....");
    rows.push_back(".............^^.....");
    rows.push_back("..~~~...............");
    rows.push_back("..~~~....***........");
    rows.push_back("..........***.......");
    rows.push_back("....................");
    rows.push_back("..............~~~...");
    rows.push_back("..............~~~...");
    rows.push_back("....................");
    rows.push_back("....................");
    return rows;
}

static void runDemo(GameFacade& game) {
    const char* scenario1[] = {"stats", "create unit swordsman at 2,1", "create unit lightarcher at 2,2", "stats units", "map"};
    std::cout << "\n создание юнитов и просмотр состояния \n";
    for (size_t i=0;i<sizeof(scenario1)/sizeof(scenario1[0]);++i) { std::cout << "> " << scenario1[i] << "\n"; game.processInput(scenario1[i]); }

    const char* scenario2[] = {"move unit 2 to 4,1", "end turn", "move unit 2 to 4,1", "end turn", "collect unit 2", "stats resources"};
    std::cout << "\nперемещение и сбор ресурсов \n";
    for (size_t i=0;i<sizeof(scenario2)/sizeof(scenario2[0]);++i) { std::cout << "> " << scenario2[i] << "\n"; game.processInput(scenario2[i]); }

    const char* scenario3[] = {"build hospital", "stats buildings", "end turn", "end turn", "end turn", "end turn", "end turn", "end turn", "end turn", "upgrade hospital", "stats", "history"};
    std::cout << "\nстроительство и модернизация лечебницы \n";
    for (size_t i=0;i<sizeof(scenario3)/sizeof(scenario3[0]);++i) { std::cout << "> " << scenario3[i] << "\n"; game.processInput(scenario3[i]); }

    const char* scenario4[] = {"log format json", "stats units", "log format csv", "map", "log format text", "log console", "stats"};
    std::cout << "\nпереключение формата и получателя журнала во время работы \n";
    for (size_t i=0;i<sizeof(scenario4)/sizeof(scenario4[0]);++i) { std::cout << "> " << scenario4[i] << "\n"; game.processInput(scenario4[i]); }
}

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif
    openLog("game.log");
    GameController controller(20, 12);
    controller.map().loadFromText(makeMap());
    controller.map().placeNeutralObject(4, 1, std::unique_ptr<NeutralObject>(new TreasureChest(Resources(50,20,10,0))));
    controller.map().placeNeutralObject(7, 3, std::unique_ptr<NeutralObject>(new Altar()));
    controller.map().placeNeutralObject(6, 3, std::unique_ptr<NeutralObject>(new Trap(20)));
    Base& player = controller.addBase("Главная база", 'B', 1, 1, 100, 12, 2);
    Base& enemy = controller.addBase("Вражеская база", 'R', 17, 9, 100, 12, 2);
    player.addResources(Resources(300,150,100,0));
    enemy.addResources(Resources(100,50,30,0));
    controller.spawnUnit(enemy, UnitKind::Swordsman, 5, 4);

    GameMediator mediator(controller, player, enemy);
    GameFacade facade(mediator);
    bool demo = argc > 1 && std::string(argv[1]) == "--demo";
    std::cout << "\nКарта местности в начале игры\n";
    controller.printMap(std::cout);
    if (demo) runDemo(facade);
    else {
        std::cout << "Управление игровой базой \nВведите help для списка команд, exit для выхода.\n";
        std::string line;
        while (std::cout << "\n> " && std::getline(std::cin, line)) {
            if (line == "exit" || line == "quit") break;
            if (!line.empty()) facade.processInput(line);
        }
    }
    closeLog();
    std::cout << "\nПрограмма завершена. Журнал событий сохранён в game.log.\n";
    return 0;
}
