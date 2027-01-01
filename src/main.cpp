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
    std::array<ccColor3B,5> colors; // 900 dark, 901 main, 902 second, 903 edge, 904 light
};

static const std::array<Style,3> STYLES = {{
    {"SLAUGHTER", "black red detail",
        {{{12,0,0},{255,25,25},{150,0,0},{255,70,70},{255,170,170}}}},
    {"TIDAL WAVE", "crystal water detail",
        {{{0,25,90},{0,150,255},{0,240,230},{255,255,255},{170,240,255}}}},
    {"HELL", "lava fire detail",
        {{{35,5,0},{255,80,0},{255,180,0},{255,220,90},{255,240,190}}}}
}};

class StyleForgePopup : public Popup {
protected:
    int m_style = 1;
    CCLabelBMFont* m_selected = nullptr;
    std::array<bool,4> m_opt = {true,true,true,true};
    std::vector<CCSprite*> m_palette;

    CCLabelBMFont* label(const char* t,float sc,CCPoint p,ccColor3B c={255,255,255}) {
        auto l=CCLabelBMFont::create(t,"bigFont.fnt");
        l->setScale(sc); l->setPosition(p); l->setColor(c);
        m_mainLayer->addChild(l);
        return l;
    }

    void refreshPalette() {
        for (int i=0;i<5;i++) m_palette[i]->setColor(STYLES[m_style].colors[i]);
    }

    void onStyle(CCObject* s) {
        m_style=s->getTag();
        m_selected->setPosition({85.f+m_style*165.f,252.f});
        m_selected->setColor(STYLES[m_style].colors[3]);
        refreshPalette();
    }
    void onOpt(CCObject* s) { int i=s->getTag(); m_opt[i]=!m_opt[i]; }

    void setupChannels(LevelEditorLayer* ed) {
        for (int i=0;i<5;i++) {
            auto action = ed->m_effectManager->getColorAction(900+i);
            if (!action) continue;
            auto c = STYLES[m_style].colors[i];
            action->m_color = c;
            action->m_fromColor = c;
            action->m_toColor = c;
            action->m_currentOpacity = 1.f;
            action->m_blending = false;
        }
    }

    GameObject* deco(LevelEditorLayer* ed,int id,CCPoint p,int channel,
                     float sx,float sy,float rot,int op,int z) {
        auto o=ed->createObject(id,p,false);
        if (!o) return nullptr;
        o->m_objectType=GameObjectType::Decoration;
        auto action=ed->m_effectManager->getColorAction(channel);
        o->m_mainColor=action;
        o->m_detailColor=action;
        o->setObjectColor(STYLES[m_style].colors[channel-900]);
        o->setGlowColor(STYLES[m_style].colors[channel-900]);
        o->setScaleX(sx); o->setScaleY(sy);
        o->setRotation(rot); o->setOpacity(op); o->setZOrder(z);
        o->m_editorLayer=9;
        return o;
    }

    void onReset(CCObject*) {
        auto ed=LevelEditorLayer::get();
        if (!ed) return;
        std::vector<GameObject*> rem;
        auto all=ed->getAllObjects();
        for (int i=0;i<all->count();i++) {
            auto o=static_cast<GameObject*>(all->objectAtIndex(i));
            if (o && o->m_editorLayer==9) rem.push_back(o);
        }
        for (auto o:rem) ed->removeObject(o,true);
        Notification::create("Removed",NotificationIcon::Success)->show();
    }

