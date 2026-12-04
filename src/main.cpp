#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/binding/GameStatsManager.hpp>
#include <Geode/binding/AppDelegate.hpp>

using namespace geode::prelude;

struct StatDef { const char* setting; const char* id; };

static const StatDef STATS[] = {
    {"stars", "6"}, {"moons", "28"}, {"mana-orbs", "29"}, {"orbs", "14"},
    {"diamonds", "13"}, {"user-coins", "12"}, {"secret-coins", "8"},
    {"demon-keys", "21"}, {"demons", "5"},
};

static bool s_syncing = false;

static void writeStat(char const* id, int64_t value) {
    auto gsm = GameStatsManager::sharedState();
    if (!gsm) return;
    if (value < 0) value = 0;
    if (value > 2147483647) value = 2147483647;
    gsm->setStat(id, static_cast<int>(value));
    if (auto app = AppDelegate::get()) app->trySaveGame(false);
}

$execute {
    for (auto const& s : STATS) {
        auto id = s.id;
        listenForSettingChanges<int64_t>(s.setting, [id](int64_t v) {
            if (s_syncing) return;
            writeStat(id, v);
        });
    }
    listenForSettingChanges<int64_t>("custom-value", [](int64_t v) {
        if (s_syncing) return;
        auto id = Mod::get()->getSettingValue<std::string>("custom-id");
        if (id.empty()) return;
        writeStat(id.c_str(), v);
    });
}

class $modify(StatEditorMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        static bool synced = false;
        if (!synced) {
            synced = true;
            if (auto gsm = GameStatsManager::sharedState()) {
                s_syncing = true;
                for (auto const& s : STATS) {
                    Mod::get()->setSettingValue<int64_t>(s.setting, gsm->getStat(s.id));
                }
                auto cid = Mod::get()->getSettingValue<std::string>("custom-id");
                if (!cid.empty()) {
                    Mod::get()->setSettingValue<int64_t>("custom-value", gsm->getStat(cid.c_str()));
                }
                s_syncing = false;
            }
        }
        return true;
    }
};
