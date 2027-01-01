#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

class $modify(AutoDecoEditorUI, EditorUI) {
    void onAutoDeco(CCObject*) {
        FLAlertLayer::create(
            "Auto Deco Styles",
            "Slaughterhouse / Tidal Wave / Hell",
            "OK"
        )->show();
    }

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) {
            return false;
        }

        auto menu = CCMenu::create();

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
        sprite->setScale(0.7f);

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            nullptr,
            this,
            menu_selector(AutoDecoEditorUI::onAutoDeco)
        );

        menu->addChild(button);
        menu->setPosition({
            35.f,
            CCDirector::get()->getWinSize().height - 35.f
        });

        this->addChild(menu, 100);

        return true;
    }
};
