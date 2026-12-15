#include <jni.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <dlfcn.h>
#include <pthread.h>
#include <unistd.h>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>

#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "dobby.h"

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
    std::string currentDialogue = "Pika-pi! Ready to explore!";
    float dialogueTimer = 5.0f;
};

class CompanionManager {
public:
    std::vector<Companion> database;
    CompanionState state;
    bool menuOpen = true;
    int selectedCategoryTab = 0;

    CompanionManager() {
        std::srand(std::time(nullptr));
        InitDatabase();
    }

    void InitDatabase() {
        database = {
            // Animals
            {"wolf_01", "Shadow Pup", "Dire Frost Wolf", Category::ANIMALS, Rarity::COMMON, 5,
             {"*Barks happily!*", "Watch out for mobs!"}},
            {"fox_01", "Snow Kit", "Arctic Spirit Fox", Category::ANIMALS, Rarity::RARE, 8,
             {"*Squeaks softly*", "I found a safe path!"}},

            // Pokemon Style
            {"pika_01", "Spark Mouse", "Thunder Raichu", Category::POKEMON, Rarity::RARE, 10,
             {"Pika-pi! Ready to explore!", "I sense rare ores nearby!", "Let's level up together!"}},
            {"char_01", "Ember Lizard", "Inferno Dragon", Category::POKEMON, Rarity::LEGENDARY, 15,
             {"Grrr! My tail flame is burning bright!", "Nothing can stop us!"}},

            // Marvel Style
            {"iron_01", "Mini Mark-I", "Nano Hulkbuster", Category::MARVEL, Rarity::LEGENDARY, 12,
             {"Scanning perimeter... No hostiles detected.", "Arc reactor at 100% capacity.", "Suit up, partner!"}},
            {"spidey_01", "Web Crawler", "Iron Spider", Category::MARVEL, Rarity::RARE, 10,
             {"My spider-sense is tingling!", "Friendly neighborhood companion reporting!"}},

            // Chibi Anime
            {"chibi_01", "Chibi Kitsune", "Nine-Tail Spirit", Category::CHIBI_ANIME, Rarity::RARE, 10,
             {"Ganbatte! You can do it!", "Ooh, shiny diamonds!", "Don't forget to eat some food!"}},
            {"chibi_02", "Chibi Slayer", "Sun Hashira", Category::CHIBI_ANIME, Rarity::LEGENDARY, 15,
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
        Companion* active = GetActiveCompanion();

        // 1. Always-Visible Companion HUD Box (Top-Left)
        ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowBgAlpha(0.75f);
        ImGui::Begin("CompanionHUD", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize);
        
        ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.2f, 1.0f), "[%s] Lv.%d %s",
            GetDisplayName().c_str(), state.level, state.isEvolved ? "(EVOLVED)" : "");
        
        float progress = (float)state.xp / (float)state.xpToNextLevel;
        ImGui::ProgressBar(progress, ImVec2(220, 14), "");

        if (state.dialogueTimer > 0.0f && !state.currentDialogue.empty()) {
            ImGui::TextWrapped("\"%s\"", state.currentDialogue.c_str());
            state.dialogueTimer -= ImGui::GetIO().DeltaTime;
        }

        if (ImGui::Button(menuOpen ? "Hide Menu" : "Open Companion Menu")) {
            menuOpen = !menuOpen;
        }
        ImGui::End();

        // 2. Main Selection & Task Menu
        if (menuOpen) {
            ImGui::SetNextWindowPos(ImVec2(20, 160), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSize(ImVec2(380, 320), ImGuiCond_FirstUseEver);
            ImGui::Begin("Companion Mod Menu (1.26.70.3)", &menuOpen);

            // Category Tabs
            if (ImGui::Button("Animals")) selectedCategoryTab = 0;
            ImGui::SameLine();
            if (ImGui::Button("Pokemon")) selectedCategoryTab = 1;
            ImGui::SameLine();
            if (ImGui::Button("Marvel")) selectedCategoryTab = 2;
            ImGui::SameLine();
            if (ImGui::Button("Chibi Anime")) selectedCategoryTab = 3;

            ImGui::Separator();

            // List Companions in Selected Category
            for (const auto& comp : database) {
                if (static_cast<int>(comp.category) != selectedCategoryTab) continue;

                bool isSelected = (comp.id == state.selectedId);
                std::string label = comp.baseName + " (Evolves Lv." + std::to_string(comp.evolveLevel) + ")";
                if (comp.rarity == Rarity::RARE) label += " [RARE]";
                if (comp.rarity == Rarity::LEGENDARY) label += " [LEGENDARY]";

                if (ImGui::Selectable(label.c_str(), isSelected)) {
                    SelectCompanion(comp.id);
                }
            }

            ImGui::Separator();
            ImGui::Text("Custom Tasks (Gain XP & Evolve):");
            if (ImGui::Button("Mine Blocks (+35 XP)")) AddTaskXP(35);
            ImGui::SameLine();
            if (ImGui::Button("Defeat Mob (+60 XP)")) AddTaskXP(60);
            if (ImGui::Button("Explore 100m (+25 XP)")) AddTaskXP(25);
            ImGui::SameLine();
            if (ImGui::Button("Talk to Companion")) TriggerDialogue(true);

            ImGui::End();
        }
    }
};

static CompanionManager g_CompanionMod;
static bool g_ImGuiInitialized = false;

// --- OpenGL eglSwapBuffers Hook ---
typedef EGLBoolean (*eglSwapBuffers_t)(EGLDisplay dpy, EGLSurface surface);
static eglSwapBuffers_t orig_eglSwapBuffers = nullptr;

EGLBoolean hook_eglSwapBuffers(EGLDisplay dpy, EGLSurface surface) {
    EGLint width = 0, height = 0;
    eglQuerySurface(dpy, surface, EGL_WIDTH, &width);
    eglQuerySurface(dpy, surface, EGL_HEIGHT, &height);

    if (width > 0 && height > 0) {
        if (!g_ImGuiInitialized) {
            IMGUI_CHECKVERSION();
            ImGui::CreateContext();
            ImGuiIO& io = ImGui::GetIO();
            io.IniFilename = nullptr;
            ImGui::StyleColorsDark();
            ImGui::GetStyle().ScaleAllSizes(2.0f); // Mobile screen ke liye bada UI
            io.FontGlobalScale = 2.0f;

            ImGui_ImplOpenGL3_Init("#version 300 es");
            g_ImGuiInitialized = true;
            LOGI("ImGui Initialized on screen %dx%d", width, height);
        }

        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = ImVec2((float)width, (float)height);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui::NewFrame();

        g_CompanionMod.RenderUI();

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }

    return orig_eglSwapBuffers(dpy, surface);
}

void* HookThread(void*) {
    sleep(3); // Wait for Minecraft OpenGL context to load
    void* eglHandle = dlopen("libEGL.so", RTLD_LAZY);
    if (eglHandle) {
        void* swapAddr = dlsym(eglHandle, "eglSwapBuffers");
        if (swapAddr) {
            DobbyHook(swapAddr, (void*)hook_eglSwapBuffers, (void**)&orig_eglSwapBuffers);
            LOGI("Successfully hooked eglSwapBuffers!");
        }
    }
    return nullptr;
}

__attribute__((constructor))
void lib_main() {
    LOGI("libcompanion_mod.so loaded!");
    pthread_t tid;
    pthread_create(&tid, nullptr, HookThread, nullptr);
}
