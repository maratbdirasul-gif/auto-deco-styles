#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <array>
#include <vector>
#include <algorithm>

using namespace geode::prelude;

struct Style {
    const char* name;
    ccColor3B main;
    ccColor3B second;
    ccColor3B dark;
};

static const std::array<Style, 3> STYLES = {{
    {"Slaughterhouse", {255, 35, 35}, {255, 120, 0}, {45, 0, 0}},
    {"Tidal Wave", {0, 170, 255}, {0, 255, 230}, {0, 25, 80}},
    {"Hell", {255, 70, 0}, {255, 200, 0}, {35, 0, 0}}
}};

class AutoDecoPopup : public Popup {
protected:
    int m_style = 1;
    CCLabelBMFont* m_styleLabel = nullptr;
    std::array<bool, 6> m_options = {true, true, true, true, true, true};

    CCLabelBMFont* makeLabel(const char* text, float scale, CCPoint pos) {
        auto label = CCLabelBMFont::create(text, "bigFont.fnt");
        label->setScale(scale);
        label->setPosition(pos);
        m_mainLayer->addChild(label);
        return label;
    }

    void onStyle(CCObject* sender) {
        int dir = sender->getTag();
        m_style = (m_style + dir + 3) % 3;
        m_styleLabel->setString(STYLES[m_style].name);
        m_styleLabel->setColor(STYLES[m_style].main);
    }

    void onOption(CCObject* sender) {
        int i = sender->getTag();
        m_options[i] = !m_options[i];
    }

    GameObject* addDeco(LevelEditorLayer* editor, int id, CCPoint pos,
                        ccColor3B color, float scale, int opacity, int z) {
        auto obj = editor->createObject(id, pos, false);
        if (!obj) return nullptr;
        obj->m_objectType = GameObjectType::Decoration;
        obj->setColor(color);
        obj->setScale(scale);
        obj->setOpacity(opacity);
        obj->setZOrder(z);
        obj->m_editorLayer = 9;
        return obj;
    }

    void onReset(CCObject*) {
        auto editor = LevelEditorLayer::get();
        if (!editor) return;
        auto objects = editor->getAllObjects();
        std::vector<GameObject*> remove;
        for (int i = 0; i < objects->count(); i++) {
            auto obj = static_cast<GameObject*>(objects->objectAtIndex(i));
            if (obj && obj->m_editorLayer == 9) remove.push_back(obj);
        }
        for (auto obj : remove) editor->removeObject(obj, true);
        Notification::create("Auto Deco removed", NotificationIcon::Success)->show();
    }

    void onDecorate(CCObject*) {
        auto editor = LevelEditorLayer::get();
        if (!editor) return;

        auto objects = editor->getAllObjects();
        std::vector<CCPoint> blocks;
        float minX = 999999.f, maxX = -999999.f;

        for (int i = 0; i < objects->count(); i++) {
            auto obj = static_cast<GameObject*>(objects->objectAtIndex(i));
            if (!obj || obj->m_editorLayer == 9) continue;
            int id = obj->m_objectID;
            if (id == 1 || id == 2 || id == 3 || id == 4 || id == 5 ||
                id == 6 || id == 7 || id == 8 || id == 39 || id == 211) {
                blocks.push_back(obj->getPosition());
                minX = std::min(minX, obj->getPositionX());
                maxX = std::max(maxX, obj->getPositionX());
            }
        }

        if (blocks.empty()) {
            Notification::create("No layout blocks found", NotificationIcon::Error)->show();
            return;
        }

        auto style = STYLES[m_style];
        int created = 0;

        if (m_options[4]) {
            for (float x = minX - 60.f; x <= maxX + 60.f; x += 150.f) {
                addDeco(editor, 1886, {x, 150.f}, style.dark, 7.f, 90, -10);
                created++;
            }
        }

        for (auto pos : blocks) {
            if (created > 2500) break;
            if (m_options[1]) { addDeco(editor, 1886, pos, style.main, 1.8f, 110, -3); created++; }
            if (m_options[0]) { addDeco(editor, 1886, pos, style.second, 1.25f, 170, -2); created++; }
            if (m_options[3]) { addDeco(editor, 1886, pos, style.dark, 0.95f, 220, -1); created++; }
            if (m_options[2]) { addDeco(editor, 1886, pos, style.main, 0.55f, 150, 1); created++; }
            if (m_options[5] && ((int)pos.x % 90 == 0)) {
                addDeco(editor, 1886, {pos.x, pos.y + 45.f}, style.second, 0.35f, 180, -4);
                created++;
            }
        }

        Notification::create(
            fmt::format("Decorated! {} objects", created),
            NotificationIcon::Success
        )->show();
        this->onClose(nullptr);
    }

