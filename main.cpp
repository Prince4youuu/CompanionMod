#include <jni.h>
#include <android/log.h>
#include <android/input.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <dlfcn.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/mman.h>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>

#include "imgui.h"
#include "imgui_impl_opengl3.h"

#define LOG_TAG "CompanionMod"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

enum class Category { ANIMALS, ELEMENTAL, HEROES, CHIBI };
enum class Rarity { COMMON, RARE, LEGENDARY };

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
    std::string selectedId = "volt_01";
    int level = 1;
    int xp = 0;
    int xpToNextLevel = 100;
    bool isEvolved = false;
    std::string currentDialogue = "Volt-pi! Ready to explore!";
    float dialogueTimer = 5.0f;
};

class CompanionManager {
public:
    std::vector<Companion> database;
    CompanionState state;
    bool menuOpen = false;
    int selectedCategoryTab = 0;

    CompanionManager() {
        std::srand(std::time(nullptr));
        InitDatabase();
    }

    void InitDatabase() {
        database = {
            {"wolf_01", "Shadow Pup", "Dire Frost Wolf", Category::ANIMALS, Rarity::COMMON, 5,
             {"*Barks happily!*", "Watch out for mobs!"}},
            {"fox_01", "Snow Kit", "Arctic Spirit Fox", Category::ANIMALS, Rarity::RARE, 8,
             {"*Squeaks softly*", "I found a safe path!"}},
            {"volt_01", "Volt Mouse", "Thunder Fang", Category::ELEMENTAL, Rarity::RARE, 10,
             {"Volt-pi! Ready to explore!", "I sense rare ores nearby!", "Let's level up together!"}},
            {"ember_01", "Ember Wyrm", "Inferno Drake", Category::ELEMENTAL, Rarity::LEGENDARY, 15,
             {"Grrr! My flame is burning bright!", "Nothing can stop us!"}},
            {"mech_01", "Mini Mark-I", "Nano Titan Suit", Category::HEROES, Rarity::LEGENDARY, 12,
             {"Scanning perimeter... No hostiles detected.", "Core reactor at 100%.", "Suit up, partner!"}},
            {"arach_01", "Web Spinner", "Iron Arachnid", Category::HEROES, Rarity::RARE, 10,
             {"My danger-sense is tingling!", "Friendly companion reporting!"}},
            {"chibi_01", "Chibi Kitsune", "Nine-Tail Spirit", Category::CHIBI, Rarity::RARE, 10,
             {"Ganbatte! You can do it!", "Ooh, shiny diamonds!", "Don't forget to eat food!"}},
            {"chibi_02", "Chibi Blade", "Solar Hashira", Category::CHIBI, Rarity::LEGENDARY, 15,
             {"Stay focused, breathe steady!", "I will protect you in battle!"}}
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
        TriggerDialogue(true);
    }

    void AddTaskXP(int amount) {
        state.xp += amount;
        while (state.xp >= state.xpToNextLevel) {
            state.xp -= state.xpToNextLevel;
            state.level++;
            state.xpToNextLevel = static_cast<int>(state.xpToNextLevel * 1.25f);
            CheckEvolution();
            TriggerDialogue(false);
        }
    }

    void CheckEvolution() {
        Companion* comp = GetActiveCompanion();
        if (!state.isEvolved && state.level >= comp->evolveLevel) {
            state.isEvolved = true;
            state.currentDialogue = "EVOLUTION! " + comp->baseName + " -> " + comp->evolvedName + "!";
            state.dialogueTimer = 8.0f;
        }
    }

    void TriggerDialogue(bool force) {
        Companion* comp = GetActiveCompanion();
        if (force || comp->rarity == Rarity::RARE || comp->rarity == Rarity::LEGENDARY) {
            if (!comp->dialogues.empty()) {
                int idx = std::rand() % comp->dialogues.size();
                state.currentDialogue = comp->dialogues[idx];
                state.dialogueTimer = 6.0f;
            }
        }
    }

    std::string GetDisplayName() {
        Companion* comp = GetActiveCompanion();
        return state.isEvolved ? comp->evolvedName : comp->baseName;
    }

    void RenderUI() {
        ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowBgAlpha(0.75f);
        ImGui::Begin("CompanionHUD", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize);
        
        ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.2f, 1.0f), "[%s] Lv.%d %s",
            GetDisplayName().c_str(), state.level, state.isEvolved ? "(EVOLVED)" : "");
        
        float progress = (float)state.xp / (float)state.xpToNextLevel;
        ImGui::ProgressBar(progress, ImVec2(240, 16), "");

        if (state.dialogueTimer > 0.0f && !state.currentDialogue.empty()) {
            ImGui::TextWrapped("\"%s\"", state.currentDialogue.c_str());
            state.dialogueTimer -= ImGui::GetIO().DeltaTime;
        }

        if (ImGui::Button(menuOpen ? "Close Menu" : "Companion Menu", ImVec2(200, 45))) {
            menuOpen = !menuOpen;
        }
        ImGui::End();

        if (menuOpen) {
            ImGui::SetNextWindowPos(ImVec2(20, 200), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSize(ImVec2(450, 380), ImGuiCond_FirstUseEver);
            ImGui::Begin("Companion Menu", &menuOpen);

            if (ImGui::Button("Animals")) selectedCategoryTab = 0;
            ImGui::SameLine();
            if (ImGui::Button("Elemental")) selectedCategoryTab = 1;
            ImGui::SameLine();
            if (ImGui::Button("Heroes")) selectedCategoryTab = 2;
            ImGui::SameLine();
            if (ImGui::Button("Chibi")) selectedCategoryTab = 3;

            ImGui::Separator();

            for (const auto& comp : database) {
                if (static_cast<int>(comp.category) != selectedCategoryTab) continue;

                bool isSelected = (comp.id == state.selectedId);
                std::string label = comp.baseName + " (Evo Lv." + std::to_string(comp.evolveLevel) + ")";
                if (comp.rarity == Rarity::RARE) label += " [RARE]";
                if (comp.rarity == Rarity::LEGENDARY) label += " [LEGENDARY]";

                if (ImGui::Selectable(label.c_str(), isSelected)) {
                    SelectCompanion(comp.id);
                }
            }

            ImGui::Separator();
            if (ImGui::Button("Mine (+35 XP)", ImVec2(180, 40))) AddTaskXP(35);
            ImGui::SameLine();
            if (ImGui::Button("Battle (+60 XP)", ImVec2(180, 40))) AddTaskXP(60);
            if (ImGui::Button("Explore (+25 XP)", ImVec2(180, 40))) AddTaskXP(25);
            ImGui::SameLine();
            if (ImGui::Button("Talk", ImVec2(180, 40))) TriggerDialogue(true);

            ImGui::End();
        }
    }
};

static CompanionManager g_CompanionMod;
static bool g_ImGuiInitialized = false;

// Touch Input Handler for ImGui
extern "C" JNIEXPORT void JNICALL
Java_org_levimc_launcher_ModEntry_onTouchEvent(JNIEnv* env, jobject thiz, jint action, jfloat x, jfloat y) {
    if (!g_ImGuiInitialized) return;
    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(x, y);
    if (action == 0) { // ACTION_DOWN
        io.AddMouseButtonEvent(0, true);
    } else if (action == 1 || action == 3) { // ACTION_UP or ACTION_CANCEL
        io.AddMouseButtonEvent(0, false);
    }
}

__attribute__((constructor))
void lib_main() {
    LOGI("CompanionMod (preload-native) initialized!");
}
