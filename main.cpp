#include <pl/mod/NativeMod.h>
#include <pl/mod/ModMacros.h>
#include <pl/config/Config.h>
#include <pl/log/Logger.h>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>

// --- LeviLauncher Mod Menu Options (Launcher mein dikhne wale options) ---
struct CompanionConfig {
    int version = 1;
    bool modEnabled = true;
    std::string selectedCategory = "Elemental"; // Animals, Elemental, Heroes, Chibi
    std::string selectedCompanion = "Volt Mouse";
    int currentLevel = 1;
    int currentXP = 0;
    bool showRareDialogues = true;
};

struct CompanionProfile {
    std::string name;
    std::string evolvedName;
    std::string category;
    std::string rarity;
    int evolveLevel;
    std::vector<std::string> dialogues;
};

class ClientCompanionMod {
public:
    static ClientCompanionMod& getInstance() {
        static ClientCompanionMod instance;
        return instance;
    }

    pl::mod::NativeMod& getSelf() const { return *mSelf; }

    bool load(pl::mod::NativeMod& self) {
        mSelf = &self;
        pl::config::ConfigFile<CompanionConfig> configFile(self.getConfigDir() / "config.json");
        mConfig = configFile.load();
        configFile.save(mConfig);

        InitCompanions();
        getSelf().getLogger().info("Client Companion Mod loaded! Active: {}", mConfig.selectedCompanion);
        return true;
    }

    bool enable() {
        if (!mConfig.modEnabled) {
            getSelf().getLogger().info("Client Companion Mod is disabled in Launcher settings.");
            return true;
        }

        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        CheckAndAnnounceCompanion();
        return true;
    }

    bool disable() {
        getSelf().getLogger().info("Client Companion Mod disabled.");
        return true;
    }

    void InitCompanions() {
        mDatabase = {
            {"Shadow Pup", "Dire Frost Wolf", "Animals", "Common", 5,
             {"*Barks happily!*", "Watch out for mobs in the dark!"}},
            {"Volt Mouse", "Thunder Fang", "Elemental", "Rare", 10,
             {"Volt-pi! Ready to explore!", "I sense rare ores nearby!", "Let's level up together!"}},
            {"Mini Mark-I", "Nano Titan Suit", "Heroes", "Legendary", 12,
             {"Scanning perimeter... No hostiles detected.", "Arc reactor at 100% capacity.", "Suit up, partner!"}},
            {"Chibi Kitsune", "Nine-Tail Spirit", "Chibi", "Rare", 10,
             {"Ganbatte! You can do it!", "Ooh, shiny diamonds!", "Don't forget to eat food!"}}
        };
    }

    void CheckAndAnnounceCompanion() {
        for (const auto& comp : mDatabase) {
            if (comp.name == mConfig.selectedCompanion) {
                bool evolved = (mConfig.currentLevel >= comp.evolveLevel);
                std::string activeName = evolved ? comp.evolvedName : comp.name;
                getSelf().getLogger().info("Active Companion: {} [Category: {} | Rarity: {} | Lv.{}]",
                    activeName, comp.category, comp.rarity, mConfig.currentLevel);

                if (mConfig.showRareDialogues && (comp.rarity == "Rare" || comp.rarity == "Legendary")) {
                    int idx = std::rand() % comp.dialogues.size();
                    getSelf().getLogger().info("[Companion Dialogue] {}: \"{}\"", activeName, comp.dialogues[idx]);
                }
                break;
            }
        }
    }

private:
    pl::mod::NativeMod* mSelf = nullptr;
    CompanionConfig mConfig{};
    std::vector<CompanionProfile> mDatabase;
};

PL_REGISTER_MOD(ClientCompanionMod)