    bool init() {
        if (!Popup::init(440.f, 280.f)) return false;
        this->setTitle("Auto Deco");

        makeLabel("Style:", 0.55f, {75.f, 225.f});
        m_styleLabel = makeLabel(STYLES[m_style].name, 0.65f, {235.f, 225.f});
        m_styleLabel->setColor(STYLES[m_style].main);

        auto leftSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        leftSpr->setFlipX(true);
        leftSpr->setScale(0.7f);
        auto left = CCMenuItemSpriteExtra::create(leftSpr, this, menu_selector(AutoDecoPopup::onStyle));
        left->setTag(-1);
        left->setPosition({145.f, 225.f});
        m_buttonMenu->addChild(left);

        auto rightSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        rightSpr->setScale(0.7f);
        auto right = CCMenuItemSpriteExtra::create(rightSpr, this, menu_selector(AutoDecoPopup::onStyle));
        right->setTag(1);
        right->setPosition({345.f, 225.f});
        m_buttonMenu->addChild(right);

        makeLabel("Color:", 0.55f, {75.f, 195.f});
        for (int i = 0; i < 8; i++) {
            auto square = CCSprite::createWithSpriteFrameName("GJ_square01_001.png");
            square->setScale(0.55f);
            square->setPosition({135.f + i * 32.f, 195.f});
            square->setColor(i % 2 ? STYLES[m_style].second : STYLES[m_style].main);
            m_mainLayer->addChild(square);
        }

        const char* names[6] = {"Outline", "Outer glow", "Inner glow",
                                "Block fill", "Background", "Particles"};
        for (int i = 0; i < 6; i++) {
            float x = i < 3 ? 55.f : 245.f;
            float y = 160.f - (i % 3) * 32.f;

            auto off = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
            auto on = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
            off->setScale(0.75f);
            on->setScale(0.75f);
            auto toggle = CCMenuItemToggler::create(off, on, this, menu_selector(AutoDecoPopup::onOption));
            toggle->setTag(i);
            toggle->toggle(true);
            toggle->setPosition({x, y});
            m_buttonMenu->addChild(toggle);

            auto label = makeLabel(names[i], 0.42f, {x + 78.f, y});
            label->setAnchorPoint({0.f, 0.5f});
        }

        auto resetSpr = ButtonSprite::create("Reset", "goldFont.fnt", "GJ_button_06.png", 0.8f);
        auto reset = CCMenuItemSpriteExtra::create(resetSpr, this, menu_selector(AutoDecoPopup::onReset));
        reset->setPosition({120.f, 35.f});
        m_buttonMenu->addChild(reset);

        auto decoSpr = ButtonSprite::create("Decorate", "goldFont.fnt", "GJ_button_01.png", 0.9f);
        auto deco = CCMenuItemSpriteExtra::create(decoSpr, this, menu_selector(AutoDecoPopup::onDecorate));
        deco->setPosition({300.f, 35.f});
        m_buttonMenu->addChild(deco);

        return true;
    }

public:
    static AutoDecoPopup* create() {
        auto ret = new AutoDecoPopup();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(AutoDecoEditorUI, EditorUI) {
    void onAutoDeco(CCObject*) {
        AutoDecoPopup::create()->show();
    }

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto menu = CCMenu::create();
        auto sprite = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
        sprite->setScale(0.7f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, nullptr, this, menu_selector(AutoDecoEditorUI::onAutoDeco)
        );
        menu->addChild(button);
        menu->setPosition({35.f, CCDirector::get()->getWinSize().height - 35.f});
        this->addChild(menu, 100);
        return true;
    }
};
