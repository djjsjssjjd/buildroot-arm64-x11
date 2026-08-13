/**
 * Termux Mod Menu v1.4.1
 * Geode SDK 5.8.2 | GD 2.2081
 * Features: Noclip, Auto Retry, No Spike/Slope Death, Macro, Pathfinder, ImGui
 */

#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>

#if HAS_IMGUI
    #include <imgui-cocos.hpp>
#endif

#include <fstream>
#include <vector>
#include <string>
#include <filesystem>

using namespace geode::prelude;

static bool getSettingBool(const char* key) {
    return Mod::get()->getSettingValue<bool>(key);
}

// Global cheat state
static bool g_noclip = false;
static bool g_autoRetry = false;
static bool g_noSpike = false;
static bool g_noSlope = false;

// ============================================
// Macro System
// ============================================
struct MacroFrame {
    float x, y;
    float rotation;
    bool isHolding;
};

class MacroRecorder {
public:
    bool recording = false;
    bool playing = false;
    std::vector<MacroFrame> frames;
    size_t index = 0;
    std::string lastFile = "macro.bin";
    
    void startRecord() {
        frames.clear();
        recording = true;
        playing = false;
        index = 0;
        log::info("[Macro] Recording...");
    }
    
    void stop() {
        recording = false;
        playing = false;
        log::info("[Macro] Stopped. {} frames", frames.size());
    }
    
    void startPlay() {
        if (frames.empty()) {
            log::warn("[Macro] No frames to play!");
            return;
        }
        playing = true;
        recording = false;
        index = 0;
        log::info("[Macro] Playing {} frames", frames.size());
    }
    
    void recordFrame(PlayLayer* pl) {
        if (!recording || !pl) return;
        auto p = pl->m_player1;
        if (!p) return;
        MacroFrame f;
        f.x = p->getPositionX();
        f.y = p->getPositionY();
        f.rotation = p->getRotation();
        f.isHolding = false;
        frames.push_back(f);
    }
    
    void playFrame(PlayLayer* pl) {
        if (!playing || !pl || index >= frames.size()) {
            if (playing && index >= frames.size()) {
                playing = false;
                log::info("[Macro] Playback done");
            }
            return;
        }
        auto p = pl->m_player1;
        if (!p) return;
        auto& f = frames[index];
        p->setPosition(ccp(f.x, f.y));
        p->setRotation(f.rotation);
        index++;
    }
    
    void save(const std::string& name) {
        auto path = Mod::get()->getSaveDir() / name;
        std::ofstream f(path, std::ios::binary);
        if (!f) return;
        size_t n = frames.size();
        f.write((char*)&n, sizeof(n));
        for (auto& fr : frames) f.write((char*)&fr, sizeof(fr));
        log::info("[Macro] Saved {} to {}", n, path.string());
    }
    
    void load(const std::string& name) {
        auto path = Mod::get()->getSaveDir() / name;
        std::ifstream f(path, std::ios::binary);
        if (!f) return;
        frames.clear();
        size_t n;
        f.read((char*)&n, sizeof(n));
        for (size_t i = 0; i < n; i++) {
            MacroFrame fr;
            f.read((char*)&fr, sizeof(fr));
            frames.push_back(fr);
        }
        log::info("[Macro] Loaded {} from {}", frames.size(), path.string());
    }
};

static MacroRecorder g_macro;

// ============================================
// Pathfinder - Ghost Trail
// ============================================
static std::vector<CCLayerColor*> g_ghostDots;
static const int GHOST_COUNT = 8;
static const float GHOST_SIZE = 20.0f;

void createGhosts() {
    if (!g_ghostDots.empty()) return;
    for (int i = 0; i < GHOST_COUNT; i++) {
        int r = 0 + (i * 30);
        int g = 255 - (i * 20);
        int b = 200 + (i * 10);
        auto dot = CCLayerColor::create(ccc4(r, g, b, 200 - i * 15), GHOST_SIZE, GHOST_SIZE);
        if (dot) {
            dot->ignoreAnchorPointForPosition(false);
            dot->setAnchorPoint(ccp(0.5f, 0.5f));
            dot->setVisible(false);
            g_ghostDots.push_back(dot);
        }
    }
}