    void onDecorate(CCObject*) {
        auto ed=LevelEditorLayer::get();
        auto ui=EditorUI::get();
        if (!ed || !ui) return;

        setupChannels(ed);

        std::vector<CCPoint> blocks;
        std::set<std::pair<int,int>> occ;

        auto addBlock=[&](GameObject* o){
            if (!o || o->m_editorLayer==9) return;
            if (o->m_objectID<1 || o->m_objectID>7) return;
            auto p=o->getPosition();
            blocks.push_back(p);
            occ.insert({(int)std::round(p.x/30.f),(int)std::round(p.y/30.f)});
        };

        if (ui->m_selectedObjects && ui->m_selectedObjects->count()>0) {
            for (int i=0;i<ui->m_selectedObjects->count();i++)
                addBlock(static_cast<GameObject*>(ui->m_selectedObjects->objectAtIndex(i)));
        } else if (ui->m_selectedObject) {
            addBlock(ui->m_selectedObject);
        }
        if (blocks.empty()) {
            auto all=ed->getAllObjects();
            for (int i=0;i<all->count();i++)
                addBlock(static_cast<GameObject*>(all->objectAtIndex(i)));
        }
        if (blocks.empty()) {
            Notification::create("Select blocks first",NotificationIcon::Error)->show();
            return;
        }

        int created=0;
        for (auto p:blocks) {
            int gx=(int)std::round(p.x/30.f), gy=(int)std::round(p.y/30.f);
            bool top=!occ.count({gx,gy+1});
            bool bottom=!occ.count({gx,gy-1});
            bool left=!occ.count({gx-1,gy});
            bool right=!occ.count({gx+1,gy});

            // Fill inside block
            if (m_opt[0]) {
                deco(ed,1886,p,900,1.02f,1.02f,0,255,-2);
                deco(ed,1886,p,901,0.82f,0.82f,0,90,-1);
                created+=2;
            }

            // Detailed frame
            if (m_opt[1]) {
                if (top)    deco(ed,1886,{p.x,p.y+14.f},903,1.0f,0.14f,0,255,2);
                if (bottom) deco(ed,1886,{p.x,p.y-14.f},901,1.0f,0.14f,0,255,2);
                if (left)   deco(ed,1886,{p.x-14.f,p.y},901,0.14f,1.0f,0,255,2);
                if (right)  deco(ed,1886,{p.x+14.f,p.y},902,0.14f,1.0f,0,255,2);
                // Inner frame
                deco(ed,1886,{p.x,p.y+9.f},902,0.72f,0.07f,0,200,2);
                deco(ed,1886,{p.x,p.y-9.f},902,0.72f,0.07f,0,200,2);
                created+=6;
            }

            // Pattern inside, different per style
            if (m_opt[2]) {
                if (m_style==0) {
                    deco(ed,8,{p.x-7.f,p.y-7.f},901,0.40f,0.55f,0,255,1);
                    deco(ed,8,{p.x+7.f,p.y-7.f},901,0.40f,0.55f,0,255,1);
                    deco(ed,8,{p.x,p.y+8.f},902,0.34f,0.48f,180,255,1);
                    deco(ed,1886,p,902,1.05f,0.08f,35,230,1);
                } else if (m_style==1) {
                    deco(ed,8,{p.x-7.f,p.y-6.f},902,0.40f,0.62f,0,255,1);
                    deco(ed,8,{p.x+7.f,p.y-6.f},901,0.40f,0.62f,0,255,1);
                    deco(ed,8,{p.x,p.y+8.f},903,0.32f,0.46f,180,255,1);
                    deco(ed,2113,{p.x,p.y},904,0.30f,0.30f,0,220,1);
                } else {
                    deco(ed,8,{p.x-7.f,p.y-6.f},902,0.42f,0.75f,0,255,1);
                    deco(ed,8,{p.x+7.f,p.y-6.f},901,0.42f,0.75f,0,255,1);
                    deco(ed,8,{p.x,p.y-4.f},903,0.36f,0.65f,0,255,1);
                    deco(ed,2113,{p.x,p.y+9.f},904,0.20f,0.20f,0,230,1);
                }
                created+=4;
            }

            // Small corner details
            if (m_opt[3] && (top || left)) {
                deco(ed,2113,{p.x-10.f,p.y+10.f},904,0.18f,0.18f,0,255,3);
                deco(ed,2113,{p.x+10.f,p.y-10.f},902,0.15f,0.15f,0,255,3);
                created+=2;
            }
        }

        Notification::create(
            fmt::format("Objects added: {}. Channels: 900-904",created),
            NotificationIcon::Success)->show();
        this->onClose(nullptr);
    }

