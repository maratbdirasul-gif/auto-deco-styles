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
    ccColor3B edge;
};

static const std::array<Style, 3> STYLES = {{
    {"SLAUGHTER", "black / red / saws", {255,25,25}, {160,0,0}, {8,0,0}, {255,45,45}},
    {"TIDAL WAVE", "crystal / water", {0,170,255}, {0,255,235}, {0,15,65}, {255,255,255}},
    {"HELL", "lava / fire", {255,85,0}, {255,200,0}, {25,3,0}, {255,140,0}}
}};

class StyleForgePopup : public Popup {
protected:
    int m_style = 0;
    CCLabelBMFont* m_selected = nullptr;
    std::array<bool,4> m_opt = {true,true,true,true};

    CCLabelBMFont* label(const char* t, float sc, CCPoint p, ccColor3B c={255,255,255}) {
        auto l = CCLabelBMFont::create(t, "bigFont.fnt");
        l->setScale(sc); l->setPosition(p); l->setColor(c);
        m_mainLayer->addChild(l);
        return l;
    }

    void onStyle(CCObject* s) {
        m_style = s->getTag();
        m_selected->setPosition({85.f + m_style * 165.f, 248.f});
        m_selected->setColor(STYLES[m_style].edge);
    }
    void onOpt(CCObject* s) { int i=s->getTag(); m_opt[i]=!m_opt[i]; }

    GameObject* deco(LevelEditorLayer* ed,int id,CCPoint p,ccColor3B c,
                     float sx,float sy,float rot,int op,int z) {
        auto o = ed->createObject(id,p,false);
        if (!o) return nullptr;
        o->m_objectType = GameObjectType::Decoration;
        o->setColor(c); o->setScaleX(sx); o->setScaleY(sy);
        o->setRotation(rot); o->setOpacity(op); o->setZOrder(z);
        o->m_editorLayer = 9;
        return o;
    }

    // Thin solid line made from a stretched block
    void line(LevelEditorLayer* ed,CCPoint p,float len,float thick,float rot,ccColor3B c,int z) {
        deco(ed,1,p,c,len,thick,rot,255,z);
    }

    void saw(LevelEditorLayer* ed,CCPoint p,float r,Style s) {
        deco(ed,2113,p,s.dark,r/22.f,r/22.f,0,255,-4);
        deco(ed,2113,p,s.main,r/38.f,r/38.f,0,220,-3);
        for (int i=0;i<12;i++) {
            float a = i * 30.f;
            float rad = a * 3.14159f / 180.f;
            CCPoint q = {p.x + std::cos(rad)*r, p.y + std::sin(rad)*r};
            deco(ed,8,q,s.main,0.75f,0.75f,-a+90.f,255,-4);
        }
    }

    void onReset(CCObject*) {
        auto ed = LevelEditorLayer::get();
        if (!ed) return;
        std::vector<GameObject*> rem;
        auto all = ed->getAllObjects();
        for (int i=0;i<all->count();i++) {
            auto o = static_cast<GameObject*>(all->objectAtIndex(i));
            if (o && o->m_editorLayer==9) rem.push_back(o);
        }
        for (auto o:rem) ed->removeObject(o,true);
        Notification::create("Removed",NotificationIcon::Success)->show();
    }