void updateGhosts(PlayLayer* pl) {
    if (!getSettingBool("show-path")) {
        for (auto dot : g_ghostDots) dot->setVisible(false);
        return;
    }
    if (!pl) {
        for (auto dot : g_ghostDots) dot->setVisible(false);
        return;
    }
    
    createGhosts();
    
    for (auto dot : g_ghostDots) {
        if (dot->getParent() != pl) {
            if (dot->getParent()) dot->removeFromParentAndCleanup(false);
            pl->addChild(dot, 100);
        }
    }
    
    auto player = pl->m_player1;
    if (!player) {
        for (auto dot : g_ghostDots) dot->setVisible(false);
        return;
    }
    
    if (g_macro.frames.empty()) {
        float px = player->getPositionX();
        float py = player->getPositionY();
        for (int i = 0; i < GHOST_COUNT && i < (int)g_ghostDots.size(); i++) {
            g_ghostDots[i]->setPosition(ccp(px + 50 + i * 30, py));
            g_ghostDots[i]->setVisible(true);
        }
        return;
    }
    
    float playerX = player->getPositionX();
    int lookAheadStart = 15;
    int lookAheadStep = 10;
    
    size_t closest = 0;
    float minDist = 999999.0f;
    for (size_t i = 0; i < g_macro.frames.size(); i++) {
        float dist = std::abs(g_macro.frames[i].x - playerX);
        if (dist < minDist) {
            minDist = dist;
            closest = i;
        }
    }
    
    for (int i = 0; i < GHOST_COUNT && i < (int)g_ghostDots.size(); i++) {
        size_t targetIdx = closest + lookAheadStart + (i * lookAheadStep);
        if (targetIdx >= g_macro.frames.size()) {
            g_ghostDots[i]->setVisible(false);
            continue;
        }
        auto& target = g_macro.frames[targetIdx];
        g_ghostDots[i]->setPosition(ccp(target.x, target.y));
        g_ghostDots[i]->setVisible(true);
    }
}

void clearGhosts() {
    for (auto dot : g_ghostDots) {
        if (dot) dot->setVisible(false);
    }
}

// ============================================
// MenuLayer - Mod button
// ============================================
class $modify(ModMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto spr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        if (!spr) return true;
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ModMenuLayer::onModMenu));
        btn->setScale(0.75f);
        btn->setID("mod-menu-button"_spr);
        if (auto menu = this->getChildByID("bottom-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }
    void onModMenu(CCObject*) {
        geode::openSettingsPopup(Mod::get());
    }
};

// ============================================
// PlayLayer - Cheats + Macro + Pathfinder + ImGui
// ============================================
class $modify(ModPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        
        g_macro.stop();
        clearGhosts();
        
#if HAS_IMGUI
        static ImGuiNode* imgui = nullptr;
        if (!imgui) {
            imgui = ImGuiNode::create([] {
                auto scene = CCScene::get();
                if (!scene || !scene->getChildByType<PlayLayer>(0)) return;
                ImGui::SetNextWindowPos(ImVec2(12, 12), ImGuiCond_FirstUseEver);
                ImGui::SetNextWindowSize(ImVec2(260, 0), ImGuiCond_FirstUseEver);
                ImGui::Begin("Termux Mod Menu", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize);
                ImGui::TextColored(ImVec4(0.8f, 0.6f, 1.0f, 1.0f), "Cheats");
                ImGui::Separator();
                ImGui::Checkbox("Noclip", &g_noclip);
                ImGui::Checkbox("Auto Retry", &g_autoRetry);
                ImGui::Checkbox("No Spike", &g_noSpike);
                ImGui::Checkbox("No Slope", &g_noSlope);
                ImGui::Spacing();
                ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Macro");
                ImGui::Separator();
                if (ImGui::Button("Rec", ImVec2(60,0))) g_macro.startRecord();
                ImGui::SameLine();
                if (ImGui::Button("Stop", ImVec2(60,0))) { g_macro.stop(); g_macro.save(g_macro.lastFile); }
                ImGui::SameLine();
                if (ImGui::Button("Play", ImVec2(60,0))) { g_macro.load(g_macro.lastFile); g_macro.startPlay(); }
                ImGui::Text("Frames: %zu", g_macro.frames.size());
                ImGui::End();
            });
        }
        if (imgui && imgui->getParent() != this) {
            if (imgui->getParent()) imgui->removeFromParentAndCleanup(false);
            this->addChild(imgui, 999);
        }
#endif
        
        return true;
    }
    
    void resetLevel() {
        PlayLayer::resetLevel();
        g_macro.index = 0;
        clearGhosts();
    }
    
    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (g_noclip) return;
        
        int id = obj ? obj->m_objectID : 0;
        
        if (g_noSpike && obj) {
            int spikes[] = {8,39,61,103,144,145,177,178,179,180,181,182,183,184,185,186,187,188,189,190,191,192,193,194,363,364,365,366,367,368,369,370,391,392,393,394,1330,1331,1332,1333,1595,1752,1838,1915};
            for (int s : spikes) if (id == s) return;
        }
        
        if (g_noSlope && obj) {
            int slopes[] = {6,7,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,84,85,86,87,88,89,90,91,92,93,94,95,96,97,98,99,100,101,102,133,136,137,138,139,140,141,396,397,398,399,1354};
            for (int s : slopes) if (id == s) return;
        }
        
        PlayLayer::destroyPlayer(player, obj);
        
        if (g_autoRetry && !this->m_isPracticeMode) {
            this->resetLevel();
        }
    }
    
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        g_macro.recordFrame(this);
        g_macro.playFrame(this);
        updateGhosts(this);
    }
};

