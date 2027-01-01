#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <array>
#include <vector>
#include <set>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

struct Style {
    const char* name;
    const char* desc;
    ccColor3B main;
    ccColor3B second;
    ccColor3B dark;
};

static const std::array<Style, 3> STYLES = {{
    {"SLAUGHTER", "dark + red cuts", {255, 30, 30}, {255, 110, 0}, {25, 0, 0}},
    {"TIDAL WAVE", "water + bubbles", {0, 160, 255}, {0, 255, 225}, {0, 20, 70}},
    {"HELL", "lava + pillars", {255, 80, 0}, {255, 205, 0}, {35, 5, 0}}
}};

class StyleForgePopup : public Popup {
protected:
    int m_style = 0;
    CCLabelBMFont* m_selected = nullptr;
    std::array<bool, 4> m_opt = {true, true, true, true};

    CCLabelBMFont* label(const char* text, float scale, CCPoint pos, ccColor3B color = {255,255,255}) {
        auto l = CCLabelBMFont::create(text, "bigFont.fnt");
        l->setScale(scale);
        l->setPosition(pos);
        l->setColor(color);
        m_mainLayer->addChild(l);
        return l;
    }

    void onStyle(CCObject* sender) {
        m_style = sender->getTag();
        m_selected->setPosition({28.f, 205.f - m_style * 55.f});
        m_selected->setColor(STYLES[m_style].main);
    }

    void onOpt(CCObject* sender) {
        int i = sender->getTag();
        m_opt[i] = !m_opt[i];
    }

    GameObject* deco(LevelEditorLayer* ed, int id, CCPoint pos, ccColor3B color,
                     float sx, float sy, float rot, int opacity, int z) {
        auto obj = ed->createObject(id, pos, false);
        if (!obj) return nullptr;
        obj->m_objectType = GameObjectType::Decoration;
        obj->setColor(color);
        obj->setScaleX(sx);
        obj->setScaleY(sy);
        obj->setRotation(rot);
        obj->setOpacity(opacity);
        obj->setZOrder(z);
        obj->m_editorLayer = 9;
        return obj;
    }

    void onReset(CCObject*) {
        auto ed = LevelEditorLayer::get();
        if (!ed) return;
        std::vector<GameObject*> remove;
        auto all = ed->getAllObjects();
        for (int i = 0; i < all->count(); i++) {
            auto obj = static_cast<GameObject*>(all->objectAtIndex(i));
            if (obj && obj->m_editorLayer == 9) remove.push_back(obj);
        }
        for (auto obj : remove) ed->removeObject(obj, true);
        Notification::create("StyleForge deco removed", NotificationIcon::Success)->show();
    }

    void onDecorate(CCObject*) {
        auto ed = LevelEditorLayer::get();
        if (!ed) return;

        std::vector<CCPoint> blocks;
        std::set<std::pair<int,int>> occupied;
        float minX = 1e9f, maxX = -1e9f, minY = 1e9f;

        auto all = ed->getAllObjects();
        for (int i = 0; i < all->count(); i++) {
            auto obj = static_cast<GameObject*>(all->objectAtIndex(i));
            if (!obj || obj->m_editorLayer == 9) continue;
            int id = obj->m_objectID;
            if (id >= 1 && id <= 8) {
                auto p = obj->getPosition();
                blocks.push_back(p);
                occupied.insert({(int)std::round(p.x / 30.f), (int)std::round(p.y / 30.f)});
                minX = std::min(minX, p.x);
                maxX = std::max(maxX, p.x);
                minY = std::min(minY, p.y);
            }
        }

        if (blocks.empty()) {
            Notification::create("Make a layout first", NotificationIcon::Error)->show();
            return;
        }

        auto s = STYLES[m_style];
        int created = 0;

        // Background frames
        if (m_opt[2]) {
            for (float x = minX - 90.f; x <= maxX + 90.f; x += 180.f) {
                deco(ed, 467, {x, 165.f}, s.dark, 5.5f, 5.5f, 0, 120, -9);
                deco(ed, 467, {x, 165.f}, s.main, 4.6f, 4.6f, 45, 55, -8);
                deco(ed, 1886, {x, 165.f}, s.dark, 5.f, 5.f, 0, 80, -10);
                created += 3;
            }
        }

        // Lava / water line under layout
        if (m_opt[3]) {
            for (float x = minX - 60.f; x <= maxX + 60.f; x += 30.f) {
                if (m_style == 1) {
                    deco(ed, 2113, {x, minY - 55.f}, s.second, 0.8f, 0.8f, 0, 130, -5);
                } else {
                    deco(ed, 8, {x, minY - 50.f}, s.main, 1.f, 1.4f, 0, 200, -5);
                    deco(ed, 1886, {x, minY - 65.f}, s.second, 1.2f, 0.5f, 0, 130, -6);
                }
                created++;
            }
        }

        for (auto p : blocks) {
            int gx = (int)std::round(p.x / 30.f);
            int gy = (int)std::round(p.y / 30.f);
            bool topOpen = !occupied.count({gx, gy + 1});
            bool leftOpen = !occupied.count({gx - 1, gy});

            // Dark fill + colored frame, not just glow
            deco(ed, 467, p, s.dark, 1.f, 1.f, 0, 255, -2);
            deco(ed, 467, p, s.main, 1.08f, 1.08f, 0, 255, -1);
            deco(ed, 467, p, s.second, 0.72f, 0.72f, 0, 160, 0);
            created += 3;

            if (m_opt[0] && topOpen) {
                deco(ed, 1886, {p.x, p.y + 16.f}, s.second, 1.15f, 0.18f, 0, 220, 1);
                created++;
            }

            if (m_opt[1] && leftOpen && gx % 3 == 0) {
                // Pillar going down
                deco(ed, 467, {p.x - 15.f, p.y - 75.f}, s.dark, 0.45f, 5.f, 0, 200, -4);
                deco(ed, 467, {p.x - 15.f, p.y - 75.f}, s.main, 0.22f, 5.f, 0, 160, -3);
                created += 2;
            }

            // Style details
            if (m_style == 0 && topOpen && gx % 4 == 0) {
                deco(ed, 8, {p.x, p.y + 55.f}, s.main, 0.8f, 1.2f, 180, 230, -3);
                deco(ed, 467, {p.x, p.y + 95.f}, s.second, 0.12f, 1.6f, 0, 200, -3);
                deco(ed, 467, p, s.second, 1.25f, 0.14f, 35, 180, 1);
                created += 3;
            }
            if (m_style == 1 && gx % 3 == 0) {
                deco(ed, 2113, {p.x + 25.f, p.y + 45.f}, s.second, 0.45f, 0.45f, 0, 170, -3);
                deco(ed, 2113, {p.x - 20.f, p.y + 75.f}, s.main, 0.28f, 0.28f, 0, 150, -3);
                deco(ed, 467, {p.x, p.y - 35.f}, s.second, 1.4f, 0.35f, 0, 120, -3);
                created += 3;
            }
            if (m_style == 2 && topOpen && gx % 4 == 0) {
                deco(ed, 8, {p.x, p.y + 42.f}, s.second, 0.65f, 1.5f, 0, 220, -3);
                deco(ed, 8, {p.x, p.y + 42.f}, s.main, 0.4f, 1.f, 0, 230, -2);
                created += 2;
            }
        }

        Notification::create(fmt::format("StyleForge: {} objects", created),
                             NotificationIcon::Success)->show();
        this->onClose(nullptr);
    }

