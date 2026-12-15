#include <jni.h>
#include <android/log.h>
#include <string>
#include <vector>
#include <map>
#include <cstdlib>
#include <ctime>

#define LOG_TAG "CompanionMod"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

// --- Companion Data Structures ---
enum class Category {
    ANIMALS,
    POKEMON,
    MARVEL,
    CHIBI_ANIME
};

enum class Rarity {
    COMMON,
    RARE,
    LEGENDARY
};

struct Companion {
    std::string id;
    std::string baseName;
    std::string evolvedName;
    Category category;
    Rarity rarity;
    int evolveLevel;
    std::vector<std::string> dialogues;
};

struct CompanionState {
    std::string selectedId = "pika_01";
    int level = 1;
    int xp = 0;
    int xpToNextLevel = 100;
    bool isEvolved = false;
    std::string currentDialogue = "";
    float dialogueTimer = 0.0f;
};

// --- Mod Core Logic ---
class CompanionManager {
public:
    std::vector<Companion> database;
    CompanionState state;
    bool showMenu = false;

    CompanionManager() {
        std::srand(std::time(nullptr));
        InitDatabase();
    }

    void InitDatabase() {
        database = {
            // Animals
            {"wolf_01", "Shadow Pup", "Dire Frost Wolf", Category::ANIMALS, Rarity::COMMON, 5,
             {"*Barks happily!*", "Watch out for Frostbites in the Ice Caves!"}},
            
            // Pokemon Style
            {"pika_01", "Spark Mouse", "Thunder Raichu", Category::POKEMON, Rarity::RARE, 10,
             {"Pika-pi! Ready to explore!", "I sense rare ores nearby!", "Let's level up together!"}},
            
            // Marvel Style
            {"iron_01", "Mini Mark-I", "Nano Hulkbuster", Category::MARVEL, Rarity::LEGENDARY, 15,
             {"Scanning perimeter... No hostiles detected.", "Arc reactor at 100% capacity.", "Suit up, partner!"}},
            
            // Chibi Anime
            {"chibi_01", "Chibi Kitsune", "Nine-Tail Spirit", Category::CHIBI_ANIME, Rarity::RARE, 12,
             {"Ganbatte! You can do it!", "Ooh, shiny diamonds!", "Don't forget to eat some food!"}}
        };
    }

    Companion* GetActiveCompanion() {
        for (auto& comp : database) {
            if (comp.id == state.selectedId) return &comp;
        }
        return &database[0];
    }

    void SelectCompanion(const std::string& id) {
        state.selectedId = id;
        state.level = 1;
        state.xp = 0;
        state.xpToNextLevel = 100;
        state.isEvolved = false;
        TriggerDialogue();
        LOGI("Selected companion: %s", id.c_str());
    }

    // Custom Task XP Hook (Call when player walks, mines, or fights)
    void AddTaskXP(int amount, const std::string& taskName) {
        state.xp += amount;
        if (state.xp >= state.xpToNextLevel) {
            state.xp -= state.xpToNextLevel;
            state.level++;
            state.xpToNextLevel = static_cast<int>(state.xpToNextLevel * 1.25f);
            CheckEvolution();
            TriggerDialogue();
        }
    }

    void CheckEvolution() {
        Companion* comp = GetActiveCompanion();
        if (!state.isEvolved && state.level >= comp->evolveLevel) {
            state.isEvolved = true;
            state.currentDialogue = "WHAT?! " + comp->baseName + " evolved into " + comp->evolvedName + "!";
            state.dialogueTimer = 6.0f;
            LOGI("Companion Evolved into: %s", comp->evolvedName.c_str());
        }
    }

    void TriggerDialogue() {
        Companion* comp = GetActiveCompanion();
        if (comp->rarity == Rarity::RARE || comp->rarity == Rarity::LEGENDARY) {
            if (!comp->dialogues.empty()) {
                int idx = std::rand() % comp->dialogues.size();
                state.currentDialogue = comp->dialogues[idx];
                state.dialogueTimer = 5.0f;
            }
        }
    }

    std::string GetDisplayName() {
        Companion* comp = GetActiveCompanion();
        return state.isEvolved ? comp->evolvedName : comp->baseName;
    }
};

static CompanionManager g_CompanionMod;

// --- LeviLauncher / Android Entry Point ---
extern "C" JNIEXPORT void JNICALL
Java_org_levimc_launcher_ModEntry_onModInit(JNIEnv* env, jobject thiz) {
    LOGI("Client Companion Mod initialized for Minecraft 1.26.70.3!");
}

__attribute__((constructor))
void lib_main() {
    LOGI("libcompanion_mod.so loaded into Minecraft 1.26.70.3!");
    // Note: Hook into LeviLauncher's ImGui render callback here to draw g_CompanionMod UI
}