    void onDecorate(CCObject*) {
        auto ed = LevelEditorLayer::get();
        if (!ed) return;
        std::vector<CCPoint> blocks;
        std::set<std::pair<int,int>> occ;
        float minX=1e9f,maxX=-1e9f,minY=1e9f;

        auto all = ed->getAllObjects();
        for (int i=0;i<all->count();i++) {
            auto o = static_cast<GameObject*>(all->objectAtIndex(i));
            if (!o || o->m_editorLayer==9) continue;
            if (o->m_objectID>=1 && o->m_objectID<=7) {
                auto p=o->getPosition();
                blocks.push_back(p);
                occ.insert({(int)std::round(p.x/30.f),(int)std::round(p.y/30.f)});
                minX=std::min(minX,p.x); maxX=std::max(maxX,p.x); minY=std::min(minY,p.y);
            }
        }
        if (blocks.empty()) {
            Notification::create("Make layout first",NotificationIcon::Error)->show();
            return;
        }

        auto s = STYLES[m_style];
        int created=0;

        // Huge diagonal background beams like in the screenshots
        if (m_opt[2]) {
            for (float x=minX-120.f;x<=maxX+180.f;x+=300.f) {
                deco(ed,1,{x,180.f},s.dark,11.f,2.2f,45,255,-9);
                line(ed,{x-24.f,204.f},11.f,0.10f,45,s.main,-8);
                line(ed,{x+24.f,156.f},11.f,0.10f,45,s.main,-8);
                deco(ed,1886,{x,180.f},s.main,6.f,1.4f,45,70,-7);
                if (m_opt[1]) saw(ed,{x+105.f,105.f},42.f,s);
                created+=5;
            }
        }

        // Floor: water for Tidal, spikes/lava for others
        if (m_opt[3]) {
            for (float x=minX-60.f;x<=maxX+60.f;x+=24.f) {
                if (m_style==1) {
                    deco(ed,2113,{x,minY-58.f},s.second,0.85f,0.65f,0,190,-5);
                    deco(ed,2113,{x+12.f,minY-48.f},{255,255,255},0.55f,0.4f,0,170,-4);
                } else {
                    deco(ed,8,{x,minY-55.f},s.dark,0.9f,1.25f,0,255,-5);
                    deco(ed,1886,{x,minY-72.f},s.main,0.9f,0.45f,0,160,-6);
                }
                created+=2;
            }
        }

        for (auto p:blocks) {
            int gx=(int)std::round(p.x/30.f), gy=(int)std::round(p.y/30.f);
            bool top=!occ.count({gx,gy+1});
            bool bottom=!occ.count({gx,gy-1});
            bool left=!occ.count({gx-1,gy});
            bool right=!occ.count({gx+1,gy});

            // Black/dark fill
            deco(ed,1,p,s.dark,0.99f,0.99f,0,255,-2);
            // Glow behind edge
            deco(ed,1886,p,s.main,1.35f,1.35f,0,95,-3);

            // Real frame only on exposed sides
            if (top)    line(ed,{p.x,p.y+14.f},1.02f,0.10f,0,s.edge,1);
            if (bottom) line(ed,{p.x,p.y-14.f},1.02f,0.10f,0,s.main,1);
            if (left)   line(ed,{p.x-14.f,p.y},1.02f,0.10f,90,s.main,1);
            if (right)  line(ed,{p.x+14.f,p.y},1.02f,0.10f,90,s.main,1);
            created+=6;

            // Inside pattern
            if (m_opt[0]) {
                if (m_style==1) {
                    // Crystals
                    deco(ed,8,{p.x-7.f,p.y-5.f},s.second,0.42f,0.62f,0,230,0);
                    deco(ed,8,{p.x+7.f,p.y-5.f},s.main,0.42f,0.62f,0,230,0);
                    deco(ed,8,{p.x,p.y+6.f},{255,255,255},0.34f,0.5f,180,200,0);
                } else if (m_style==0) {
                    // Red triangles + cut
                    deco(ed,8,{p.x-7.f,p.y-6.f},s.main,0.45f,0.6f,0,220,0);
                    deco(ed,8,{p.x+7.f,p.y-6.f},s.main,0.45f,0.6f,0,220,0);
                    line(ed,p,1.15f,0.06f,35,s.second,0);
                } else {
                    deco(ed,8,{p.x,p.y-4.f},s.second,0.55f,0.95f,0,230,0);
                    deco(ed,8,{p.x,p.y-6.f},s.main,0.38f,0.7f,0,230,1);
                }
                created+=3;
            }
        }

        Notification::create(fmt::format("Built {} objects",created),
                             NotificationIcon::Success)->show();
        this->onClose(nullptr);
    }

    bool init() {
        if (!Popup::init(500.f,320.f)) return false;
        this->setTitle("STYLE FORGE");
        label("PICK A WORLD",0.42f,{250.f,278.f},{255,220,90});
        m_selected = label("SELECTED",0.36f,{85.f,248.f},STYLES[0].edge);

        for (int i=0;i<3;i++) {
            float x=85.f+i*165.f;
            auto card=CCSprite::createWithSpriteFrameName("GJ_square01_001.png");
            card->setScaleX(3.1f); card->setScaleY(2.5f);
            card->setColor(STYLES[i].dark);
            auto btn=CCMenuItemSpriteExtra::create(card,this,menu_selector(StyleForgePopup::onStyle));
            btn->setTag(i); btn->setPosition({x,185.f});
            m_buttonMenu->addChild(btn);

            // Mini preview inside card
            for (int j=0;j<4;j++) {
                auto stripe=CCSprite::createWithSpriteFrameName("GJ_square01_001.png");
                stripe->setScaleX(1.7f); stripe->setScaleY(0.16f);
                stripe->setRotation(45.f);
                stripe->setPosition({x-28.f+j*19.f,205.f-j*7.f});
                stripe->setColor(j%2?STYLES[i].main:STYLES[i].edge);
                m_mainLayer->addChild(stripe);
            }
            label(STYLES[i].name,0.42f,{x,158.f},STYLES[i].edge);
            label(STYLES[i].desc,0.30f,{x,140.f});
        }

        const char* names[4]={"Inside","Saws","BG beams","Floor"};
        for (int i=0;i<4;i++) {
            float x=70.f+i*118.f;
            auto off=CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
            auto on=CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
            off->setScale(0.65f); on->setScale(0.65f);
            auto tog=CCMenuItemToggler::create(off,on,this,menu_selector(StyleForgePopup::onOpt));
            tog->setTag(i); tog->toggle(true); tog->setPosition({x,105.f});
            m_buttonMenu->addChild(tog);
            auto l=label(names[i],0.36f,{x+18.f,105.f});
            l->setAnchorPoint({0.f,0.5f});
        }

        auto remSpr=ButtonSprite::create("REMOVE","goldFont.fnt","GJ_button_06.png",0.8f);
        auto rem=CCMenuItemSpriteExtra::create(remSpr,this,menu_selector(StyleForgePopup::onReset));
        rem->setPosition({120.f,48.f}); m_buttonMenu->addChild(rem);

        auto buildSpr=ButtonSprite::create("BUILD IT","goldFont.fnt","GJ_button_01.png",1.0f);
        auto build=CCMenuItemSpriteExtra::create(buildSpr,this,menu_selector(StyleForgePopup::onDecorate));
        build->setPosition({350.f,48.f}); m_buttonMenu->addChild(build);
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