    bool init() {
        if (!Popup::init(470.f, 300.f)) return false;
        this->setTitle("StyleForge");

        label("CHOOSE YOUR STYLE", 0.45f, {125.f, 255.f}, {255, 220, 80});
        m_selected = label(">", 0.8f, {28.f, 205.f}, STYLES[0].main);

        for (int i = 0; i < 3; i++) {
            float y = 205.f - i * 55.f;
            auto card = CCSprite::createWithSpriteFrameName("GJ_square01_001.png");
            card->setScaleX(3.4f);
            card->setScaleY(1.15f);
            card->setColor(STYLES[i].dark);
            auto btn = CCMenuItemSpriteExtra::create(card, this, menu_selector(StyleForgePopup::onStyle));
            btn->setTag(i);
            btn->setPosition({135.f, y});
            m_buttonMenu->addChild(btn);

            label(STYLES[i].name, 0.48f, {135.f, y + 9.f}, STYLES[i].main);
            label(STYLES[i].desc, 0.32f, {135.f, y - 13.f});
        }

        label("SETTINGS", 0.45f, {360.f, 255.f}, {255, 220, 80});
        const char* names[4] = {"Top light", "Pillars", "BG frames", "Floor effect"};
        for (int i = 0; i < 4; i++) {
            float y = 215.f - i * 38.f;
            auto off = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
            auto on = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
            off->setScale(0.7f);
            on->setScale(0.7f);
            auto toggle = CCMenuItemToggler::create(off, on, this, menu_selector(StyleForgePopup::onOpt));
            toggle->setTag(i);
            toggle->toggle(true);
            toggle->setPosition({300.f, y});
            m_buttonMenu->addChild(toggle);
            auto l = label(names[i], 0.4f, {325.f, y});
            l->setAnchorPoint({0.f, 0.5f});
        }

        auto resetSpr = ButtonSprite::create("Remove", "goldFont.fnt", "GJ_button_06.png", 0.75f);
        auto reset = CCMenuItemSpriteExtra::create(resetSpr, this, menu_selector(StyleForgePopup::onReset));
        reset->setPosition({110.f, 32.f});
        m_buttonMenu->addChild(reset);

        auto buildSpr = ButtonSprite::create("BUILD STYLE", "goldFont.fnt", "GJ_button_01.png", 0.85f);
        auto build = CCMenuItemSpriteExtra::create(buildSpr, this, menu_selector(StyleForgePopup::onDecorate));
        build->setPosition({330.f, 32.f});
        m_buttonMenu->addChild(build);

        return true;
    }

public:
    static StyleForgePopup* create() {
        auto ret = new StyleForgePopup();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(StyleForgeEditorUI, EditorUI) {
    void onStyleForge(CCObject*) {
        StyleForgePopup::create()->show();
    }

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;
        auto menu = CCMenu::create();
        auto sprite = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
        sprite->setScale(0.7f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, nullptr, this, menu_selector(StyleForgeEditorUI::onStyleForge)
        );
        menu->addChild(button);
        menu->setPosition({35.f, CCDirector::get()->getWinSize().height - 35.f});
        this->addChild(menu, 100);
        return true;
    }
};