// ============================================
// PauseLayer - Macro buttons
// ============================================
class $modify(ModPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        
        auto menu = this->getChildByID("center-button-menu");
        if (!menu) menu = this->getChildByID("main-menu");
        if (!menu) return;
        
        auto recSpr = ButtonSprite::create("Rec", 40, true, "bigFont.fnt", "GJ_button_04.png", 25, 0.4f);
        auto recBtn = CCMenuItemSpriteExtra::create(recSpr, this, menu_selector(ModPauseLayer::onMacroRec));
        recBtn->setPosition(ccp(-140, 0));
        recBtn->setID("macro-rec"_spr);
        menu->addChild(recBtn);
        
        auto stopSpr = ButtonSprite::create("Stop", 40, true, "bigFont.fnt", "GJ_button_01.png", 25, 0.4f);
        auto stopBtn = CCMenuItemSpriteExtra::create(stopSpr, this, menu_selector(ModPauseLayer::onMacroStop));
        stopBtn->setPosition(ccp(-90, 0));
        stopBtn->setID("macro-stop"_spr);
        menu->addChild(stopBtn);
        
        auto playSpr = ButtonSprite::create("Play", 40, true, "bigFont.fnt", "GJ_button_01.png", 25, 0.4f);
        auto playBtn = CCMenuItemSpriteExtra::create(playSpr, this, menu_selector(ModPauseLayer::onMacroPlay));
        playBtn->setPosition(ccp(-40, 0));
        playBtn->setID("macro-play"_spr);
        menu->addChild(playBtn);
        
        menu->updateLayout();
    }
    
    void onMacroRec(CCObject*) {
        g_macro.startRecord();
        FLAlertLayer::create("Macro", "Recording started!", "OK")->show();
    }
    
    void onMacroStop(CCObject*) {
        g_macro.stop();
        g_macro.save(g_macro.lastFile);
        FLAlertLayer::create("Macro", fmt::format("Saved {} frames", g_macro.frames.size()).c_str(), "OK")->show();
    }
    
    void onMacroPlay(CCObject*) {
        g_macro.load(g_macro.lastFile);
        g_macro.startPlay();
        FLAlertLayer::create("Macro", fmt::format("Playing {} frames", g_macro.frames.size()).c_str(), "OK")->show();
    }
};

$on_mod(Loaded) {
    log::info("Termux Mod Menu v1.4.1 loaded!");
    log::info("Macro + Pathfinder + ImGui ready");
}