    bool init() {
        if (!Popup::init(500.f,330.f)) return false;
        this->setTitle("STYLE FORGE");
        label("SELECT BLOCKS, THEN BUILD",0.40f,{250.f,288.f},{255,220,90});
        m_selected=label("SELECTED",0.36f,{250.f,252.f},STYLES[m_style].colors[3]);

        for (int i=0;i<3;i++) {
            float x=85.f+i*165.f;
            auto card=CCSprite::createWithSpriteFrameName("GJ_square01_001.png");
            card->setScaleX(3.1f); card->setScaleY(2.35f);
            card->setColor(STYLES[i].colors[0]);
            auto btn=CCMenuItemSpriteExtra::create(card,this,menu_selector(StyleForgePopup::onStyle));
            btn->setTag(i); btn->setPosition({x,200.f});
            m_buttonMenu->addChild(btn);

            // Preview: mini decorated block
            for (int j=0;j<5;j++) {
                auto sq=CCSprite::createWithSpriteFrameName("GJ_square01_001.png");
                sq->setScale(0.55f-j*0.07f);
                sq->setPosition({x,218.f});
                sq->setColor(STYLES[i].colors[j]);
                m_mainLayer->addChild(sq);
            }
            label(STYLES[i].name,0.42f,{x,178.f},STYLES[i].colors[3]);
            label(STYLES[i].desc,0.30f,{x,161.f});
        }

        label("COLOR CHANNELS",0.36f,{105.f,128.f},{255,220,90});
        for (int i=0;i<5;i++) {
            auto sq=CCSprite::createWithSpriteFrameName("GJ_square01_001.png");
            sq->setScale(0.62f);
            sq->setPosition({55.f+i*52.f,98.f});
            sq->setColor(STYLES[m_style].colors[i]);
            m_mainLayer->addChild(sq);
            m_palette.push_back(sq);
            label(fmt::format("{}",900+i).c_str(),0.30f,{55.f+i*52.f,76.f});
        }

        const char* names[4]={"Fill","Frame","Pattern","Corners"};
        for (int i=0;i<4;i++) {
            float x=325.f+(i%2)*95.f;
            float y=118.f-(i/2)*36.f;
            auto off=CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
            auto on=CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
            off->setScale(0.62f); on->setScale(0.62f);
            auto tog=CCMenuItemToggler::create(off,on,this,menu_selector(StyleForgePopup::onOpt));
            tog->setTag(i); tog->toggle(true); tog->setPosition({x,y});
            m_buttonMenu->addChild(tog);
            auto l=label(names[i],0.36f,{x+17.f,y});
            l->setAnchorPoint({0.f,0.5f});
        }

        auto remSpr=ButtonSprite::create("REMOVE","goldFont.fnt","GJ_button_06.png",0.8f);
        auto rem=CCMenuItemSpriteExtra::create(remSpr,this,menu_selector(StyleForgePopup::onReset));
        rem->setPosition({120.f,36.f}); m_buttonMenu->addChild(rem);

        auto buildSpr=ButtonSprite::create("DECORATE","goldFont.fnt","GJ_button_01.png",0.95f);
        auto build=CCMenuItemSpriteExtra::create(buildSpr,this,menu_selector(StyleForgePopup::onDecorate));
        build->setPosition({350.f,36.f}); m_buttonMenu->addChild(build);
        return true;
    }

public:
    static StyleForgePopup* create() {
        auto r=new StyleForgePopup();
        if (r && r->init()) { r->autorelease(); return r; }
        delete r; return nullptr;
    }
};

class $modify(StyleForgeEditorUI, EditorUI) {
    void onOpen(CCObject*) { StyleForgePopup::create()->show(); }
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;
        auto menu=CCMenu::create();
        auto spr=CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
        spr->setScale(0.7f);
        auto btn=CCMenuItemSpriteExtra::create(spr,nullptr,this,
            menu_selector(StyleForgeEditorUI::onOpen));
        menu->addChild(btn);
        menu->setPosition({35.f,CCDirector::get()->getWinSize().height-35.f});
        this->addChild(menu,100);
        return true;
    }
};
